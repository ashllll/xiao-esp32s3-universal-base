# XIAO ESP32-S3 通用扩展底座

[![Documentation](https://github.com/ashllll/xiao-esp32s3-universal-base/actions/workflows/docs.yml/badge.svg)](https://github.com/ashllll/xiao-esp32s3-universal-base/actions/workflows/docs.yml)
[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

面向 **Seeed XIAO ESP32-S3** 的 2.54 mm 排母通用扩展底座硬件仓库：保存嘉立创 EDA 专业版工程（`.eprj3` / `.epro2`）、对称四层 PCB 制造文件（含纯贴片 `CPL_SMT_ONLY`）、24 份本地 `%PDF-` 原厂数据手册、设计输入契约与零信任验证证据。旧版实验固件已清理移出本仓库。

> [!WARNING]
> **仅适配 Seeed XIAO ESP32-S3**：板载 10 颗底部通孔弹簧顶针按 XIAO ESP32-S3 官方底面测试焊盘精确排布（实测偏差 `≤0.001 mm`），**不兼容 XIAO ESP32-C3 / C6**。

## 视觉总览（成品渲染 · 3D 模型 · 四层 PCB · 双页原理图）

### 1. 成品外观与 3D 装配模型展示（STEP 64/64 全模型）

| 3D 顶层等轴测成品渲染（排母 + 10× 弹簧顶针 + PH2.0） | 2D 顶层成品预览（阻焊 / 沉金焊盘 / 归位丝印） |
| :---: | :---: |
| ![3D Top Isometric](docs/assets/hardware/pcb-3d-top-iso.png) | ![2D Top Finished](docs/assets/hardware/pcb-2d-finished-top.png) |
| **3D 顶层正视装配图（26.84 mm USB-C 插拔净空走廊）** | **3D 底层等轴测成品图（单面零贴片 + 正向引脚丝印）** |
| ![3D Top Orthographic](docs/assets/hardware/pcb-3d-top-ortho.png) | ![3D Bottom Isometric](docs/assets/hardware/pcb-3d-bottom-iso.png) |

### 2. 对称四层 PCB 版图与 Gerber 叠层设计（58.0 × 47.5 mm · `JLC04161H-7628`）

![PCB All Layers CAD Layout](docs/assets/hardware/pcb-layout-all-layers.png)

| EDA 顶层布线与器件布局（`L1 Top`） | EDA 底层正交布线与丝印（`L4 Bottom`） |
| :---: | :---: |
| ![PCB Top Layout](docs/assets/hardware/pcb-layout-top.png) | ![PCB Bottom Layout](docs/assets/hardware/pcb-layout-bottom.png) |

| `L1 Top (.GTL)` — 功率热回路 / 开尔文采样 / GND 铺铜 | `L2 Inner1 (.G1)` — `2435.1 mm²` 完整连续参考地平面 |
| :---: | :---: |
| ![Gerber L1 Top](docs/assets/hardware/gerber-L1-top.png) | ![Gerber L2 GND](docs/assets/hardware/gerber-L2-gnd.png) |
| **`L3 Inner2 (.G2)` — `EXT_3V3` 电源平面 + `5V / VBAT_FUSED` 主干** | **`L4 Bottom (.GBL)` — 底层信号走线与 GND 铺铜（天线区 4 层全挖空）** |
| ![Gerber L3 PWR](docs/assets/hardware/gerber-L3-pwr.png) | ![Gerber L4 Bottom](docs/assets/hardware/gerber-L4-bottom.png) |

### 3. 双页 A4 模块化原理图设计（64 器件 / 42 命名网络 / 208 引脚）

#### Sheet 1/2：`1_PWR` — 电池双向防反接、锂电保护、双源理想路径与 3.3 V 同步升降压
![Schematic Sheet 1_PWR](docs/assets/hardware/sch-1-pwr.png)

#### Sheet 2/2：`2_MCU` — XIAO-S3 承接与顶针、MAX17260 库伦计、TMP102 (`0x49`)、USB ESD 与扩展总线
![Schematic Sheet 2_MCU](docs/assets/hardware/sch-2-mcu.png)

---

## 当前版本：v14.1（64 器件双页 A4 原理图 · 58.0 × 47.5 mm 对称四层 PCB）

- **原理图（双页 A4：`1_PWR` + `2_MCU`）**：**64 器件 / 30 唯一 MPN / 42 条显式命名网络（0 条 `$2N*` 自动网名） / 208 引脚（202 连接 + 6 显式 NC）**；无头冷重开原生 ERC=`[]`、`check_sch_rules.py` **0 ERROR / 0 WARN**、全图元 **7 类几何重叠全 0**。
- **对称四层 PCB（58.0 × 47.5 mm，R2.54 圆角，`JLC04161H-7628` 标准 1.6 mm 叠层）**：`Top (L1) / GND_L2 (2435.1 mm² 完整地平面) / PWR_L3 (2353.3 mm² EXT_3V3 + 5V/VBAT_FUSED 主干) / Bottom (L4 单面零贴片)`；顶部中央留出 **26.84 mm 无遮挡 USB-C 插拔净空走廊**；XIAO 陶瓷天线正下方 `[25.0..32.8, 13.5..19.2] mm` 四层全挖空（`0.000000 mm²`）。
- **冷重开与零信任 Gerber CAM 实测**：`cli_bridge.py --drc` `passed: true`（`repourOk: 6, ratlineTotal: 0, detailCount: 0`）；`gerber_gate.py --strict-dfm` `passed: true`（`177/177` 颗 `Ø0.30/0.60 mm` 过孔、`72/72` 通孔与顶针 0 锡膏、4 颗大散热焊盘 `2×2` 田字钢网开窗 `50.2%–56.1%`、`text_on_solder_mask = 0`、64/64 器件 3D STEP 齐全）；四层最小铜距 `0.1302–0.1500 mm`，细间距最小阻焊桥 `0.1000 mm`（**打样必选绿色阻焊 Green Solder Mask**）。
- **原厂手册与 PCBA 防呆**：24 份 `%PDF-` + SHA-256 校验原厂手册 **100% 覆盖 30/30 唯一 BOM 料号（64/64 器件）**；配套导出 **`XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.{xlsx,csv}`（42 行纯贴片清单）**，预剔除耐温仅 `200 °C` 的 `J_XIAO_L/R`（`PM2.54-1x7PZZ-H5.7`）与 10 颗 `TP_*` 后焊顶针。

## 板卡核心特性

- **主控承接与后焊工艺**：2×1×7P `H5.7` 矮排母（`PM2.54-1x7PZZ-H5.7`）+ 10 颗 `Ø0.90 mm` 通孔弹簧顶针（`YZ160415119P-01`，自由高 10.0 mm / 推荐工作高 8.5 mm / 最小 7.6 mm），须在单面 SMT 回流焊后后焊装配，并配合塑胶座在 XIAO PCB 下方（2.5 mm）的标配公排针（落座 8.2–9.3 mm）。
- **扩展与调试接口**：
  - 4 路并联 I²C（`J_I2C1–J_I2C4`，引脚顺序 **`GND / 3V3 / SDA / SCL`**，兼容 Qwiic/STEMMA 顺序，**严禁直插反序 Grove 线缆**）；
  - 1 路 SPI（`J_SPI`）、1 路 UART（`J_UART`）、6P 模拟/GPIO（`J_ANALOG`，`FB1 BLM18PG600SN1D + C13` 滤波 `ANA_3V3`；`GPIO4/D3` 与 `J_SPI.6` 共用）；
  - 4P 电源排针（`J_POWER`，**`Pin 1 (5V)` 仅输出、严禁外部反灌**）；
  - 2×6P 调试排针（`J_DEBUG_A` JTAG/EN、`J_DEBUG_B` USB Full-Speed D+/D− 配独立无电源轨 ESD `D3 TPD2E2U06QDBZRQ1`）。
- **电池保护、双源切换与传感**：
  - **双向防反接**：`J_BAT`（PH2.0 2P，插电前必核红黑极性与 `1+ 2-` 丝印）→ `Q1 (TI CSD25402Q3A)` + `Q3 (AO3400A)` + `R5 (100 kΩ) / R10 (1 MΩ) / R11 (10 kΩ)`；过放锁定时静态耗电 `~25.2 µA`（1 个月内补电，勿长期带空电芯存放）。
  - **锂电保护与限流**：`U3 (S-8261ABRMD-G3RT2U: Vcu=4.275 V, Vdl=2.500 V, Viov1=0.150 V)` + `U4 (FS8205A)` + `D1 (ESD4V5D3BA, ±4.5 V TVS，仅限 1S ≤4.35 V 电芯)` + `F1 (SMD1206P200TF 2.0 A / 6 VDC PTC)`。
  - **双源理想路径与独立 `EXT_3V3`**：`D2 (SS34)` + **`Q2 (TI CSD25402Q3A)`** + `R9 (2.2 kΩ)` 合成 `VSYS`（满载电池工作区间 `VBAT ≥ 3.0 V`）→ **`U6 (SGM62112-3.3, R8→GND Auto PFM/PWM, 待机 I_Q=35 µA typ)`** 输出独立 `EXT_3V3`（电池模式连续输出 `≤0.80 A`，高温按 `F1` 降额至 `0.70/0.60/0.40 A @60/70/85 °C`；USB 5 V 模式最高 `1.20 A`）。
  - **高边库伦计与双温感**：`U2 (MAX17260SETD+, 0x36)` + `RSENSE (10 mΩ 1% 1 W)` + **`NTC1 (TDK NTCG163JF103FT1S, 10 kΩ ±1% B25/85=3435 K)`**（显式网络 `MAX_TH / MAX_REG`）；**`U5 (TMP102AIDRLR)` 供电与 `ADD0` 统一接 `XIAO_3V3`，7 位地址 `0x49`**（释放 `0x48` 供外接 `ADS1115`）。

## 目录导航

| 路径 | 内容 |
|---|---|
| [hardware/XIAO-UNIVERSAL-BASE/README.md](hardware/XIAO-UNIVERSAL-BASE/README.md) | v14.1 硬件总览、BOM 摘要与首板下单/测试清单 |
| [hardware/XIAO-UNIVERSAL-BASE/project/](hardware/XIAO-UNIVERSAL-BASE/project/) | v14.1 可编辑 `.eprj3` 工程、`XIAO_UNIVERSAL_BASE_V14_1.epro2` 与 `sha256.txt` |
| [hardware/XIAO-UNIVERSAL-BASE/manufacturing/](hardware/XIAO-UNIVERSAL-BASE/manufacturing/) | Gerber、BOM、全量 CPL、**纯贴片 `CPL_SMT_ONLY`**、Netlist、PCB PDF、3D STEP 与 `sha256.txt` |
| [hardware/XIAO-UNIVERSAL-BASE/docs/](hardware/XIAO-UNIVERSAL-BASE/docs/) | 设计规范（`design-specification.md`）、原理图约束与验证证据（`verification.md`） |
| [hardware/XIAO-UNIVERSAL-BASE/design/](hardware/XIAO-UNIVERSAL-BASE/design/) | `v14.1-pin-net-contract.json` 与 `design-inputs-v14.1-20261227.json` |
| [hardware/XIAO-UNIVERSAL-BASE/sources/](hardware/XIAO-UNIVERSAL-BASE/sources/) | 24 份原厂 PDF 数据手册与 `datasheets-manifest.json` |
| `hardware/XIAO_UNIVERSAL_BASE_V14_1.zip` | v14.1 完整发布归档包 |
| [CHANGELOG.md](CHANGELOG.md) | 完整版本迭代与变更记录 |

## 验证边界

> [!IMPORTANT]
> 当前“通过”指双页原理图 ERC/画图规范/7 类零重叠、四层 PCB 冷重开严格 DRC、零信任 Gerber CAM 几何量测、3D STEP 与 100% 原厂手册核验全部通过；**尚未打样或进行实板通电、高温反漏、温升与机械落座实测**。首次上电请使用 `≤4.20 V` 限流电源并核对电池极性。
