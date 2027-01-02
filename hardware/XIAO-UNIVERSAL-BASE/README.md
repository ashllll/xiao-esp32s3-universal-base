# XIAO ESP32-S3 通用 2.54 mm 排母扩展底板 v14.1（64 器件双页 A4 原理图 · 对称四层 PCB）

> **适用型号**：仅适配 **Seeed XIAO ESP32-S3**（2×1×7P `H5.7` 矮排母 + 10 颗底部通孔弹簧顶针，坐标严格对应 XIAO ESP32-S3 官方底面测试焊盘，实测偏差 `≤0.001 mm`，**不兼容 XIAO ESP32-C3 / C6**）。
> **当前状态（2026-12-27 · v14.1 轻量收口定稿版）**：在 `v14` 基线上完成全仓零信任复审与 `v14.1` 轻量收口——双页 A4 原理图（`1_PWR` + `2_MCU`，64 器件 / **42 条显式命名网络、0 条 `$2N*` 自动网名** / 208 脚）消除 `R6/GND` 与 `USB_DP/D3` 文字重叠（**全部 7 类几何重叠 = 0**）、统一 `1x4P/1x6P` 排针 `Value` 并校准全部手册参数注释；四层对称 `JLC04161H-7628` PCB（**58.0 × 47.5 mm**，顶部中央 **26.84 mm** USB-C 净空走廊）完成 7 处偏移位号丝印（`R5/R11/RSENSE/FB1/C_REG/U3/R7`）本体旁归位、清零微米端点舍入残桩与 `L3 5V` `135°` 回折，并新增预剔除 22 颗后焊插件的 **`XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.{csv,xlsx}`（42 行纯贴片清单）**。通过冷重开原生 ERC=`[]`、`check_sch_rules.py` **0 ERROR / 0 WARN**、冷重开原生严格 DRC=`[]`、`cli_bridge.py --drc` `passed: true`、`gerber_gate.py --strict-dfm` `passed: true`、`design_inputs_check.py --require-ready` `ready_for_freeze: true` 及 **24 份本地 `%PDF-` 原厂手册 100% 覆盖（30/30 唯一 BOM 料号 = 64/64 器件）**。**尚未打样或进行实板通电/机械验证。**

## 0. 视觉总览（成品渲染 · 3D 模型 · 四层 PCB · 双页原理图）

### 成品外观与 3D 装配模型（STEP 64/64 全模型）

| 3D 顶层等轴测成品渲染 | 2D 顶层成品预览 |
| :---: | :---: |
| ![3D Top Isometric](../../docs/assets/hardware/pcb-3d-top-iso.png) | ![2D Top Finished](../../docs/assets/hardware/pcb-2d-finished-top.png) |
| **3D 顶层正视装配图** | **3D 底层等轴测成品图** |
| ![3D Top Orthographic](../../docs/assets/hardware/pcb-3d-top-ortho.png) | ![3D Bottom Isometric](../../docs/assets/hardware/pcb-3d-bottom-iso.png) |

### 四层 PCB 版图与 Gerber 叠层设计（`JLC04161H-7628`）

![PCB All Layers CAD Layout](../../docs/assets/hardware/pcb-layout-all-layers.png)

| EDA 顶层布局布线（`L1 Top`） | EDA 底层布局布线（`L4 Bottom`） |
| :---: | :---: |
| ![PCB Top Layout](../../docs/assets/hardware/pcb-layout-top.png) | ![PCB Bottom Layout](../../docs/assets/hardware/pcb-layout-bottom.png) |
| **`L1 Top (.GTL)` Gerber** | **`L2 GND (.G1)` Gerber** |
| ![Gerber L1 Top](../../docs/assets/hardware/gerber-L1-top.png) | ![Gerber L2 GND](../../docs/assets/hardware/gerber-L2-gnd.png) |
| **`L3 PWR (.G2)` Gerber** | **`L4 Bottom (.GBL)` Gerber** |
| ![Gerber L3 PWR](../../docs/assets/hardware/gerber-L3-pwr.png) | ![Gerber L4 Bottom](../../docs/assets/hardware/gerber-L4-bottom.png) |

### 双页 A4 模块化原理图设计

#### Sheet 1/2：`1_PWR` — 电源与保护
![Schematic Sheet 1_PWR](../../docs/assets/hardware/sch-1-pwr.png)

#### Sheet 2/2：`2_MCU` — 主控与接口
![Schematic Sheet 2_MCU](../../docs/assets/hardware/sch-2-mcu.png)

---

## 1. 交付文件与入口

| 类别 | 位置 | 说明 |
|---|---|---|
| 可编辑工程（`.eprj3`） | [project/](project/) | `XIAO 通用扩展底板 v14.eprj3`（`v14.1` 内容）、`sch/XIAO-BASE-V14-SCH/{1_PWR,2_MCU}.esch2`、`pcb/XIAO-BASE-V14-PCB.epcb2`、`XIAO_UNIVERSAL_BASE_V14_1.epro2`、`sha256.txt` |
| 制造与 3D 文件 | [manufacturing/](manufacturing/) | `gerber.zip`、BOM（`.csv`/`.xlsx`，30 行 / 64 器件）、全量 CPL（`.csv`/`.xlsx`，64 行）、**纯贴片 `CPL_SMT_ONLY`（`.csv`/`.xlsx`，42 行，嘉立创 SMT 下单直接上传）**、`XIAO_UNIVERSAL_BASE_NETLIST.enet`、`XIAO_UNIVERSAL_BASE_PCB.pdf`、`XIAO_BASE_V14_1_3D.step`、`sha256.txt` |
| 正式归档包 | `../XIAO_UNIVERSAL_BASE_V14_1.zip` · `../XIAO_UNIVERSAL_BASE_V14_1.epro2` | 完整 v14.1 工程 + 制造包 + 纯贴片 CPL + 文档 + 契约镜像 |
| 设计契约与输入 | [design/v14.1-pin-net-contract.json](design/v14.1-pin-net-contract.json) · [design/design-inputs-v14.1-20261227.json](design/design-inputs-v14.1-20261227.json) | 64 器件 / 42 显式命名网络 / 208 脚（202 连接 + 6 显式 NC）逐脚契约与冻结设计输入（`design_inputs_check.py --require-ready` PASS） |
| 设计规范与验证 | [docs/design-specification.md](docs/design-specification.md) · [docs/schematic-constraints.md](docs/schematic-constraints.md) · [docs/verification.md](docs/verification.md) | 架构规范、EDA 防复发约束、零信任实测证据与 v14.1 收口台账 |
| 原厂数据手册 | [sources/](sources/) · [sources/datasheets-manifest.json](sources/datasheets-manifest.json) | **24 份**本地校验 `%PDF-` 魔数与 SHA-256 的原厂 PDF（**100% 覆盖 30/30 唯一活跃 BOM 料号 / 64/64 器件**，`externalVerifiedOnly: []`） |

> 嘉立创 EDA 直接导出的 `.csv` 为 **UTF-16LE + TAB** 格式；嘉立创 SMT 贴片下单请优先上传 **`XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.xlsx`（或 `.csv`）**，避免将耐温仅 `200 °C` 的 `J_XIAO_L/R` 母座及 `TP_*` 顶针误入回流焊。

## 2. 系统架构与核心电路规格（v14.1 校准基线）

| 模块 | 现行 v14.1 实现 | 关键约束与工程取舍 |
|---|---|---|
| 板框、USB-C 净空与对称叠层 | **58.0 × 47.5 mm**（R2.54 圆角，无 M3 孔）；**嘉立创 `JLC04161H-7628` 标准对称四层 1.6 mm 叠层**（`Top 1.378 / PP 8.283 / GND_L2 0.689 / FR4 41.929 / PWR_L3 0.689 / PP 8.283 / Bottom 1.378 mil`，**必选绿油 Green Solder Mask**） | 对称层压杜绝回流翘曲；顶部中央 **26.84 mm 无遮挡 USB-C 插拔净空走廊**（`X∈[15.58, 42.42], Y∈[31.7, 47.5] mm`）；板面局部连续工作温度 **`≤85 °C`**（`X5R` MLCC 温限） |
| XIAO 承接与通孔顶针 | `J_XIAO_L/R`（2×1×7P `PM2.54-1x7PZZ-H5.7`）+ 10 颗 `TP_*`（`YZ160415119P-01`，Ø0.90 mm 通孔、**顶/底 0 锡膏**） | **仅适配 XIAO ESP32-S3**；`J_XIAO_L/R` 塑体最高耐温 `200 °C/30–60 s`（严禁进无铅回流炉），与 `TP_*` 一律在 **SMT 回流焊后进行后焊 THT 装配**；配标配公排针落座 8.2–9.3 mm |
| 双向防反接与锁死耗电边界 | `Q1 (TI CSD25402Q3A, SLPS454B)` + `Q3 (AO3400A)` + `R5 (100 kΩ)` + `R10 (1 MΩ)` + `R11 (10 kΩ)` | `Q1` `V_GS(th) = -0.65 / -0.90 / -1.15 V`（`SLPS454B` p.3），`R5 = 100 kΩ` 抑制 `Q3` 高温 `I_DSS`；过放锁定时电芯静态耗电合计 **`~25.2 µA @2.5 V`**（`R5+R11+Q3` 支路占 `22.73 µA`，`R10` 占 `2.50 µA`，1000 mAh 电芯留约 1 个月补电窗口，**禁长期带过放空电芯存放**）；插接第三方 PH2.0 锂电前务必核对红黑线序与板面 `J_BAT`（`1=+ / 2=-`）一致 |
| 锂电保护、浪涌与持续电流定额 | `U3 (S-8261ABRMD-G3RT2U, Rev 5.5_00)` + `U4 (FS8205A)`；`D1 (ESD4V5D3BA)`；`F1 (RUILON SMD1206P200TF, 2.0 A / 6 VDC)` | `D1` `V_RWM = ±4.5 V`（`V_CL = 5.0–5.5 V typ / 7.0–7.5 V max@1–20 A`）：**严禁接入 >4.35 V 电源（仅限单节 1S 锂电）**；综合 `SGM62112` 升压区 `800 mA` 上限（`2.5 V < VIN ≤ 3.8 V`）与 `F1` 降额（`I_hold = 2.00/1.58/1.42/1.17/0.93 A @25/50/60/70/85 °C`）：**典型 `VBAT≥3.6 V`：`≤0.80 A@25~50 °C / ≤0.70 A@60 °C / ≤0.60 A@70 °C / ≤0.40 A@85 °C`；低压 `VBAT=3.0 V`：`≤0.80 A@25 °C / ≤0.65 A@50 °C / ≤0.55 A@60 °C / ≤0.45 A@70 °C / ≤0.30 A@85 °C`；USB 5 V：`≤1.20 A`** |
| 双源切换与超低静态 `EXT_3V3` | `D2 (SS34)` + `Q2 (TI CSD25402Q3A, C111356)` + `R9 (2.2 kΩ)` → `VSYS` → `U6 (SGM62112-3.3, Rev A.2)` + `R8 (10 kΩ → GND)` + `L1 (2.2 µH)` → `EXT_3V3` | `Q2` 为 TI `CSD25402Q3A`（`SLPS454B`: `R_DS(on) = 7.7/8.9 mΩ @-4.5 V`、`13.3/15.9 mΩ @-2.5 V`、`74/300 mΩ @-1.8 V`，满载电池工作区间建议 **`VBAT ≥ 3.0 V`**；首板须在 `85 °C` 复测 `D2` 反漏在 `R9` 上的栅极残压）；`R8` 接 `GND` 启用 Auto PFM/PWM（轻载 `I_Q = 35 µA typ`）；`EXT_3V3` 与 `XIAO_3V3` 严禁并联 |
| 电量计、`B3435` NTC 与 `0x49` 温感 | `U2 (MAX17260SETD+)` + `RSENSE (10 mΩ 1% 1 W)` + `NTC1 (TDK NTCG163JF103FT1S, 10 kΩ ±1% B3435)`；`U5 (TMP102AIDRLR)` | `NTC1` 为 `TDK NTCG163JF103FT1S`（`C406719`, `±1%`, `B25/85=3435 K ±1%`，显式命名 `MAX_TH / MAX_REG`），匹配 `MAX17260` 默认温度系数；`U5` `V+/ADD0/C6` 接 `XIAO_3V3`，地址设为 **`0x49`**（释放 `0x48` 供外接 `ADS1115`）；`J_I2C1–4` 线序为 **`GND / 3V3 / SDA / SCL`**（**勿直插反序 Seeed Grove 线缆**） |
| USB 信号完整性与丝印归位 | 4× I²C、SPI、UART、6P 模拟/GPIO、4P 电源（`5V OUT ONLY`）、2×6P 调试（`J_DEBUG_A` / `J_DEBUG_B`） | `USB_DP/DN`（`w=0.16/gap=0.16 mm`，`Z_diff ≈ 110 Ω`，总长 `33.6/28.1 mm`，`0` 跨 `L3` 分割槽，满足 ESP32-S3 USB 2.0 Full-Speed 12 Mbps）；`v14.1` 将 `R5/R11/RSENSE/FB1/C_REG/U3/R7` 位号丝印全部归位至器件本体旁，所有 `1x4P` 与 `1x6P` 排针 `Value` 统一合并为单行 BOM |

## 3. 核心 BOM 摘要（64 器件 / 30 唯一 MPN / 30 行 BOM）

| 位号 | 数量 | 制造商料号 / LCSC | 角色 |
|---|---|---|---|
| `U2` | 1 | `MAX17260SETD+` / `C350946` | 高边库伦计（7 位 I²C `0x36`，TDFN-14 0.4 mm，EP 56.1% 2×2 钢网） |
| `U3` | 1 | `S-8261ABRMD-G3RT2U` / `C7355386` | 1S 锂电保护 IC（`Rev 5.5_00`, `Vcu=4.275 V, Vdl=2.500 V, Vhd=0.40 V`） |
| `U4` | 1 | `FS8205A` / `C2830320` | 低边双 N-MOS 保护开关（TECH PUBLIC，Pin 3 配 3 颗紧邻 GND 过孔） |
| `U5` | 1 | `TMP102AIDRLR` / `C99269` | I²C 板载温度传感器（`V+=ADD0=XIAO_3V3`，**7 位 `0x49`**，TI `DRL0006A` 焊盘） |
| `U6` | 1 | `SGM62112-3.3YTD10G/TR` / `C5152032` | 1.8–5.5 V → 3.30 V 同步降升压（`Rev A.2`，Auto PFM/PWM `I_Q=35 µA`，升压区 `≤800 mA` / `VIN>3.8V` `≤1.2 A`） |
| `Q1, Q2` | 2 | `CSD25402Q3A` / `C111356` | TI 20 V P-MOS：防反接（`Q1`）+ 双源切换（`Q2`）（`7.7/8.9 mΩ@-4.5V`, `13.3/15.9 mΩ@-2.5V`, `74/300 mΩ@-1.8V`） |
| `Q3` | 1 | `AO3400A` / `C20917` | 双向防反接辅助 N-MOS（AOS `Rev 3.1`，SOT-23-3） |
| `D1` | 1 | `ESD4V5D3BA` / `C20600734` | 4.5 V 双向 TVS（Yangjie `S-S2790 Rev.1.2`，`V_CL=5.0–5.5 V typ / 7.0–7.5 V max`） |
| `D2` | 1 | `SS34` / `C8678` | 5 V 防倒灌肖特基二极管（MDD `Rev:2024A5`，SMA） |
| `D3` | 1 | `TPD2E2U06QDBZRQ1` / `C488151` | 无电源轨 3 脚 USB ESD（TI `SLLSEJ9E`，`0.65 pF typ`，防护 `J_DEBUG_B` `USB_DP/DN`） |
| `F1` | 1 | `SMD1206P200TF` / `C20988` | 2.0 A / 6 VDC 自恢复 PTC（RUILON `SP-PTC-006 Rev A6`，1206） |
| `L1` | 1 | `MWSA0402S-2R2MT` / `C408335` | 2.2 µH 屏蔽功率电感（Sunlord，Isat 5 A typ / 4 A max） |
| `RSENSE` | 1 | `MS061WF100MT5E` / `C270826` | 10 mΩ ±1% 1 W 电流采样电阻（1206，本体下方 0 走线） |
| `FB1` | 1 | `BLM18PG600SN1D` / `C85834` | 60 Ω@100 MHz 磁珠（Murata，0603） |
| `NTC1` | 1 | `NTCG163JF103FT1S` / `C406719` | 10 kΩ ±1% `B25/85=3435 K ±1%` 高精度板温 NTC（TDK，0603） |
| `C1,C3,C5,C6,C11–C13` | 7 | `CL05B104KO5NNNC` / `C1525` | 100 nF 16 V X7R 0402 去耦电容 |
| `C2,C4,C7,C8` | 4 | `GRM21BR61H106KE43L` / `C440198` | 10 µF 50 V X5R 0805 储能/旁路电容（板温 `≤85 °C`） |
| `C9,C10` | 2 | `CL21A226MAQNNNE` / `C45783` | 22 µF 25 V X5R 0805 输出电容（板温 `≤85 °C`） |
| `C_REG` | 1 | `GRM188R71C474KA88D` / `C86019` | 470 nF 16 V X7R 0603（U2 `MAX_REG`） |
| `R1,R2,R9` | 3 | `0402WGF2201TCE` / `C25879` | 2.2 kΩ 0402（I²C 上拉至 `XIAO_3V3` + `5V/Q2.G` 防高温反漏下拉） |
| `R3` | 1 | `0402WGF4700TCE` / `C25117` | 470 Ω 0402（U3 VDD 限流） |
| `R4` | 1 | `0603WAF2001T5E` / `C22975` | 2.0 kΩ 0603（U3 VM 检测） |
| `R5,R7` | 2 | `0402WGF1003TCE` / `C25741` | 100 kΩ 0402（Q1 栅源电阻 / U6 EN 下拉） |
| `R6,R8,R11` | 3 | `0402WGF1002TCE` / `C25744` | 10 kΩ 0402（U6 EN 使能 / U6 MODE 下拉至 GND / Q1 软启限流） |
| `R10` | 1 | `0402WGF1004TCE` / `C26083` | 1 MΩ 0402（Q3 栅极低静态电流下拉） |
| `J_XIAO_L/R` | 2 | `PM2.54-1x7PZZ-H5.7` / `C55218877` | 1×7P H5.7 矮排母（耐温 `200 °C`，**严禁回流焊，须后焊**） |
| `TP_*` | 10 | `YZ160415119P-01` / `C22368211` | 10.0 mm 通孔弹簧顶针（Ø0.90 mm 通孔，0 锡膏，后焊） |
| `J_BAT` | 1 | `PH-2P卧贴编带` / `C968533` | JST PH2.0 2P 卧贴电池座（插电前必核红黑线极性与 `1+ 2-` 丝印） |
| `J_I2C1–4,J_POWER,J_UART` | 6 | `PZ254V-11-04P` / `C2691448` | 1×4P 2.54 mm 排针（`Value` 统一为 `PZ254V-11-04P`，后焊） |
| `J_ANALOG,J_SPI,J_DEBUG_A/B` | 4 | `PZ254V-11-06P` / `C492405` | 1×6P 2.54 mm 排针（`Value` 统一为 `PZ254V-11-06P`，后焊） |

## 4. 下单、装配与首板实测清单

1. **嘉立创打样与 SMT 下单规范**：选择 **`JLC04161H-7628` 标准 1.6 mm 四层板** + **绿色阻焊油墨（Green Solder Mask，保证 `0.100 mm` 阻焊桥不掉桥）**；SMT 贴片上传 **`manufacturing/XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.xlsx`**（42 颗贴片件），22 颗插件（`J_XIAO_L/R`、`10× TP_*`、`10× J_*` 排针）在单面回流焊后手工/治具后焊。
2. **线序与机械核对**：用卡尺实测拟配 XIAO ESP32-S3 公排针落座高度（`8.2–9.3 mm`）；**插接第三方 PH2.0 锂电前必须用万用表核对插头红黑极性与板面 `J_BAT`（`1=+ / 2=-`）一致**；`J_I2C1–4` 为 `GND/3V3/SDA/SCL`，严禁未经跳线直插 Grove 反序线。
3. **首板限流上电**：先不插 XIAO，用限流电源（`≤4.20 V, ≤200 mA`，**严禁超过 `D1` `4.5 V` 阈值**）接 `J_BAT` 验证正接/反接/USB+反接三工况、`Q2` 压降、`85 °C` 下 `D2` 反漏在 `R9` 上的 `5V` 残压、`U6` 轻载 PFM 静态电流及双工况满载温升。
4. **传感、固件与接口实测**：校验 `U2 MAX17260`（`0x36`，`NTC1 B=3435 K`）、`U5 TMP102`（`0x49`，与外接 `0x48` `ADS1115` 零冲突）、`J_DEBUG_A (JTAG/EN)` 及 `J_DEBUG_B` USB Full-Speed 通信。
