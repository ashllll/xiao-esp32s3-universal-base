# XIAO ESP32-S3 通用 2.54 mm 排母扩展底座

本仓库保存面向 **Seeed XIAO ESP32-S3** 的 2.54 mm 排母通用扩展底座设计工程、制造归档、原厂数据手册与零信任验证证据（旧版实验固件已移出本仓库）。

> **兼容性硬约束**：板载 10 颗底部弹簧顶针仅匹配 **Seeed XIAO ESP32-S3** 官方底面测试焊盘（实测坐标偏差 `≤0.001 mm`），**不兼容 XIAO ESP32-C3 / C6**。

## 成品外观、3D 模型、四层 PCB 与双页原理图展示

### 1. 成品与 3D 装配模型

| 3D 顶层等轴测成品渲染 | 2D 顶层成品预览 |
| :---: | :---: |
| ![3D Top Isometric](assets/hardware/pcb-3d-top-iso.png) | ![2D Top Finished](assets/hardware/pcb-2d-finished-top.png) |
| **3D 顶层正视装配图** | **3D 底层等轴测成品图** |
| ![3D Top Orthographic](assets/hardware/pcb-3d-top-ortho.png) | ![3D Bottom Isometric](assets/hardware/pcb-3d-bottom-iso.png) |

### 2. 对称四层 PCB 版图与 Gerber 叠层

![PCB All Layers CAD Layout](assets/hardware/pcb-layout-all-layers.png)

| EDA 顶层设计（`L1 Top`） | EDA 底层设计（`L4 Bottom`） |
| :---: | :---: |
| ![PCB Top Layout](assets/hardware/pcb-layout-top.png) | ![PCB Bottom Layout](assets/hardware/pcb-layout-bottom.png) |
| **`L1 Top (.GTL)`** | **`L2 GND (.G1)`** |
| ![Gerber L1 Top](assets/hardware/gerber-L1-top.png) | ![Gerber L2 GND](assets/hardware/gerber-L2-gnd.png) |
| **`L3 PWR (.G2)`** | **`L4 Bottom (.GBL)`** |
| ![Gerber L3 PWR](assets/hardware/gerber-L3-pwr.png) | ![Gerber L4 Bottom](assets/hardware/gerber-L4-bottom.png) |

### 3. 双页 A4 原理图设计

#### Sheet 1/2：`1_PWR` — 电池防反接、锂电保护、双源切换与同步升降压
![Schematic Sheet 1_PWR](assets/hardware/sch-1-pwr.png)

#### Sheet 2/2：`2_MCU` — XIAO-S3 排母+顶针、MAX17260、TMP102 (`0x49`) 与扩展接口
![Schematic Sheet 2_MCU](assets/hardware/sch-2-mcu.png)

## 当前版本：v14.1（64 器件双页 A4 原理图 · 58.0 × 47.5 mm 对称四层 PCB）

- **原理图**：双页 A4（`1_PWR` 电源与保护 + `2_MCU` 主控与接口），**64 器件 / 42 条显式命名网络（0 条 `$2N*` 自动网名） / 208 引脚（202 连接 + 6 显式 NC）**；冷重开原生 ERC=`[]`、`check_sch_rules.py` `0 ERROR / 0 WARN`、全图元 **7 类几何重叠全 0**。
- **对称四层 PCB**：**58.0 × 47.5 mm**、R2.54 圆角、顶部中央 **26.84 mm** USB-C 插拔净空走廊；嘉立创 **`JLC04161H-7628`** 标准 1.6 mm 对称四层叠层（`Top / GND_L2 / PWR_L3 / Bottom`），天线区四层铜面积 `0.000000 mm²`。
- **零信任冷重开与 Gerber CAM 实测**：
  - `cli_bridge.py --drc` `passed: true`（`repourOk: 6, ratlineTotal: 0, detailCount: 0`）；
  - `gerber_gate.py --strict-dfm` `passed: true`：`177/177` 单刀 `0.30/0.60 mm` 全盖油过孔、`72/72` 通孔与顶针 `0` 锡膏、4 颗大散热焊盘 `2×2` 钢网开窗（`50.2%–56.1%`）、`text_on_solder_mask = 0`、64/64 器件 3D STEP 完整；
  - 四层实际铜间距 `0.1302–0.1500 mm`；细间距最小阻焊桥 `0.1000 mm`（**打样必选绿色阻焊 Green Solder Mask**）。
- **PCBA 防呆与手册闭环**：`24` 份本地 `%PDF-` 原厂手册 **100% 覆盖 30/30 唯一 BOM 料号（64/64 器件）**；配套导出 **`XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.{xlsx,csv}`（42 行纯贴片清单）**，预剔除耐温 `200 °C` 的 `J_XIAO_L/R`（`H5.7`）与 `10× TP_*` 后焊顶针；**尚未打样与实板通电验证**。

## 关键电气与装配要点

- **机械落座与后焊**：2×1×7P `H5.7` 矮排母（`PM2.54-1x7PZZ-H5.7`，塑体最高耐温 `200 °C`，严禁回流焊）+ 10 颗 `YZ160415119P-01` 弹簧顶针须在单面 SMT 回流焊后后焊装配，配合塑胶座在 XIAO PCB 下方（2.5 mm）的标配公排针（落座 8.2–9.3 mm）。
- **电池保护链**：`Q1 (TI CSD25402Q3A)` + `Q3 (AO3400A)` + `R5 (100 kΩ) / R10 (1 MΩ) / R11 (10 kΩ)` 构成双向零倒灌防反接（过放锁定静态耗电 `~25.2 µA`，1 个月内补电；插电前必核第三方 PH2.0 红黑极性与 `1+ 2-` 丝印）；低边 `U3 (S-8261ABRMD-G3RT2U)` + `U4 (FS8205A)` + `D1 (ESD4V5D3BA 4.5 V TVS，仅限 1S ≤4.35 V 电芯)` + `F1 (SMD1206P200TF 2.0 A / 6 VDC PTC)`。
- **双源切换与传感接口**：`D2 (SS34)` + **`Q2 (TI CSD25402Q3A)`** + `R9 (2.2 kΩ)` → `VSYS`（满载限 `VBAT ≥ 3.0 V`）→ **`U6 (SGM62112-3.3, R8→GND Auto PFM/PWM, 待机 35 µA)`** 输出独立 `EXT_3V3`（电池模式 `≤0.80 A`，高温按 `F1` 降额；USB 模式 `≤1.20 A`）；`U2 (MAX17260SETD+, 0x36)` 配 **`NTC1 (TDK NTCG163JF103FT1S, 10 kΩ ±1% B3435)`**；**`U5 (TMP102AIDRLR)` 接 `XIAO_3V3` 地址 `0x49`**（释放 `0x48` 供外接 `ADS1115`）；`J_I2C1–4` 线序为 `GND/3V3/SDA/SCL`（勿直插反序 Grove 线）；`J_DEBUG_B` USB D+/D− 配 `D3 (TPD2E2U06QDBZRQ1)`。

## 文件入口

| 内容 | 位置 |
|---|---|
| v14.1 完整交付包 | `hardware/XIAO_UNIVERSAL_BASE_V14_1.zip`、`hardware/XIAO_UNIVERSAL_BASE_V14_1.epro2` |
| v14.1 可编辑工程（`.eprj3`） | `hardware/XIAO-UNIVERSAL-BASE/project/` |
| v14.1 制造文件（含 `CPL_SMT_ONLY` 42 行纯贴片表） | `hardware/XIAO-UNIVERSAL-BASE/manufacturing/` |
| v14.1 设计输入与逐脚网表契约 | `hardware/XIAO-UNIVERSAL-BASE/design/` |
| 设计规范、硬约束与验证证据 | `hardware/XIAO-UNIVERSAL-BASE/docs/` |
| 24 份原厂数据手册与 SHA256 清单 | `hardware/XIAO-UNIVERSAL-BASE/sources/` |
| 完整变更日志 | [CHANGELOG.md](https://github.com/ashllll/xiao-esp32s3-universal-base/blob/main/CHANGELOG.md) |
