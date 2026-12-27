# XIAO 通用扩展底板 v11 变更总归档（2026-12-22 晚 · 双 skill 收口同步版）

> **最终定版状态**：v11 原理图（61 器件 / 41 网）与四层 PCB（Top / GND_L2 / PWR_L3 / Bottom，677 线段 / 171 过孔 / 6 铺铜）均已通过 `easyeda-pro-design` 与 `lceda-layout-skill` 双 skill 验收，**主目录 `hardware/XIAO-UNIVERSAL-BASE/project/` 与 `manufacturing/` 已完成同步（逐字节 SHA256 一致）**，正式 EDA 归档包已落盘至 **`hardware/XIAO_UNIVERSAL_BASE_V11.epro2`** 与 **`hardware/XIAO_UNIVERSAL_BASE_V11.zip`**。未打样、未实板验证；固件 MAX17260/0x6C 与设计输入 5 项物理 blocker 待实板关闭。

## 1. 版本定位与架构变化（相对 v10）

- **保护与采样**：`U4` 由 `AO8810` 调整为 `FS8205A`（C2830320，SOT-23-6）；新增高边采样电阻 `RSENSE`（MS061WF100MT5E，10 mΩ ±1% 1 W 1206）串于 `VBAT_CELL` 与 `VBAT_RAW` 之间。
- **电量计升级**：`U2` 由 `MAX17048` 升级为 `MAX17260SETD+`（C350946，TDFN-14，I²C `0x6C`）高边库伦计，配套 `C_REG`（470 nF）与 `NTC1`（10 kΩ B3950），`C1` 改为 `VBAT_CELL–GND` 旁路。
- **PCB 升级为四层板**：58.0 × 42.5 mm、R2.54 圆角（无 M3 安装孔），`Top / GND_L2 / PWR_L3 / Bottom` 叠层总厚 66.680465 mil，6 处铺铜（含 `L1_BB_SW1_POUR` 5.79 mm² / `L1_BB_SW2_POUR` 5.79 mm²），L2 完整参考地 0 走线，保留 23 个锁定器件与 `RF_ANT_KEEPOUT`。

## 2. 权威验收总表（2026-12-22 晚终态）

| 维度 | 结果 | 权威证据 |
|---|---|---|
| 原理图原生 ERC/DRC | `[]`（0 错 0 告警；注：引脚冲突矩阵 `enforce=false` 为既有覆盖缺口） | `evidence/u4-gauge-v11-20261222/`、`skill-polish-reopen-verify.json` |
| 原理图独立网表核对 | 40/40 PASS（61 器件 / 41 网 / 192 连接 / 6 显式 NC） | `evidence/u4-gauge-v11-20261222/verify-v11.out` |
| SCH↔PCB 逐脚比对 | 61/61 器件、198 引脚（6 NC）、**0 错网** | `evidence/v11-pcb-20261222/skill-polish-dual-skill-audit.json` |
| 独立冷重开 PCB DRC | `pcbDrcTotal=0`；61 器件 / 23 锁定 / 677 线 / 171 孔 / 6 铺铜；规则 `自定义配置2` | `evidence/v11-pcb-20261222/skill-polish-reopen-verify.json` |
| 官方无头 DRC 桥 | `ok=true, verified=true, passed=true, repourOk=6, repourErr=null` | `evidence/v11-pcb-20261222/skill-polish-cli-bridge-drc.json` |
| 保存 `.epro2` 解析 | 61 器件 / 208 焊盘 / 677 线 / 171 孔 / 6 铺铜、`errors=0`（与冷重开 0 差异） | `evidence/v11-pcb-20261222/skill-polish-epru-board.json` |
| `lceda-layout-skill` 全套复核 | `bends90=0, foldbacks=0, non45=0, longDiag=0, passThrough=0, via_in_pad=0, dangling_stub=0`；`BB_SW1/SW2` 铺铜各 **5.79 mm²**（≪100 mm²）；碎段 `58→16`（2.36%）；回流地孔 `60/64`（93.75%）；`t_junc=3`（0 自由 T）；`cost=167,623.89` | `evidence/v11-pcb-20261222/skill-polish-route-score.json` |
| `auto_cleaner.py` 只读 | `stubs_removed=0, collinear_merged=0, parallel_removed=2`（确认非冗余） | `evidence/v11-pcb-20261222/skill-polish-auto-cleaner.json` |
| Gerber 一致性门禁 | `passed=true`：58.0×42.5 mm 板框、171/171 钻孔、61/61 器件、4 铜层 `GTL/G1/G2/GBL` | `evidence/v11-pcb-20261222/skill-polish-gerber-gate.json` |
| `cam_mask_check` 阻焊桥量测 | 底面最小 **0.7384 mm**；顶面异网最小 `U2` 0.4 mm QFN **0.0742 mm**（`<0.10 mm`）、`U5` **0.0999 mm** | `evidence/v11-pcb-20261222/skill-polish-cam-mask-check.json` |
| 设计输入门禁 | `contract_valid=true, errors=0, components=61, parameters=26, blockers=5, ready_for_freeze=false` | `design/design-inputs-v11-max17260-20261222.json` |

## 3. 已同步产物与 EDA 工程存档清单

- **主目录可编辑工程（已同步）**：`hardware/XIAO-UNIVERSAL-BASE/project/`（`XIAO 通用扩展底板 v11.eprj3`、`sch/`、`pcb/`、`panel/`、`sha256.txt`）
- **主目录制造包（已同步，7 项逐字节 SHA256 一致）**：`hardware/XIAO-UNIVERSAL-BASE/manufacturing/`（`gerber.zip`、`BOM.{csv,xlsx}`、`CPL.{csv,xlsx}`、`PCB.net`、`NETLIST.enet` 193,851 B）
- **EDA 单文件便携存档**：`hardware/XIAO_UNIVERSAL_BASE_V11.epro2`（720,792 B，可直接一键导入嘉立创 EDA 专业版）
- **版本总归档压缩包**：`hardware/XIAO_UNIVERSAL_BASE_V11.zip`（含 `.epro2` + `.eprj3` 项目目录 + 全套制造包 + 核心文档 + 双 skill 验证证据与四层高清图 + `SHA256SUMS.txt`）
- **四层高清图**：`hardware/XIAO-UNIVERSAL-BASE/evidence/v11-pcb-20261222/after-skill-polish/shots/{top-l1,l2-gnd,l3-pwr,bottom-l4}.png`

## 4. 投板冻结决策与 EP 散热 / 盘中孔热评估结论（2026-12-22 补充定论）

- **最终投板决策**：**维持 v11 当前终版不动，直接按现归档投板打首板**。双 skill 全套硬检已清零（ERC=0、PCB DRC=0、`cli_bridge --drc` PASS、Gerber 门禁 PASS、SCH↔PCB 0 错网、`dangling_stub=0`），当前返工收益极低；剩余边界均属板厂工艺确认或首板实测闭环项。
- **全板 `via_in_pad=0` 与 EP 散热核对**（数据来源：`skill-polish-epru-board.json` + v11 功耗约束）：
  | 器件 | 封装 / EP 焊盘 | 现存散热通道（实测解析） | 实际功耗估算 | 结论 |
  |---|---|---|---|---|
  | **`U6`** (`SGM62112-3.3`) | TDFN-3×3-10L；EP `2.3×1.5 mm` (`GND`, `(14.3,16.6)`) | 左右敞开侧紧贴 EP 边缘 **0.30–0.35 mm** 处已有 **4 颗** Ø0.3/0.6 mm GND 孔（`(16.05,16.15)/(16.05,17.05)/(12.50,16.15)/(12.50,17.05)`，2.5 mm 内共 7 颗），连通 L1/L2/L4 三层整板地铜（各 `2383 mm²`） | 电池 ≤0.8 A：自耗 **~0.22–0.30 W**；USB 1.2 A：自耗 **~0.35–0.50 W** | 全板唯一明显发热 EP 器件；按全局 `0.254 mm` 十字花连接估算 $\theta_{JA}\approx 55\text{–}75\text{ °C/W}$，电池满载温升 **~18–21 °C**、USB 1.2 A **~25–34 °C**（常温结温 ~45–60 °C），距 125 °C 上限余量充足 |
  | **`U2`** (`MAX17260SETD+`) | TDFN-14 3×3；EP `2.3×1.7 mm` (`GND`, `(43.5,14.2)`) | 上下紧贴已有 **4 颗** Ø0.3/0.6 mm GND 孔（`(43.05,16.00)/(43.95,16.00)/(43.05,12.40)/(43.95,12.40)`） | 9–23 µA → **< 0.1 mW** | 无发热压力，无需盘中孔 |
  | **`Q1`** (防反接 P-MOS) | 大焊盘 Pad 9 `2.65×2.0 mm` (`VBAT_IN`, `(34.99,8.81)`) | 顶层电源铜皮直接导热 | $R_{DS(on)}\approx 14\text{ m}\Omega$，1.2 A 下 **~0.02 W** | 几乎零温升，无需盘中孔 |
  | `U4`/`Q2`/`RSENSE` | SOT-23-6 / SOT-23 / 1206（无 EP） | 常规焊盘与电源/地铜皮 | 10–25 mW 量级 | 不涉及盘中孔 |
- **盘中孔工艺取舍与 v12 预留**：
  1. 在 `U6` EP 内增打 2×2 盘中孔预计仅使结温再降 **~6–10 °C**（$\theta_{JA}$ 由 ~55–75 降至 ~40–50 °C/W），v11 **不专门为此返工重铺/重归档**。
  2. 上述温升为理论估算，仍须在首板实测 `P-v10-ripple-thermal`（0.8 A / 1.2 A 表面温升与 20 MHz 纹波）中闭环；投板前优先级高于散热的是向板厂确认 `U2` 顶面 **`0.0742 mm`** 异网阻焊桥/LDI 工艺。
  3. 若首板验证后迭代 v12，可顺手将 `U6` EP 局部由十字花改为铜皮全连接，并利用嘉立创四层板免费树脂塞孔+电镀盖帽工艺在 EP 内补 2×2 盘中孔。

## 5. 现存未闭环项与风险边界（如实披露）

1. **未打样、未实板验证**：全部软件检查与导出一致性不等于板厂 DFM 签核或实板电/热/机验证。
2. **顶面 `U2` 细间距阻焊桥 `<0.10 mm`**：`cam_mask_check` 实测 `U2`（0.4 mm QFN）异网引脚阻焊桥 `0.0742 mm`，`U5` `0.0999 mm`；投板前需确认板厂绿油桥/LDI 能力或接受 `U2` 脚间合并开窗。
3. **设计输入门禁 5 项 blocker（`ready_for_freeze=false`）**：`P-pogo`（顶针压合高度与接触力）、`P-protection-board`（S-8261/FS8205A/PTC 阈值与温升）、`P-U5-fp`（TMP102 焊盘实焊）、`P-sch-pcb-drift`（待按终版实板/设计输入复审关闭）、`P-v10-ripple-thermal`（SGM62112 纹波/热/双源热插拔实测）。
4. **4 处物理受阻 L-18 过孔与 16 段不可消除碎段**：详见 [20261222-v11-pcb-implementation.md](20261222-v11-pcb-implementation.md) §3（全部附精确坐标与实测阻断间隙）。
5. **工程元数据与旧脚本**：`.epro2` 的 `project_meta.description` 仍保留历史电池链文案；根目录 `scripts/verify_hardware.py` 为旧固件测试残留脚本（依赖已移出的 `firmware_tools`）；固件 MAX17260（`0x6C` + NTC `R100=0/TSEL=1`）需在独立固件仓完成适配。
6. **机械前提**：板框无 M3 安装孔；pogo 仅按 XIAO S3 官方封装定位，C3/C6 不宣称兼容。

## 6. 回滚点与经验沉淀

- 原理图备份：`hardware/XIAO-UNIVERSAL-BASE/evidence/u4-gauge-v11-20261222/backup-before/`（及 `titleblock-notes-fix-20261222/`）。
- PCB 备份：`hardware/XIAO-UNIVERSAL-BASE/evidence/v11-pcb-20261222/backup-before-skill-polish/`（最新收口前）及历史各阶段 `backup-before-*`。
- 经验与规则：[012-原生PCB批量改板的旧铜清理与回读闭环.md](../practices/012-原生PCB批量改板的旧铜清理与回读闭环.md)、[011-原理图全页截图与标题栏属性可见性检查.md](../practices/011-原理图全页截图与标题栏属性可见性检查.md)、`docs/workflow/feedback/2026-12-22.md`。
