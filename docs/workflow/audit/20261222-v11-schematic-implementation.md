# v11 原理图实施记录（2026-12-22）

**对象**：EasyEDA Pro 4.1.128 live 工程 `XIAO 通用扩展底板 v11.eprj3`（工程名 `XIAO 通用扩展底板 v11`，原理图 `XIAO-BASE-V11-SCH`，板 `XIAO-BASE-V11-BOARD`，内容版本 `V11`），页面 `P1`（20d6ffaab99fe4d5）与 `P2`（de9c3c9860f8f0c5）。实现依据：[v10 原理图审计](20261222-v10-schematic-audit.md)、[整改建议](20261222-v10-remediation-proposal.md)。仅改原理图；PCB、制造文件和固件未动。

## 1. 已实施变更

- **P1 · U4 回退为 `FS8205A`**（LCSC `C2830320`，TECH PUBLIC，SOT-23-6）：移除 `AO8810`（TSSOP-8，内置 1.8 kΩ 串联栅阻）。新引脚：`1 S1→BAT_NEG`、`2/5 D→PROT_CD`、`3 S2→GND`、`4 G2→DW_OC`、`6 G1→DW_OD`。`U3 S-8261` 的 `DO→U4.G1`、`CO→U4.G2` 改为直接导线；公共漏极 `PROT_CD` 用两个带网络标签的短桩。`R3/R4/C3` 与 `U3.4 DP` 保留。
- **P1 · 新增高边采样电阻 `RSENSE`**：`MS061WF100MT5E`（LCSC `C270826`，10 mΩ ±1%，1 W，±100 ppm/°C，1206），串在 `J_BAT.1`（网 `VBAT_CELL`，电芯侧）与 `D1.1/Q1.1-3`（网 `VBAT_RAW`，系统侧）之间；原 `VBAT_IN` 仅在 `F1` 之后保留。
- **P1 · PTC 路线 A 落地为设计约束**：保留 `F1 SMD1206P150TF/16`，不更换器件；P1 设计说明明确电池模式连续输出 ≤0.8 A（≤70 °C）、≤0.6 A（85 °C），1.2 A 仅在 USB 供电条件承诺；1.5–2.0 A 快保护缺口仍由器件选型/实板验证承担。
- **P2 · U2 电量计升级 `MAX17048G+T10` → `MAX17260SETD+`**（LCSC `C350946`，TDFN-14 3×3 带 EP，I²C 地址 0x6C）：
  - `1 TH` → `NTC1.1`；`2-5 NC` 加显式 No-Connect；`6 BATT`、`7 CSN` → `VBAT_CELL`；`8 GND`、`9 CSPL`、`12 ALRT`、`15 EP` → `GND`；`10 CSPH` → `VBAT_RAW`；`11 REG` → `C_REG.2`；`13 SDA → D4_SDA`、`14 SCL → D5_SCL`。
  - `C1`（100 nF）由 `VBAT_IN–GND` 改为 `VBAT_CELL–GND`（BATT 旁路）。
  - 新增 `C_REG`：`GRM188R71C474KA88D`（LCSC `C86019`，470 nF，16 V，X7R，0603），接 `REG–GND`。
  - 新增 `NTC1`：`KNTC0603/10KJ3950`（LCSC `C20612968`，10 kΩ，B=3950 K，0603），接 `TH–GND`；PCB 布局时须靠近电池（未在原理图表达热耦合）。
  - `R1/R2`（2.2 kΩ）保留为 I²C 上拉至 `EXT_3V3`；`U5 TMP102`（0x48）与 `C6`（100 nF）保留；原 `U5.3 ALERT` 仍为 NC。
- **P2 · `J_POWER.1` 定为 5 V 输出专用**：在 P2 设计说明写明“禁止外部馈入”；本页未增加外部 5 V 输入通路或肖特基。`J_DEBUG_B`、USB_ESD、四路 I²C、模拟滤波与顶针的连接保持 v10。
- **图面同步**：两页标题栏 `Version=V11`、`Part Number=XIAO-BASE-V11`、Name/Description 与左下设计说明更新为当前状态；P1 26 器件 + P2 35 器件 = **61 器件 / 41 网**。
- **工程与标题栏元数据同步**：工程描述文件及文件名更新为 `XIAO 通用扩展底板 v11.eprj3`；原理图名 `XIAO-BASE-V11-SCH`；板名 `XIAO-BASE-V11-BOARD`；重开后两页标题栏回读 `@Project Name=XIAO 通用扩展底板 v11`、`@Schematic Name=XIAO-BASE-V11-SCH`、`@Board Name=XIAO-BASE-V11-BOARD`、`Version=V11`、`Part Number=XIAO-BASE-V11`；Name/Description 为对应 v11 文案，更新日期 2026-12-22，重开后两页创建日期回读均为 2026-12-22。

## 2. 写前备份与恢复

- 写前完整工程目录备份：[backup-before](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/backup-before)（含 `sch/`、`pcb/`、`panel/`、`.eprj3`）；元数据修改前另有 [backup-before-projectname](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/backup-before-projectname) 与 `backup-before-meta-20261222/`。
- 写前 live 网表基线：[golden-v10-netlist.json](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/golden-v10-netlist.json)。
- 保存后副本：[after-v11-saved](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/after-v11-saved)。
- 可重复生成脚本（只应针对 live 会话执行，执行前先做同目录备份）：[build_v11_p1.js](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/build_v11_p1.js)、[build_v11_p2.js](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/build_v11_p2.js)。注意 P2 重建后 U2 的 2–5 NC 属性需重新设置。

## 3. 验收结果

- **原生 DRC/ERC**：`eda.sch_Drc.check(true, false, true)` 返回 `[]`（0 error / 0 warning；最终读回见 [v11-full-dump.json](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/v11-full-dump.json) 的 `drc`）。引脚冲突矩阵仍为既有 `enforce=false` 缺口，不把它当电气功能验证。
- **独立网表核对**：[verify_v11.py](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/verify_v11.py) 40 项全部 PASS（输出 [verify-v11.out](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/verify-v11.out)）。关键结果：
  - `VBAT_CELL = {J_BAT.1, RSENSE.1, C1.1, U2.6, U2.7}`；`VBAT_RAW = {RSENSE.2, U2.10, D1.1, Q1.1, Q1.2, Q1.3}`；
  - `DW_OD = {U3.1, U4.6}`；`DW_OC = {U3.3, U4.4}`；`PROT_CD = {U4.2, U4.5}`；
  - U2 引脚 2–5 无网且显式 NC；`REG` 仅接 `C_REG.2`；`TH` 仅接 `NTC1.1`；`D4_SDA/D5_SCL` 仍各含 8 个节点；
  - 除变更涉及的 `U4/U2/J_BAT/C1/RSENSE/C_REG/NTC1` 外，其余 51 个器件的逐脚网表与 v10 完全一致，其余网络成员不变。
- **几何审计**（[audit_schematic.py](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/schematic-overlap-fix-20261221/audit_schematic.py)）：双页器件/标识重叠、导线穿件、文字压线/互相重叠均为 0；P1 导线交叉 0，P2 保留原有 I²C 总线抽头 3 处交叉；P1 唯一一条“导线进入地标志 bbox”为其自身接地连线（non-own=0）。
- **人工视觉复核**：重新渲染并逐区检查 [v11-p1-clean.png](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/v11-p1-clean.png) 与 [v11-p2-clean.png](../../../hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/v11-p2-clean.png)（2800 px）；P1 无标签压叠，P2 NC 叉、EP 接地回线、C_REG/NTC1 与标签可读。
- **live 回读**：上述网表/DRC/几何与 PNG 来自修改并保存后的官方 `lceda-pro` 会话回读，不是仅对脚本意图的推断。
- **工程名与标题栏复核**：重开 `XIAO 通用扩展底板 v11.eprj3` 后 live `getCurrentProjectInfo()` 返回 `friendlyName=XIAO 通用扩展底板 v11`；P1/P2 的 `titleBlockData` 中 `@Project Name`、`@Schematic Name`、`@Board Name`、`Version`、`Part Number` 均为 v11 对应值（`v11-full-dump.json` 已按重开后的会话重新导出）。

## 4. 后续处理与未闭环

- **PCB 已在 evidence 快照完成四层改版（2026-12-22 补，当前状态）**：v11 四层 PCB 已归档在 `evidence/v11-pcb-20261222/after-final-polish/`，官方 DRC 桥通过、Gerber 门禁通过（61/61 器件、170/170 钻孔）；冷重开回读 712 线段/170 过孔/4 铺铜、保存解析 714 线段/170 过孔（差 2 段未查明，并列保留）。**默认 `project/` 仍是本记录早先的 v11 原理图快照（旧 PCB 结构），默认 `manufacturing/` 仍为 v9 44 器件旧产物，未同步最终 PCB，禁止投板。** 实施、口径差异与未闭环见 [v11 PCB 实施记录](20261222-v11-pcb-implementation.md)；设计输入门禁未按 PCB 完成态重跑，`P-sch-pcb-drift` 等 5 blockers 原样保留。
- **固件未同步**：MAX17060/MAX17260 的驱动、地址（0x36→0x6C）、寄存器读取与温度配置（10 kΩ NTC、R100=0/TSEL=1）均未实现；不改固件电量计不可用。
- **设计输入已升级为 v11（2026-12-22 补）**：新增 `design/design-inputs-v11-max17260-20261222.json`（61 组件 / 26 参数；U2→MAX17260SETD+、U4→FS8205A，新增 RSENSE/C_REG/NTC1 CONFIRMED 条目，更新 C1/J_POWER/F1 notes 与 P-i2c / P-power-chain / P-fuel-gauge / P-temp-sensor / P-netlist-freeze / P-res-values / P-cap-values / P-sch-pcb-drift，并新增 P-rsense / P-output-current / P-jpower-direction）与 `design/v11-pin-net-contract.json`（61 器件 / 41 网 / 192 连接 / 6 显式 NC）。4 份原厂 PDF 归档至 `sources/` 并登记 `datasheets-manifest.json`（共 16 份）：MAX17260SETD+（ADI 19-100249 Rev 2 7/24）、MS061WF100MT5E（UNI-ROYAL MS 系列 JLC-01-016 Ed.1 2017-07-03）、GRM188R71C474KA88D（Murata 目录 C02E 2017-11-27）、KNTC0603/10KJ3950（KUU 2022-11-22）。`design_inputs_check.py` → `contract_valid=true`、`errors=[]`、`counts={parameters:26, components:61}`、blockers=5（P-pogo / P-protection-board / P-U5-fp / P-sch-pcb-drift / P-v10-ripple-thermal 仍 UNRESOLVED）、`ready_for_freeze=false`；独立核对（v11 契约↔live 逐脚、61 位号/MPN 与 live 一致、manifest sha256、所有 datasheet 路径存在）PASS。门禁输出留存 `evidence/u4-gauge-v11-20261222/design-inputs-v11-check.json`。`design-inputs-v10-sgm62112-20261221.json` 与 `v10-pin-net-contract.json` 保留作历史。限制：MAX17260 的设计输入登记不等于固件实现或实板验证；默认 `project/` 与 `manufacturing/` 未同步最终四层 PCB 证据，固件未实现；PCB 证据快照的验收与未闭环见 [v11 PCB 实施记录](20261222-v11-pcb-implementation.md)。
- **既有待验证项**：`P-pogo`、`P-protection-board`、`P-U5-fp`、`P-v10-ripple-thermal`、`P-clamp` 仍按审计报告口径保留；TVS/热插拔、PTC 高温、电量计 SOC 精度、NTC 热耦合和 1.2 A 输出能力均须首板实测。
- **本轮无实板测量**；`verify_v11.py` 仅验证原理图结构/网表契约，不证明实物功能。

## 5. 标题栏与设计说明字号/位置修复（2026-12-22 补）

用户对完整窗口截图框选反馈：标题栏大格内小号 `Name`/`Description` 两行贴着工程名、字号过小；`@Project Name`/`Part Number`/`Version`/`Drawed` 的重复可见属性被渲染到页面外（右侧/页外下方）；左下设计说明 8 号字偏小且离图框过远/排版不整。根因：v10 建图脚本把标题栏字段 `showValue` 设为 `true`，EasyEDA 会把这些字段额外渲染为自由属性图元，且其模板坐标（如 Part Number x=1536、Version y=-13、@Project Name x=1446）在页外；`renderRegion` 导出图不含图框/标题栏，旧几何审计与目视均未覆盖该区域；设计说明未设字号/位置规范。

**修复内容**：
- 两页 `@Project Name` / `Drawed` / `Part Number` / `Version` / `Name` / `Description` 统一 `showValue=false`（标题栏内模板自带的工程名、原理图名、板名、绘制、版本、尺寸、图页、公司仍正常显示）；标题栏数据值保留在 `titleBlockData` 用于回读。
- 两页设计说明统一 `x=42, y=35, fontSize=10`；P2 说明重排为 16 行（原 13 行），使 bbox 右边界 `maxX=381.4`（P1 `425.96`）均小于标题栏左边界 `x=460`，不再与标题栏/图框重叠；两页 bbox 高度 `35..185`（P1）/`35..195`（P2）均在页内且低于虚线功能区底边 `y=220`。
- 同步更新 `build_v11_p1.js` / `build_v11_p2.js` 以保证可重复生成。

**验证与证据**（`evidence/u4-gauge-v11-20261222/titleblock-notes-fix-20261222/`）：
- live 回读与副本 headless 重开回读一致：两页标题栏可见属性仅剩模板 `Reviewed`（空值）；页外可见属性 0；标题栏字段值（工程名/原理图名/板名/版本/料号/Name/Description）不变；`sch_Drc.check(true,false,true)=[]`；网表 61 器件不变；`verified-live.json`、`verified-reopen.json` 的 `ok=true`。
- 写前备份：`evidence/u4-gauge-v11-20261222/backup-before-titlefix-20261222/`（含 sha256；为 08:01 P1 试改后的中间态）；07:50 完整原始基线为 `evidence/u4-gauge-v11-20261222/after-v11-final/`。
- 修复后工程快照：`evidence/u4-gauge-v11-20261222/after-v11-titlefix-20261222/`，并同步到 `hardware/XIAO-UNIVERSAL-BASE/project/`（当前 v11 活工程 `.eprj3` + `sch/pcb/panel` + `sha256.txt`；旧 v9 仓库快照归档 `evidence/old-project-v9-20261220/`）。P1/P2 `P1.esch2` sha256 `b1ae5948…` / P2 `24dec6f3…`。
- 全页截图：`titleblock-notes-fix-20261222/v11-p1-final.png`、`v11-p2-final.png`（含图框标题栏，2061×1453 / 3339×2350），另存 P2 修复前 `v11-p2-before.png` 对照；过程错误、脚本存档与回退说明见同目录 `README.md`，经验固化见 `docs/workflow/practices/011-原理图全页截图与标题栏属性可见性检查.md` 与 `docs/workflow/feedback/2026-12-22.md`。
- 复核缺口修正：后续目视证据必须使用含图框/标题栏的整页窗口截图，不再仅用 `renderRegion` 输出。