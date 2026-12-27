# XIAO 通用扩展底板 v10 原理图设计审计

日期：2026-12-22
对象：最新 v10 原理图（live 工程 `XIAO 通用扩展底板 v9.eprj3`，文件内容为 v10）：P1 25 器件 + P2 33 器件，共 58 器件 / 38 网 / 185 连接 / 3 显式 NC。
方法：按 `hw-review` 与 `easyeda-pro-design` 两份 skill，使用 EasyEDA Pro 4.1.128 官方 CLI 只读回读 live 网表，再逐项对照原厂数据手册。本次只输出审计结论，未修改任何原理图、PCB 或设计输入，未提交。

## 1. 结论摘要

`5 关通过`（网表 0 差异、原生 ERC 0、几何重叠 0、独立规则 0、目视）只证明**图面与已冻结的 v10 网表一致、图面可读**，不证明电路设计正确。本次发现以下尚未登记的问题：

| 编号 | 级别 | 问题 | 类型 |
|---|---|---|---|
| V10-AUD-01 | **P0 / 严重** | `U4 AO8810` 内置 1.8 kΩ 串联栅阻与 `S-8261` 的 kΩ 级输出电阻分压，栅驱不足，电池负通路不能保证导通 | 确定的设计阻断缺陷 |
| V10-AUD-02 | **P1 / 高** | `F1` PTC 保持电流与电池总负载不匹配：仅 `U6` 满载就超过 70 °C 降额后的 0.96 A 保持值 | 确定的定额矛盾（以标称/手册值为据） |
| V10-AUD-03 | **P1 / 高** | `J_POWER.1` 的 5V 直接挂在 XIAO VBUS 上，载板无串联肖特基；外部由此馈入 5V 会经 USB-C 倒灌主机 | 确定的接口防护缺口 |
| V10-AUD-04 | **P2 / 中** | `U2 MAX17048` 的 GND 接系统 GND（低边保护之后）而不是电芯负端 `BAT_NEG`，电量计基准失真 | 确定的电路错误（相对于手册要求） |
| V10-AUD-05 | **P2 / 中** | 过流 1 门限约 3.0–4.2 A，`F1` 保持 1.5 A / 跳闸 3 A 且 0.30 s 只在 8 A 下给出；1.5–3 A 区间只有慢速 PTC | 前提条件：在 V10-AUD-01 栅驱修好后仍成立 |
| V10-AUD-06 | **P2 / 中** | `EXT_3V3` 满载 1.2 A 所需 5 V 侧电流没有上游保证（USB-C UFP 无 PD，默认 500/900 mA） | 设计输入/功率预算缺口，需实测确认 |
| V10-AUD-07 | **P2 / 待验证** | `D1` TVS 钳位 9.2 V，高于 `U6` 与 `MAX17048` 非 CELL 脚的 +6 V 绝对最大值 | 瞬态协同风险，正常稳态不触发 |
| V10-AUD-08 | **P3 / 文档** | README 仍混用 v9 器件（FS8205A / BC857B / BZX84C5V1），PCB 与制造文件仍是 44 器件 v9 基线 | 发布/文档风险；与既有 `P-sch-pcb-drift` 相关 |

原设计已登记的 5 个 UNRESOLVED（`P-pogo`、`P-protection-board`、`P-U5-fp`、`P-sch-pcb-drift`、`P-v10-ripple-thermal`）仍在，本次不重复计为新问题，见第 4 节。

**无实板测量**：本次为网表 + 手册 + 计算级审计。严重程度是设计风险分级，不是实测失效结论。

---

## 2. 新增发现

### V10-AUD-01（P0）AO8810 内建 1.8 kΩ 串联栅阻与 S-8261 高阻输出分压，低边保护 FET 栅驱不足

**证据来源**

- `hardware/XIAO-UNIVERSAL-BASE/sources/battery/AO8810_AOS.pdf` Rev 8.1（2024-03）：
  - p1 封装图与功能图：G1、G2 各经一只**串联 1.8 kΩ** 电阻到内部栅极；G1 控制 S1 侧 FET，G2 控制 S2 侧 FET。
  - p1 Product Summary：`RDS(on)` 典型值只在 VGS = 4.5 / 4.0 / 3.1 / 2.5 / **1.8 V** 下规定（<20 / 20.5 / 21.5 / 23 / 28 mΩ）。
  - p2 Electrical Characteristics：`VGS(th)` 0.4 / 0.7 / 1.1 V（min/typ/max）；`Rg = 1.8 kΩ`（typ，无 min/max）；`RDS(on)` 最大值在 VGS = 4.5 / 4.0 / 3.1 / 2.5 / 1.8 V 下分别给出。
- S-8261 数据手册 Rev 5.5_00（ABLIC）：
  - p8 Table 6 `OUTPUT RESISTANCE`：`RCOH / RCOL / RDOH / RDOL = 2.5 / 5 / 10 kΩ`（min/typ/max，25 °C）。
  - p9 Table 7 全温区：`1.2 / 5 / 15 kΩ`。
  - p24 Figure 10 典型应用：CO/DO 直接驱动低内阻双 N-MOS，不外加高阻栅极网络；p6 引脚表：1 DO、3 CO 为 FET 栅极输出。
- live 网表：`U3.1 DO → DW_OD → U4.4 G1`；`U3.3 CO → DW_OC → U4.5 G2`；`U4.2/3 S1 = BAT_NEG`，`U4.6/7 S2 = GND`，`U4.1/8 = PROT_COMMON_DRAIN`。DO 控放电（BAT_NEG 侧）FET、CO 控充电（GND 侧）FET，方向与引脚本身正确；问题在驱动电平。

**原理图现状**

`U3` 的 CO/DO 直接连 `U4` 栅极，没有缓冲器、外部上拉或外部驱动，完全依赖 S-8261 的 CO/DO 输出高电平驱动 AO8810 的 1.8 kΩ 内栅阻。把 CO/DO 的高电平输出看成内阻近似 `R_OH` 的源，栅极电压为：

```
V_GS ≈ VDD × Rg / (Rg + R_OH)
Rg = 1.8 kΩ (typ)，R_OH = 2.5 / 5 / 10 kΩ (25 °C，min/typ/max)
VDD ≈ VBAT_IN（R3 仅 470 Ω，静态注入微安级，压降可忽略）
```

| VDD | R_OH=2.5 kΩ（最好） | R_OH=5 kΩ（typical） | R_OH=10 kΩ（最差） |
|---:|---:|---:|---:|
| 3.0 V | 1.256 V | 0.794 V | 0.458 V |
| 3.7 V | 1.549 V | 0.979 V | 0.564 V |
| 4.2 V | 1.758 V | 1.112 V | 0.641 V |

**应该是什么**

AO8810 在 VGS < 1.8 V 时没有任何导通电阻保证；`VGS(th)` 最大 1.1 V 表示在典型 0.98 V 时器件可能未开通，最差 0.56 V 时基本截止。即使 25 °C 最好情况 1.758 V 也低于手册规定的 1.8 V 最低 `RDS(on)` 测试点；全温区 R_OH 下限 1.2 kΩ 时也仅 2.2–2.5 V，仍远低于 4 V。结果：轻则导通电阻远高于规格、压降/发热，重则电池负通路完全不导通（USB 插着时板子可能照常工作，纯电池不工作或一加载就掉电）。此前按 2×20.5 mΩ 算出的“低导通升级”不成立；旧件 FS8205A 无内栅阻，属回归。

**严重程度**

**P0 / 严重（原理图级阻断缺陷，须先整改再投板）**。不写“必然完全不通”，因为结果取决于阈值/温度分布；但按原厂规格，AO8810 的导通没有被保证。

**下一步**

1. 优先把 `U4` 换回栅极无 1.8 kΩ 串联电阻的共漏双 N-MOS（如原 FS8205A 类，或经手册核对 Rg 足够小、VGS(th)/RDS(on) 合适的替代件）；或改用电平合适的保护 IC + 低阻栅极驱动方案。不得在未核对手册的情况下仅凭“<20 mΩ/管”选 AO8810。
2. 整改后重新计算栅驱与 `OC1` 门限（见 V10-AUD-05）及 `BOD/输出电容` 时序。
3. 手边若有 v10 样板，可先在 3.0 / 3.7 / 4.2 V 电池电压下测 `U4.4`、`U4.5` 对 `BAT_NEG` 的电压以及电池通路压降（仅在完成设计复核后用限流电源试）；预期看到 VGS 被拉低到约 0.5–1.7 V 区间。

---

### V10-AUD-02（P1）F1 PTC 保持电流与电池总负载/高温降额不匹配

**证据来源**

- `sources/battery/SMD1206P150TF16_RUILON_SP-PTC-006_A6_2026-03-09.pdf`：
  - p3 表：`SMD1206P150TF/16`：`Ihold 1.50 A`、`Itrip 3.00 A`、`Vmax 16 V`、`Max Time to Trip 0.30 s @ 8 A`（最大动作时间测试电流 8 A；器件最大故障电流 `Imax 35 A`）、`Pd typ 0.8 W`、`Rimin 0.025 Ω`、`R1max 0.13 Ω`。
  - p4 温度降额表：25 °C 1.50 / 40 °C 1.28 / 50 °C 1.17 / 60 °C 1.06 / 70 °C 0.96 / 85 °C 0.77 A。
  - p10：PTC 不是开关，跳变态表面温度最高 125 °C，反复动作会继续降低 Ihold。
- live 网表：`J_BAT.1 → … → VBAT_IN → F1 → VBAT_FUSED`；`XIAO` 的 `TP_BAT`（`VBAT_FUSED`）与 `U6`/`Q2` 都在 F1 之后，两条负载电流都流过 F1。
- XIAO 官方手册 `Seeed_Studio_XIAO_ESP32-S3_Series_Datasheet-26.11.3.pdf` p43–44 Table 4-2：3.3 V 总负载能力电池供电 650 mA、USB 供电 1000 mA（均含板载，是 3.3 V 输出能力，不是模块自身耗电）。p46 板载充电约 100 mA；p47–48 Table 4-6（3.7 V 电池、无外设负载）实测 Wi-Fi TX 最大 167.72 mA。
- `docs/design-specification.md:114` 称“过流阈值同步抬升，F1 1.5 A PTC 兜底”。

**原理图现状**

`U6` 为 `EXT_3V3` 提供最高 1.2 A（Buck）/ 0.8 A（Boost）。`U6` 满载 3.3 V×1.2 A=3.96 W，若效率按手册设计取值 η=0.90，输入电流在 VIN=4.2 V 时约 **1.05 A**，在 VIN=3.7 V 时约 **1.19 A**（按 η=0.96 分别约 0.98 A / 1.12 A）。XIAO 自身实测最大消耗为 Wi-Fi TX 的 167.72 mA（3.7 V 电池、无外设负载，Table 4-6；650 mA 是 3.3 V 轨输出能力，不应计作模块耗电），因此本板电池模式满载总电流约 **1.22 A（4.2 V）至 1.36 A（3.7 V）**。40 °C 时 PTC 保持值降到 1.28 A，3.7 V 满载已超过该值；70 °C 时保持值 0.96 A，仅 U6 自身满载就超过它。25 °C 的 1.50 A 对 1.36 A 也只剩约 10% 余量。

**应该是什么**

`F1` 是电池总路径的唯一串联过流/限流元件，其 25 °C 保持值应大于最大持续电池电流（含 U6 满载 + XIAO 板载 + 外设余量），并按最高工作环温降额校核。当前 1.5 A 器件无法覆盖“U6 满载 1.22–1.36 A 总电池电流 + 任一温度降额”；若保持 1.5 A T/16，则须在规范中把 `EXT_3V3` 持续输出与最高环温限定到可核算范围（例如 70 °C 时电池模式 EXT_3V3 ≤0.8 A、85 °C 时 ≤0.6 A）。

**严重程度**

**P1 / 高**（满输出时长/温度条件下会热脱扣；不是立即失效；跳闸后 USB 插着仍可由 5V 供电，纯电池则掉电）。

**下一步**

1. 先定规格：`EXT_3V3` 持续电流、最高环境温度、是否允许 XIAO 满载同时工作。
2. 按总电流 + 温升降额选择 F1（更大保持电流的 PTC，或改用电子保险/限流方案；注意 Vmax 与电池包短路电流）。
3. 把 `F1` 置于电池总路径靠近电池一侧的布局要求写入 PCB 约束；在 BOM/测试规范中注明“PTC 的 0.30 s 是 8 A 下的最大动作时间，3–4 A 时显著更慢，不能作为该区间的快速保护”。

---

### V10-AUD-03（P1）J_POWER.1 的 5V 与 XIAO VBUS 直连，外部馈入会经 USB-C 倒灌主机

**证据来源**

- XIAO 官方手册 p45 §4.3 电源说明：“VBUS header pin mirrors the USB 5V rail; if used as an input, an external supply must be connected through a Schottky diode (anode to external supply, cathode to 5V pin) to prevent back-feeding the USB host.”
- XIAO 官方手册 p46 Figure 4-3：USB-C VBUS 直接接 5V/VBUS 节点与充电/电源路径，5V 排针就是该节点。
- live 网表 `5V` 网：`D2.2(A)`、`J_POWER.1`、`J_XIAO_R.1`、`Q2.1(G)`、`R9.1`，**没有任何串联二极管或限流器件**。
- `README.md:85` 只写“J_POWER = 1 5V / 2 3V3 / 3 GND / 4 GND；电池供电时 5V 引脚无输出”，没有写“仅输出/禁止外部馈入”；`README.md:90` 只限制逻辑脚不耐 5 V。

**原理图现状**

`J_POWER.1` 是 2.54 mm 排针的 5V 引脚，直接挂在 XIAO 的 USB VBUS 镜像节点上。外部在 `J_POWER.1` 加 5V（调试电源、其他扩展板供电或误接）时，电流会直接流向 XIAO `5V` 脚、再沿 USB-C 线缆 VBUS 流向 PC/充电器，构成主机倒灌；只有 `D2` 在 VSYS 侧，不会阻止这种反向路径。

**应该是什么**

按 XIAO 手册，在 `J_POWER.1` 与 `5V` 网之间串一只肖特基（阳极接 `J_POWER.1`，阴极接 `5V`），或在原理图/丝印/接口规范中明确 `J_POWER.1` 为输出专用并禁止外部馈入；若希望保留由该脚供电的能力，推荐前者的同时保留防倒灌标注。

**严重程度**

**P1 / 高**（系统级安全/接口风险；取决于用户是否把 J_POWER.1 当 5V 输入，但扩展板 5V 排针通常被视为可双向电源脚）。

**下一步**

1. 设计决策：`J_POWER.1` 只作输出还是允许输入。
2. 只作输出：在丝印/原理图注记“5V OUT ONLY”，并在 README §接口表和第 85 行补充禁止外部馈入；允许输入：加串联肖特基和自恢复保险/限流。
3. 不要把“5V 引脚无输出”当作“禁止输入”的等效说明。

---

### V10-AUD-04（P2）MAX17048 的 GND 取了系统 GND（P−）而非电芯负端，电量计读数含低边保护管压降

**证据来源**

- `sources/analog/MAX17048-MAX17049.pdf`：
  - p6 引脚说明：pin 4 `GND` = **negative battery terminal**；pin 3 `VDD` = positive battery terminal（MAX17048）；pin 2 `CELL` = positive battery terminal；p15 Figure 14 典型 1S 应用：`VDD`/`CELL` 接电池正、`GND` 接电池负、0.1 µF 就近旁路，`QSTRT` 接地，`ALRT` 悬空（图注/表 3）。
  - p2：`VDD` 工作范围 2.5–4.5 V，SDA/SCL/ALRT 绝对最大 -0.3…+5.5 V（与 VDD 无关）。
- live 网表：
  - `U2.2 CELL = VBAT_IN`、`U2.3 VDD = VBAT_IN`（在 Q1 之后、F1 之前）；
  - `U2.1 CTG = GND`、`U2.4 GND = GND`、`U2.6 QSTRT = GND`、`U2.9 EP = GND`；
  - `U4` 是低边保护：`BAT_NEG`—FET1/FET2—系统 `GND`，即系统 GND 是保护后的 P−，不是电芯负端。

**原理图现状**

电量计测的是 `VBAT_IN − 系统GND`，比 `VBAT_IN − BAT_NEG` 多减去了 `U4` 低边双管压降（以及 Q1 在 VBAT_RAW→VBAT_IN 上的压降，若以电芯正为基准）。粗算：若 `U4` 两管均充分导通按 2×20.5 mΩ=41 mΩ，1.4 A 时 U4 压降 ≈57 mV；加上 Q1（约 8 mΩ）≈11 mV，合计约 68 mV（实际还取决于栅驱；见 V10-AUD-01）。放电时读数偏低、充电时偏高。ModelGauge 用电压作为 SOC 基准；相对 ±7.5 mV/cell 的标称精度，这一系统误差不可忽略。低边保护关断后 `U2` 的 GND 与 VDD 同电位，电量计掉电、SOC/配置丢失（系统本身也会断电）。

**应该是什么**

`U2` 的 GND（含 CTG/QSTRT/EP）应接电芯负端 `BAT_NEG`，VDD/CELL 接电芯正端（或至少以电芯负端为基准），并保持 0.1 µF 旁路在 VDD 与 BAT_NEG 之间。若坚持系统侧接地，应改用能差分采样电芯电压的电量计，不能直接用 MAX17048 的系统 GND 方案。注意改接后 SDA/SCL 为系统域电平，在保护断开时需要评估电芯负端与系统 GND 间的电位差（本手册 SDA/SCL 耐 5.5 V，需在整机条件下复核，不得直接照搬）。

**严重程度**

**P2 / 中**（SOC 精度显著劣化；保护动作时电量计复位）。

**下一步**

1. 把 `U2.1/4/6/9`（CTG/GND/QSTRT/EP）与 `C1` 的接地端改为 `BAT_NEG`；或改用差分电压采样电量计。
2. 复核改接后 I²C 总线在保护断开/充电器接入时的共模范围与上拉电平（SDA/SCL 5.5 V 容忍是加分项，但地偏移下逻辑仍须在 VIH/VIL 内）。
3. 首板用精密源/4 线测量对比 MAX17048 读数与实测电芯电压，验证 SOC 偏差。

---

### V10-AUD-05（P2，前提：V10-AUD-01 修复后）过流 1 门限约 3.0–4.2 A，与 F1 保持 1.5 A / 跳闸 3 A 的保护配合不成立

**证据来源**

- S-8261 数据手册 p5 选型表：`S-8261ACSMD-G4ST2U`（G4S 组合）`VIOV1 = 0.150 V`、`VIOV1` 精度 ±0.015 V（25 °C）、全温 ±0.021 V（p8/p9 Table 6/7）；检测对象是 `VM–VSS` 电压，即低边 FET 的 `I×RDS(on)`（p15、p18–p20）。
- AO8810 p1：`RDS(on)` max 20.5 mΩ @ VGS=4.0 V、21.5 mΩ @ 3.1 V、23 mΩ @ 2.5 V（每管）。
- RUILON F1 p3–4：Ihold 1.5 A、Itrip 3.0 A；0.30 s 最大动作时间是在 **Imax=8 A** 下给出。

**计算（仅在栅极被充分驱动、VGS≥3–4 V 时成立）**

两只 AO8810 串联构成低边通路的检测电阻：

- VGS=4.0 V：2×20.5=41 mΩ → `I_OC1 = 0.135/0.041…0.165/0.041 = 3.29–4.02 A`（25 °C）；全温 `0.129…0.171 V` → 3.15–4.17 A。
- VGS=3.1 V：2×21.5=43 mΩ → 25 °C 3.14–3.84 A。

也就是 **OC1 约 3.0–4.2 A**。`S-8261` 的 tOV1 仅 9 ms，会先于 PTC 动作；而在 1.5–3 A 区间，S-8261 不动作，只靠 F1 的 PTC 慢动作（3 A 时没有 0.30 s 保证；0.30 s 对应 8 A）。所以“F1 1.5 A PTC 兜底过流”并不成立：在 1.5–3 A 区间没有快速电子过流保护；在 3–4.2 A 区间是 S-8261 先动，而它的门限随温度、VGS、RDS(on) 离散。

**应该是什么**

低边检测电阻 × 保护 IC 的门限应与电池包/电芯允许持续电流及 F1 的 Ihold/Itrip 曲线配套定义：通常选 `I_OC1` 小于 PTC 必须跳闸的电流、大于最大持续负载；若用 PTC 作为后备，需要核算整个过流范围的时序，而不是引用 0.30 s @8 A。当前设计缺少“电芯允许持续/脉冲电流”与“最大持续负载”的数值，故不能确认保护配合；本项也与既有 `P-protection-board` 相关。

**严重程度**

**P2 / 中（前提条件：先修复 V10-AUD-01；否则讨论门限没有意义）**。

**下一步**

1. 确定电芯规格（持续放电、允许过流/短路电流）和最大持续负载（见 V10-AUD-02）。
2. 换用合适 RDS(on)/VGS(th) 的低边双 N-MOS 后重算 `I_OC1` 的 min/typ/max（含全温），与 F1 的 Ihold/Itrip 曲线对照；必要时选不同 VIOV1 的 S-8261 型号或调整检测电阻（当前无独立检测电阻）。
3. 首板实测过流 1/过流 2/短路三级门限与延迟。

---

### V10-AUD-06（P2）EXT_3V3 1.2 A 额定缺少 5V 上游电流预算/协议保证

**证据来源**

- XIAO 官方手册 p45：USB-C 为 UFP，CC1/CC2 各 5.1 kΩ 下拉，无 PD，仅 5 V；USB 默认 USB 2.0 500 mA / USB 3.0 900 mA（USB 规范）。
- XIAO 官方手册 p44 Table 4-2：3.3 V 总负载能力 USB 供电 1000 mA、电池供电 650 mA（均含板载；是 XIAO 的 3V3 轨能力，不是 EXT_3V3）。另 VBUS 负载测试 2.3 A（Plus）/2.8 A（Sense）**仅 <10 s、0.25 V 压降**。
- live 网表：`VSYS` 来自 `D2`（5V 经 SS34）或 `Q2`（VBAT_FUSED 经 AO3401A）；`U6` 输出 `EXT_3V3` 1.2 A Buck / 0.8 A Boost。

**原理图现状**

若仅插 USB-C 并让 U6 输出 1.2 A@3.3 V，VSYS 侧需约 0.95–1.05 A（按 η 0.9–0.96），还不含 XIAO 自身负载；USB 主机默认 500 mA 时不足，USB 3 900 mA 时也只剩很少余量；手册的 2.3/2.8 A 是 <10 s 测试值，不能等同于持续供电保证。用电池时由电池包经 F1 供，但受 V10-AUD-02 的 PTC 限制。

**应该是什么**

在规格中明确 `EXT_3V3` 持续输出能力的前提：5V 源类型/能提供的持续电流，或限制 USB-only 时的最大负载；需要有输入限流/降额策略或更大电流的供电输入方案（不能被 USB 协议协商保证时，应标注“需外部 5V ≥X A 电源/电池”）。

**严重程度**

**P2 / 中（设计输入缺口；不是原理图连线错误，但影响标称 1.2 A 是否能兑现）**。

**下一步**

1. 明确系统目标：USB-only 满载 1.2 A 是否是要求？
2. 若是，需要核实/提升上游 5V 持续供电能力（例如在符合 USB 规范的前提下做 PD 或外部 5V 输入 + 肖特基；或对输入电流做限流并降低 USB-only 输出定额）。
3. 首板用电子负载测：USB-only、单电池、USB+电池、USB 充电中 4 种工况下 EXT_3V3 的持续带载与热。

---

### V10-AUD-07（P2 / 待验证）D1 TVS 钳位电压高于下游 +6 V 绝对最大值

**证据来源**

- 设计输入 `design/design-inputs-v10-sgm62112-20261221.json` 中 `SMF5.0A` 数据：`VRWM=5.0 V`、`VBR=6.4–7.0 V`、`VC=9.2 V`（LCSC 页面，原始 PDF 未在 sources/ 归档）。
- SGM62112 数据手册 Rev A.3 p2：VIN/VINA/SW1/SW2/VOUT/MODE/EN/FB 绝对最大 -0.3…+6 V。
- MAX17048 数据手册 p2：除 CELL 外其余引脚绝对最大 -0.3…+6 V（CELL -0.3…+12 V）。
- live 网表：`D1.1(K)=VBAT_RAW`、`D1.2(A)=GND`；`Q1` 是串联 P-MOS，不限制正向瞬态；`D1` 之后接 `Q1`、`C1`、`U2 VDD`，并经 `F1`（慢速 PTC）到 `VBAT_FUSED`、`Q2`、`U6`。

**原理图现状**

正常电池 ≤4.35 V，TVS 不动作，无问题。热插拔/浪涌时 D1 的钳位电压（9.2 V@规定 IPP）高于 U6 和 MAX17048 非 CELL 引脚的 +6 V 绝对最大值；Q1 在正向瞬态时导通，不会阻断残余电压向 VBAT_IN/VSYS 传播。这是瞬态协同问题，不能从稳态网表判断是否一定损坏；需要知道实际浪涌电流、回路寄生电感和上升时间。

**应该是什么**

TVS 选型/布局应保证在预期热插拔与 ESD 电流下，被保护引脚的瞬态电压在绝对最大额定内（至少做实测/SPICE 瞬态核验）；必要时降低 TVS 钳位（仍需 VRWM 高于 4.35 V 最高电池电压并留裕量）或加二级限流/滤波，并保证 D1 到连接器/VBAT_RAW 的回路面积最小。

**严重程度**

**P2 / 待验证风险**（不作为确定失效；不在正常稳态触发）。

**下一步**

1. 用实际电池包/线缆热插拔（不同电缆长度、有无预充）在 VBAT_IN/VBAT_FUSED/VSYS 处测瞬态峰值；并做 IEC 61000-4-2 接触/空气放电（若产品要求）。
2. 对照 D1 原厂完整 I-V 曲线与峰值脉冲电流计算实际钳位；如超 +6 V，调整 TVS 或加抑制。

---

### V10-AUD-08（P3 / 文档与交付一致性）README 混用 v9/v10，生产文件仍是 v9 44 器件

**证据来源**

- `hardware/XIAO-UNIVERSAL-BASE/README.md` 顶部与 `:8-9` 正确描述 v10（D2 SS34、Q2 AO3401A、U4 AO8810、D1 SMF5.0A、D3 USBLC6、FB1+C13）；但：
  - `:48`、`:105`、`:113`、`:116`、`:148` 仍写 `U4 FS8205A / C2830320`；
  - `:107` 仍列旧钳位支路 `D1 BZX84C5V1-13-F + R6 100 kΩ + Q2 BC857B`；
  - `:132` BOM 行 D1 仍为 `BZX84C5V1-13-F / C672380`；
  - `:140` Q2 仍为 `BC857B / C59205` 且写“PCB 绑定仍 C3199987”。
- `docs/verification.md` §0 已明确：v10 原理图已更新；PCB 仍为 v9 44 器件态，未做 v10 ECO；`manufacturing/` 的 Gerber/BOM/CPL 仍是 v9 44 器件版（`README.md:28/37/151/164`）。项目元数据、描述仍是旧链（DW01A/AO3401A/1 A PTC）。
- live 工程名为 `XIAO 通用扩展底板 v9.eprj3`（只是项目文件名，内容是 v10），`docs/design-specification.md:3` 仍写“适用工程：… v9.eprj3 …58 器件”可接受，但容易误读。

**原理图现状/影响**

最新原理图 v10 与仓库中同名 README/BOM/制造包并不一致；若按现有 `manufacturing/` 打样会得到 v9（44 器件，不含 SGM62112、AO8810、USBLC6、FB1 等），与已审的 58 器件 v10 原理图不是同一块板。README 中 FS8205A/BC857B/BZX84C5V1 仍会误导采购和后续维护；尤其是当前 V10-AUD-01 需要替换 U4 时，采购文档自相矛盾会加剧错误。

**应该是什么**

README 只保留当前 v10 一致描述；历史 v9 内容移入归档或删除；制造输出在 v10 PCB ECO + DRC + 重导出完成前不得被当作 v10 生产文件使用。`docs/verification.md` 已将 `P-sch-pcb-drift` 登记为 UNRESOLVED，但 README/采购描述仍有独立错误，需要一并修正。

**严重程度**

**P3 / 发布与文档风险**（不改变 v10 网表，但会实际导致投错版；与 `P-sch-pcb-drift` 不同源）。

**下一步**

1. 在 v10 设计整改（V10-AUD-01/02/03 等）完成后，执行 EasyEDA Pro 原理图→PCB ECO，补齐 14 个新增/升级器件，重新布线，再刷新 BOM/CPL/Gerber 与 README。
2. 修正 README 的 v9 残留段落并加“当前原理图版本 / PCB 版本 / 制造文件版本”三行状态表。
3. 在完成前，任何打样/下单前检查应拒绝使用 `manufacturing/` 旧包。

---

## 3. 本次核对通过/已排除的项（避免误报）

| 项 | 结论与依据 |
|---|---|
| XIAO 排母引脚顺序 | 官方数据手册 p27 Figure 3-1：左侧自上而下 D0–D6；右侧自上而下 VBUS(5V)/GND/3V3/D10/D9/D8/D7。与 `J_XIAO_L/R` 网表完全一致（pin1 在上，USB-C 朝上）。 |
| U6 固定输出版 FB | p3：固定输出版 FB 直接接 VOUT；本图 `U6.10 FB = EXT_3V3`、`U6.1 VOUT = EXT_3V3`，正确；无需外部分压/CFF。 |
| U6 MODE/SYNC、EN | p3/p4：MODE 高=forced PWM，不可悬空；R8 10 kΩ 上拉 VSYS，正确。EN 由 XIAO_3V3 经 R6 10 kΩ/R7 100 kΩ 分压约 3.0 V，VIH 1.2 V，正确。EN 仅取 XIAO_3V3 高阻节点，无 3V3 轨并联倒灌。 |
| U6 电感/输出电容标称值 | L1 2.2 µH，饱和 4–5 A > SGM62112 限流（ISW typ 2.4 A）；2×22 µF/25 V 0805 X5R + 100 nF 标称满足输出电容要求（**有效容量/偏置曲线未实测，见待验证**）。 |
| U6 输入电容 | C8 10 µF/50 V 0805 + C11 100 nF 标称满足 ≥4.7 µF；但数据手册要求“有效”4.7 µF 且靠近 VIN/PGND，Murata 归档资料无直流偏置曲线，**留作低优先级待验证**（不作为失败）。 |
| S-8261 外围 R3/R4/C3 | R3 470 Ω、C3 100 nF、R4 2 kΩ 均在 ABLIC 手册 p24 典型应用推荐值范围内；DP（pin4）悬空；VDD 经 R3 取 VBAT_IN（Q1 后、F1 前），F1 跳闸后保护 IC 仍有 VDD，合理。 |
| S-8261 极性/引脚 | live 网表：1 DO、2 VM、3 CO、4 NC、5 VDD、6 VSS，与 p6 一致；CO→G2（GND 侧 FET）、DO→G1（BAT_NEG 侧 FET），充/放电 FET 方向正确。 |
| Q1 CSD25402Q3A | TI 数据手册 SLPS454B（2016-01）p1 引脚图：1–3 D、4 G、5–8 S（EP 5–9 S）；live 网表一致。R5 100 kΩ 下拉、体二极管方向支持充电，防反接（P 沟道 D=VBAT_RAW、S=VBAT_IN）合理。 |
| Q2 AO3401A 双源切换 | live：G=5V、S=VSYS、D=VBAT_FUSED；USB 在时 VGS≈+0.5 V 关断且体二极管反偏；USB 断开时 R9 拉低导通。与 AO3401A p1（VGS ±12 V、RDS 60 mΩ@4.5 V）相容。Q2 栅极无分压问题。 |
| D2 SS34 | 40 V/3 A 肖特基 K→VSYS、A→5V，USB 供电路径极性正确；电池时不向 5V 轨反灌（5V 轨经 R9 0 V）。 |
| U4 AO8810 引脚与符号 | live：1/8=D1/D2、2/3=S1、4=G1、5=G2、6/7=S2，与 AOS p1 TSSOP-8 顶视一致；体二极管极性/共漏结构正确（但栅驱见 V10-AUD-01）。 |
| D3 USBLC6-2SC6 | ST DS4260 Rev 7 p1：1/6=I/O1、2=GND、3/4=I/O2、5=VBUS；本图 pin5 接 EXT_3V3。数据手册 p6/p9 的典型应用允许 pin5 接 3.3 V/VCC；standoff 6 V（VRM 5.25 V 漏电流 ≤150 nA）在 3.3 V 轨正常。判为可接受（正向 ESD 会被导向 3.3 V 轨，C6/C7 需靠 pin 就近，属布局/实测项，不是网表错误）。 |
| U5 TMP102 | live：1 SCL、2 GND、3 ALERT(NC)、4 ADD0=GND、5 V+=EXT_3V3、6 SDA；与 TI SBOS397I 一致。ADD0=GND→0x48，与 MAX17048 0x36 不冲突；ALERT 未用可悬空；封装 SC-89-6 本体 1.6×1.2 mm 与 DRL/SOT563 尺寸相符（`P-U5-fp` 仍按既有 UNRESOLVED 保留）。 |
| U2 MAX17048 引脚/NC/I²C | 引脚 1 CTG=GND、5 ALRT=NC、6 QSTRT=GND、7 SCL、8 SDA、9 EP=GND，均与 p6 一致（GND 参考问题见 V10-AUD-04）；SDA/SCL 绝对最大 5.5 V，电池拔出/EXT_3V3 仍供电时无引脚过压损伤。 |
| I²C 上拉/地址 | R1/R2 2.2 kΩ 至 EXT_3V3；4 路排针与 U2/U5 同网；地址 0x36/0x48 正确；NC 引脚未误接。长电缆电容需按文档限制（未计入 400 pF 预算）。 |
| D1 极性 | live：pin1=K→VBAT_RAW、pin2=A→GND，单向 TVS 方向正确（钳位等级风险见 V10-AUD-07）。 |
| 网表一致性 | live 回读 2026-12-22 00:33 与归档 `evidence/power-upgrade-sgm62112-20261221/v10-full-dump.json` 相比：只有 `J_DEBUG_B` 的 `LCSC Part Name` 一个 CJK 字符差异（“方针”→“����针/直插”乱码），所有器件型号、引脚、网名一致；原生 ERC `[]`。 |

---

## 4. 原设计已登记、仍未关闭的项

这些不是本次新发现；列出是为了避免“5 关通过 = 可投产”的误读：

1. `P-sch-pcb-drift`：PCB 仍为 v9 44 器件，未执行 v10 ECO，未为 SGM62112/U6 做开关电源低回路布局与重布线、未重跑 DRC。**当前 `manufacturing/` 的 Gerber/BOM/CPL 不是 v10 的。**
2. `P-v10-ripple-thermal`：SGM62112 的 20 MHz 带宽纹波、满载温升、开关节点振铃、双源热插拔均未实板测量。输入 C8/C11、输出 C9/C10 的直流偏置有效容量和 L1 饱和余量（标称 4–5 A）也未有实测曲线；Murata 归档资料不含偏置曲线，属待确认项。
3. `P-pogo`：10 颗 YZ160415119P-01 顶针与 H5.7 排母的压缩行程/接触压力、板弯保持力未实测；XIAO BAT+/BAT− 顶针定位未做实物对位；pogo 仅按 XIAO S3 SMD 封装建模，不承诺 C3/C6。
4. `P-protection-board`：S-8261 G4S 的 VCU=4.35 V（+25 mV/−55/+40 mV 全温）对 4.2 V 电芯/充电器（SGM40567，4.2 V、约 100 mA 充电）的匹配需电芯规格确认；充电电流/温升、PTC 动作与顶针电阻等均未实测。按手册 SGM40567 的 4.2 V（±? 容差）相对 4.35 V 留有一定余量，但应使用电芯数据表最终确认。
5. `P-U5-fp`：TMP102 工程封装名为 `SC-89-6_L1.6-W1.2-P0.50-LS1.6-BL`，与 TI 推荐的 DRL/SOT563 外形尺寸一致（本体 1.6×1.2 mm），但 TI 示例板图行距与工程焊盘有差异；焊点与 IPC 计算/实板确认未做，保留 UNRESOLVED。
6. ERC 覆盖缺口：`designRule` 中引脚冲突矩阵 `enforce=false`，原生 ERC 0 错不能证明电气类型（输入/输出/电源）无冲突；本次 58 器件引脚均为人工/脚本对照手册核对。
7. 所有电气/热/机械项目均**未实板验证**；本报告不宣称任何实测通过。

---

## 5. 本次审计的取证方式与可复核入口

- **live 回读**：EasyEDA Pro 4.1.128 内置 CLI，会话 `612bfcc7-7395-41bb-9fd0-ae8f29b0bebb`，脚本调用 `eda.sch_Document.waitForAllDocsConsistent()` → `eda.sch_Netlist.getNetlist()` → `eda.sch_Drc.check(true,false,true)`；结果文件 `/tmp/audit_v10/live_read_out.json`（本次工作副本，非持久）。live `netlist` 与归档 `v10-full-dump.json["value"]["netlist"]` 逐组件/逐脚比较，仅 `J_DEBUG_B` 的 `LCSC Part Name` 有 1 个字符的元数据差异，电气连接 0 差异。
- **逐脚来源**：`evidence/power-upgrade-sgm62112-20261221/v10-full-dump.json`（已入库）的 `value.netlist` 含 58 器件 `props` 与 `pinInfoMap`；本报告所有网表断言可从中独立复核。
- **手册版本**：
  - `sources/battery/AO8810_AOS.pdf`（AOS Rev 8.1，2024-03）
  - `sources/battery/AO3401A.pdf`（Rev 3.1）与 `sources/battery/SMD1206P150TF16_RUILON_SP-PTC-006_A6_2026-03-09.pdf`
  - `sources/analog/MAX17048-MAX17049.pdf`
  - `sources/protection/USBLC6-2SC6_ST.pdf`（DS4260 Rev 7，2021-12）
  - SGM62112：SG Micro，Rev A.3，2025-03（`https://www.sg-micro.com/en/product/1908`，本次下载到 `/tmp/audit_v10/pdfs/SGM62112.pdf`）
  - S-8261：ABLIC，Rev 5.5_00（LCSC 托管 ABLIC PDF，本次下载到 `/tmp/audit_v10/pdfs/S8261_E.pdf`）
  - TMP102：TI SBOS397I，2024-06（`https://www.ti.com/lit/ds/symlink/tmp102.pdf`）
  - XIAO ESP32-S3 Series Datasheet 26.11.3（`https://files.seeedstudio.com/wiki/XIAO/Seeed_Studio_XIAO_ESP32-S3_Series_Datasheet-26.11.3.pdf`，p27 引脚图、p43–47 电源与充电）
  - CSD25402Q3A：TI SLPS454B，2016-01（`https://www.ti.com/lit/ds/symlink/csd25402q3a.pdf`）
- **独立核算**：`/tmp/audit_v10/verify_findings.py` 从 live netlist 读取引脚，做了 15 项断言（U3/U4 连接、焊盘网、PTC/栅驱数字、MAX17048 接地、5V 网、D3.5 等），15/15 通过。该脚本为本次审计临时工作文件，未改动仓库设计文件；报告中的公式可直接复算。
- **本次改动**：仅新增本审计报告文件；未修改原理图、PCB、制造文件、设计输入或 `CHANGELOG.md`。

