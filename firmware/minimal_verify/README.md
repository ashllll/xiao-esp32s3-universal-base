# XIAO ESP32-S3 Universal Baseboard v14.1 — 最小硬件验证固件

面向 **Seeed XIAO ESP32-S3 + 通用扩展底板 v14.1** 的 ESP-IDF（v6.1）最小上电与板级功能验证固件，用于首板回板后的电源域核对、板载传感器闭环验证与外设排针回环测试。

## 1. 硬件契约与验证范围

引脚、地址与电气边界严格对齐 [`v14.1-pin-net-contract.json`](../../hardware/XIAO-UNIVERSAL-BASE/design/v14.1-pin-net-contract.json) 与 [`design-specification.md`](../../hardware/XIAO-UNIVERSAL-BASE/docs/design-specification.md)：

| 验证模块 | 硬件位号 / 引脚 | 供电域 | 启动自检行为 | 预期判据 |
|---|---|---|---|---|
| MCU / 存储 | XIAO ESP32-S3 (`8MB Flash` + `8MB OPI PSRAM`) | `XIAO_3V3` | 自动打印芯片版本、Flash/PSRAM 容量、复位原因 | 8 MB Flash + 8 MB PSRAM 正常识别 |
| 用户 LED | `GPIO21`（低电平点亮） | `XIAO_3V3` | 后台心跳灯（慢闪=PASS / 双闪=WARN / 快闪=FAIL） | 肉眼可见心跳状态 |
| `I2C0` 总线 | `D4_SDA=GPIO5`, `D5_SCL=GPIO6`（板载 `R1/R2 2.2 kΩ` 上拉至 `XIAO_3V3`） | `XIAO_3V3` | 100 kHz 扫描 `0x08..0x77` | 必须见 `0x49`；接电池时见 `0x36`；`0x48` 默认空置供外接 `ADS1115` |
| 板载温感 `U5` | `TMP102AIDRLR` @ **`0x49`**（`ADD0=XIAO_3V3`） | `XIAO_3V3` | 自动读取配置寄存器（校验 `R1:R0=11`）与温度 | 室温正常、`<75 °C`（`≥85 °C` 触发 `X5R` 电容温限告警） |
| 高边库伦计 `U2` | `MAX17260SETD+` @ **`0x36`**（`RSENSE=10 mΩ`、`NTC1=10 kΩ B3435`） | **`VBAT_CELL`** | 探测 `0x36` 并**严格只读**遥测；若 `POR=1` 提示运行 `bat init <cap_mah>`（不静默覆写容量） | **纯 USB 供电无电池时 NACK 属正常**（`Q2` 阻断倒灌）；接 1S 电池（`≤4.35 V`）后应 ACK，确认 `CSEL=1`（高边采样），执行 `bat init` 后核对 `NTC1` 与 `TMP102` 温差 |
| 模拟口 `J_ANALOG` | `D0..D3 = GPIO1..4`（`ADC1_CH0..3`） | `ANA_3V3` 滤波域 | 被动高阻采样 8 次均值 + 曲线拟合校准 | 无驱动安全采样（注意 `D3/GPIO4` 与 `J_SPI.6` 共用） |
| `J_UART` / `J_DEBUG_B` | `D6_TX=GPIO43`, `D7_RX=GPIO44` | `EXT_3V3` | **按需命令** `uart-loop`（测完自动释放高阻） | 短接 `J_UART.3↔4` 或 `J_DEBUG_B.4↔5` 后精确回环 |
| `J_SPI` | `D8_SCK=GPIO7`, `D9_MISO=GPIO8`, `D10_MOSI=GPIO9`, `D3_CS=GPIO4` | `EXT_3V3` | **按需命令** `spi-loop`（1 MHz，测完自动释放高阻） | 断开 `J_ANALOG.6` 并短接 `J_SPI.4↔5` 后 16 B 全双工回环精确匹配 |

> [!WARNING]
> - 控制台独占原生 **USB Serial/JTAG（`GPIO19/20`）**，从而彻底释放 `GPIO43/44` 供 `J_UART` 回环测试。
> - `J_I2C1–J_I2C4` 线序为 **`GND / EXT_3V3 / SDA / SCL`**（Qwiic/STEMMA 顺序），**严禁直插反序 Grove 线缆**。
> - `J_BAT` 仅限接入单节 **1S 锂电（`≤4.35 V`）**，首次插电前务必用万用表核对红黑极性与丝印 `1+ / 2-` 一致。

## 2. 构建、烧录与交互命令（Windows PowerShell / ESP-IDF v6.1）

推荐使用自带的 [`build.ps1`](build.ps1)（自动发现并激活 ESP-IDF、校验 `xtensa-esp32s3-elf-gcc`、按 `sdkconfig.defaults` SHA-256 自动刷新过期 `sdkconfig`，并在仓库路径含中文字符时自动按工作树哈希隔离同步源码至 `%LOCALAPPDATA%\xiao-base-v141-<hash8>` 纯 ASCII 短路径以规避 Windows 下 GCC `picolibc.specs` 编码报错）：

```powershell
# 运行主机侧契约校验 + 纯 C 编解码单元测试（需 MSVC Build Tools；无 MSVC 时默认 fail-closed 退出，可加 -AllowSkipNativeTests 仅跑契约校验）
.\firmware\minimal_verify\build.ps1 -Action test

# 编译 esp32s3 固件并查看体积
.\firmware\minimal_verify\build.ps1 -Action build
.\firmware\minimal_verify\build.ps1 -Action size

# 烧录并打开 USB Serial/JTAG 监视器（替换实际 COM 口；自动同步 sdkconfig.defaults）
.\firmware\minimal_verify\build.ps1 -Action flash-monitor -Port COMx
```

纯 ASCII 路径下也可直接使用标准 `idf.py`：

```powershell
cd firmware\minimal_verify
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

### 交互式 CLI 命令（提示符 `xiao-v14.1> `）

- `help`：列出全部命令
- `info`：输出芯片、Flash/PSRAM 与 v14.1 引脚契约
- `selftest`：重新执行非破坏性全项自检并输出汇总表
- `i2c-scan`：扫描 `I2C0` 总线设备并标注已知地址
- `temp`：读取 `TMP102 (0x49)` 与 `MAX17260` `NTC1` / `DieTemp` 温差对照
- `bat [init <cap_mah> [ichg_ma] [vempty_mv]]`：无参数时**只读**电池遥测；加 `init` 需显式传入电芯容量 `<cap_mah>` 以写入 EZ 模型、启用 `NTC1` 并清除 `POR`（例：`bat init 1000 50 3300`）
- `adc`：被动采样 `J_ANALOG` 四路 ADC1 电压
- `gpio-read`：被动读取数字引脚当前电平
- `uart-loop`：`J_UART` / `J_DEBUG_B` 回环测试（需先短接 `D6_TX↔D7_RX`）
- `spi-loop`：`J_SPI` 全双工回环测试（需先短接 `MISO↔MOSI` 且断开 `J_ANALOG.6`）
- `led <on|off|ok|warn|fail>`：手动控制 XIAO 用户 LED
- `watch [count] [period_ms]`：周期打印温度与电池实时遥测（总时长上限 10 分钟，期间按任意键可中止）

## 3. 驱动选型与主机验证边界

- **驱动选型说明**：按 `esp32-embedded` 规范先行检索了 [LibDriver](https://github.com/libdriver)，其仓库当前未收录 `TMP102` 与 `MAX17260` 驱动；因此基于原厂数据手册（TI `SBOS397I` Rev June 2024、ADI `19-100249` Rev 2 / `UG6595`）与 ESP-IDF v6.1 原生 `driver/i2c_master.h` 实现了极简、解耦的纯 C 编解码层 + I²C HAL 驱动。
- **主机侧自动化验证**：
  - `python firmware/minimal_verify/tests/verify_hw_contract.py`：自动比对 `v14.1-pin-net-contract.json` 与 `base_v14_1_pins.h` 全部引脚、地址与器件参数；
  - `firmware/minimal_verify/tests/test_codecs.c`：覆盖 `TMP102` 表 6-2/6-3 黄金向量、`MAX17260` 大小端/符号/量程/`CSEL` 保留/单调性与往返属性不变量。
- **待真机验证项**：I²C 上拉波形与 100/400 kHz 实际 ACK、`U2 MAX17260` 接入 1S 电池后的自动高边 `CSEL` 检测与 `NTC1` 实测温差、`U5 TMP102` 实测精度、`J_UART`/`J_SPI` 排针物理回环与 `J_ANALOG` 实测 ADC 精度，均需首板回板通电后实测确认。
