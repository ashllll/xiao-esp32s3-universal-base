# XIAO ESP32-S3 通用扩展底板 v14.1 — 验证证据

> **版本与环境**：`XIAO 通用扩展底板 v14.1`（`project/XIAO 通用扩展底板 v14.eprj3`），嘉立创 EDA 专业版 `4.1.140.8cc86230`（无头 CLI 冷重开模式），Python 3.13 + Shapely 2.1.2 零信任 Gerber/Drill/Mask/Paste/Silk/BOM/CPL/Netlist 独立复测 + `lceda-layout-skill`（v0.6.0）/ `lceda-sch-rules` / `easyeda-pro-design` 官方门禁工具。
> **更新日期**：2026-12-27
> **证据与归档落点**：`project/sha256.txt`、`manufacturing/sha256.txt`、`sources/datasheets-manifest.json`、`design/v14.1-pin-net-contract.json`、`design/design-inputs-v14.1-20261227.json`（本地中间证据：`hardware/XIAO-UNIVERSAL-BASE/evidence/v14_1-cleanup-20261227/`，回滚点：`XIAO 通用扩展底板 v14_backup/`）。

---

## 1. v14 零信任复审与 v14.1 轻量收口闭环台账

| 编号 | 级别 | v14 复审发现 | v14.1 收口动作 | 零信任实测证据 | 判定 |
|---|---|---|---|---|---|
| `P1-REPO-01` | P1 | 主仓库根 `README.md`、`docs/index.md`、`CHANGELOG.md` 停留在 `v12`，且存在旧固件残留与误建 `%SystemDrive%/` | 同步根文档、`mkdocs.yml` 与 `CHANGELOG.md` 至 `v14.1`；清理 `%SystemDrive%/` 与失效 `scripts/verify_hardware.py`，配置 `.gitignore` 正式跟踪 `v14.1` | `mkdocs build --strict` 退出码 `0`；Git 工作树干净受控 | PASS |
| `P1-ELEC-01` | P1 | `Q1/Q2 (CSD25402Q3A)` `-1.8 V` `R_DS(on)` 被误写为 `≤12.5 mΩ`（`SLPS454B` 实为 `74/300 mΩ @-1.8 V`），且需界定 `SS34` 高温反漏边界 | 全套文档、`1_PWR` Note #2 与 `design-inputs-v14.1` 更正为 `SLPS454B` 真实值（`7.7/8.9@-4.5V, 13.3/15.9@-2.5V, 74/300@-1.8V`），明确满载电池区间 `VBAT≥3.0 V` 并列入首板 `85 °C` 必测项 | 与 `CSD25402Q3A_TI.pdf` p.1/p.3 及 `.enet` 属性 100% 对齐 | PASS |
| `P1-ELEC-02` | P1 | `U6 (SGM62112-3.3)` 升压区 `800 mA` 上限、`F1` `50/60 °C` `I_hold` 数值与 `1_PWR` Note #4 三方不一致 | 电池模式 `EXT_3V3` 持续额定统一封顶 `≤0.80 A`（满电 `VSYS>3.8 V` 可达 `0.95 A`），修正 `F1` `I_hold=2.00/1.58/1.42/1.17/0.93 A` 并同步 `1_PWR` Note #4 | 与 `SGM62112` `Rev. A.2` p.1 及 `SP-PTC-006 Rev A6` p.5 闭合 | PASS |
| `P1-ELEC-03` | P1 | `D1` 浪涌最大钳位（`7.0–7.5 V`）高于 `6.0 V` 表述；`NTC1` 无据标注 `AEC-Q200` | 区分 `D1` `5.0–5.5 V typ` 与 `7.0–7.5 V max` 钳位（禁 `>4.5 V` 直灌，`F1` `Vmax=6 VDC`）；移除 `NTC1` `AEC-Q200` 无据标签 | 与 `ESD4V5D3BA_YANGJIE.pdf` p.2 及 `NTCG163JF103FT1S` PDF 吻合 | PASS |
| `P1-ELEC-04` | P1 | 过放锁死 `~25.2 µA` 静态耗电被误归于 `R10 (1 MΩ)` | 更正为 `R5 (100 kΩ) + R11 (10 kΩ) + Q3` 支路 `22.73 µA` + `R10` `2.50 µA`（合计 `25.23 µA @2.5 V`） | KCL 精确闭合 | PASS |
| `P1-SI-01` | P1 | `USB_DP/DN`（`0.16/0.16 mm`）微带阻抗误写为 `93 Ω` | 更正为实算 `Z_diff ≈ 110 Ω`（`33.55 / 28.13 mm`，`0` 跨 `L3` 分割槽，满足 ESP32-S3 USB 2.0 Full-Speed 12 Mbps） | Hammerstad-Jensen / IPC-2141 实算一致 | PASS |
| `P1-DFM-01` | P1 | 全量 `CPL` 含 22 颗后焊 THT 件（含最高耐温 `200 °C` 的 `J_XIAO_L/R` `H5.7` 排母） | 新增预剔除全部 22 颗 THT 件的 **`XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.{csv,xlsx}`（42 行纯贴片清单）**，并在 `datasheets-manifest.json` 注明 `H5.7` 第 1 页权威范围与 `J_BAT` 极性核验 | `CPL_SMT_ONLY` 精确 42 行 SMD，`.GTP` 通孔 0 锡膏 | PASS |
| `P1-LAY-01` | P1 | 残留 `$2N3016 / $2N3023` 自动网络名，`verification.md` 漏报部分 `route_score` 观察指标 | 原理图、PCB、网表与契约同步显式命名为 **`MAX_TH` / `MAX_REG`**（`$2N*` 清零）；下文完整披露 `route_score` 全量实测 JSON | 全工程 `$2N*` 计数 = `0`，冷重开 ECO + DRC 0 错 | PASS |
| `P2-SCH-01` | P2 | `1_PWR` `R6` 位号撞 `GND` 符号；`2_MCU` `USB_DP` 标签碰 `D3` 边框 | 调整 `R8` 地符号至 `X=1080` 与 `R6` 位号偏移、`USB_DP` 标签右移至 `X=1002`，升级 7 类全图元几何碰撞门禁 | 双页 **7 类几何重叠全部 = `[]`**，2800 px 渲染目视无叠字 | PASS |
| `P2-PCB-01` | P2 | `R5`、`R11`、`RSENSE`、`FB1`、`C_REG`、`U3`、`R7` 顶层丝印位号远离本体，`J_SPI` `MI` 贴近框线 | 7 处位号全部归位至本体旁，`J_SPI` 引脚标移至 `X=56.40 mm`，顶/底版本号更新为 `XIAO-BASE-V14.1` | `text_on_solder_mask_count = 0`，2D/3D 预览目视清晰 | PASS |
| `P2-PCB-02` | P2 | `6` 处 `1–2 µm` 端点舍入残桩、未切分 T 节点与 `L3 5V` `(16.50, 30.85)` `135°` 回折 | 吸附舍入端点、切分 `D4_SDA/D5_SCL/VBAT_CELL` T 节点并将 `L3 5V` 改为 `45°` 分支 | `dangling_stub_count: 6 → 0`，`unsplit_t: 4 → 1`，`foldbacks: 9 → 8` | PASS |
| `P2-DOC/BOM` | P2 | `1x4P` 排针 `Value` 未统一、`C1` 内嵌旧备注、`design-inputs` 7 份 PDF 版本/日期偏差、`J_I2C1–4` 缺防插 Grove 提示 | `6× 1x4P` 统一 `Value='PZ254V-11-04P'`、清理 `C1` 内嵌 `DEVICE`、校准 7 份 PDF 版本/日期、补充防误插 Grove 警告 | `design_inputs_check.py --require-ready` `ready_for_freeze: true` | PASS |

---

## 2. 原理图与四层 PCB 官方门禁及零信任实测数据（口径分列）

### 2.1 双页 A4 原理图门禁（`1_PWR` + `2_MCU`）

| 门禁 | 工具 / 方法 | v14.1 实测结果 | 判定 |
|---|---|---|---|
| Gate 1 逐脚网表契约 | 对比 `design/v14.1-pin-net-contract.json` | **64 器件 / 42 显式命名网络（`0` 条 `$2N*` 自动网名） / 202 连接 + 6 显式 NC（`U2.2–5, U3.4, U5.3`）= 208 脚**，0 差异 | PASS |
| Gate 2 原生 ERC（冷重开） | `eda.sch_Drc.check(true, false, true)` | `1_PWR (20d6ffaab99fe4d5): []`（29 器件）、`2_MCU (de9c3c9860f8f0c5): []`（35 器件）（注：无头默认 `pinConflictKeys=[]`，208 脚已逐脚人工+脚本复核） | PASS |
| Gate 3 7 类几何重叠 | 独立包围盒碰撞审计 | `Part-Part=[]`, `Flag-Part=[]`, `Flag-Flag=[]`, `VisAttr-VisAttr=[]`, `VisAttr-OtherFlag=[]`, `VisAttr-OtherPart=[]`, `Text-TitleBlock=[]` | PASS |
| Gate 4 画图规范（`lceda-sch-rules`） | `check_sch_rules.py` | `1_PWR`: **`0 ERROR(s), 0 WARN(s)`**；`2_MCU`: **`0 ERROR(s), 0 WARN(s)`** | PASS |
| Gate 5 全页高清目视 | 2800 px `v14_1-1_PWR-render.png` / `v14_1-2_MCU-render.png` | 标题栏 `V14.1`、`R6`/`GND`、`USB_DP`/`D3`、`MAX_TH`/`MAX_REG` 及设计说明清晰无遮挡 | PASS |

### 2.2 PCB 官方原生与 `cli_bridge.py --drc` 硬门禁（冷重开）

- **`cli_bridge.py --drc` 原始输出**：
  ```json
  {
    "ok": true,
    "transport_ok": true,
    "verified": true,
    "value": {
      "repourOk": 6,
      "repourErr": null,
      "ratlineTotal": 0,
      "detailCount": 0,
      "passed": true,
      "detail": null
    }
  }
  ```
- **冷重开原生严格与详细 DRC + 3D 模型回读**：
  - `drcStrict: []`、`drcTotal: 0`、`ratlineTotal: 0`、`missing3d: []`；
  - 图元统计：`comps: 64, pads: 218, lines: 790, vias: 177, pours: 6, texts: 75`；
  - 对称四层叠层回读：`1.378 / 8.283 (PP) / 0.689 / 41.929 (FR4) / 0.689 / 8.283 (PP) / 1.378 mil`，`totalThickness: 63.417 mil`（`JLC04161H-7628`）。

### 2.3 官方 `epru_reader.py` / `route_score.py` / `gerber_gate.py --strict-dfm` 原始指标

- **`epru_reader.py`**：`records=13089, errors=0, outline=58.0001x47.5mm, comps=64, lines=790, vias=177`
- **`route_score.py` 全量实测指标（保存文件解析口径，零隐瞒披露）**：
  ```json
  {
    "pad_exit_review_count": 134,
    "unsplit_t_review_count": 1,
    "total_lines": 790,
    "total_length_mm": 1481.69,
    "avg_segment_mm": 1.88,
    "non_45_segment_count": 0,
    "non_45_ratio_pct": 0.0,
    "long_diagonal_gt_3mm_count": 0,
    "component_passthrough_count": 1,
    "fragment_lt_0_5mm_count": 93,
    "fragment_ratio_pct": 11.77,
    "bends_45_count": 511,
    "bends_90_count": 22,
    "bends_acute_foldback_count": 8,
    "t_junction_node_count": 32,
    "noise_vertex_count": 505,
    "non_gnd_via_count": 84,
    "return_via_le_1mm_count": 31,
    "return_via_le_1mm_pct": 36.9,
    "via_in_pad_count": 0,
    "via_in_solder_mask_count": 0,
    "silkscreen_issue_count": 0,
    "dangling_stub_count": 0,
    "sw_pour_oversize_count": 0,
    "parallel_redundant_count": 16
  }
  ```
  - *观察项说明*：硬红线项（`non_45 = 0`、`long_diagonal_gt_3mm = 0`、`via_in_pad = 0`、`via_in_solder_mask = 0`、`silkscreen_issue = 0`、`dangling_stub = 0`、`sw_pour_oversize = 0`）全部为 **`0`**；残余观察项中 `component_passthrough_count=1` 为 `R10` 自身 `BAT_NEG` 同网出盘短线（距中心 `0.339 mm`），`unsplit_t=1` 与 `parallel_redundant=16` 为 `Q1/Q2/VSYS` 多引脚功率并联汇流节点，`return_via_le_1mm=31/84 (36.9%)` 因全板 `L2_GND` 为 `2435.1 mm²` 完整参考地平面提供连续镜像回流。
- **`gerber_gate.py --strict-dfm` 原始指标（`passed: true`）**：
  ```json
  {
    "passed": true,
    "board_outline": { "passed": true, "board_mm": [58.0001, 47.5], "gerber_gko_mm": [58.0, 47.5] },
    "via_drills": { "passed": true, "board_via_count": 177, "gerber_via_drl_hits": 177, "gerber_via_tools_mm": { "0.3mm": 177 } },
    "components": { "passed": true, "board_component_count": 64, "flying_probe_component_count": 64, "identity_verified": true },
    "cam_dfm": {
      "engine": "shapely",
      "passed": true,
      "tht_paste_hit_count": 0,
      "ep_solid_paste_warning_count": 0,
      "via_drill_in_solder_mask_count": 0,
      "text_on_solder_mask_count": 0,
      "silkscreen_on_solder_mask": { "gto_on_gts_area_mm2": 0.084, "gbo_on_gbs_area_mm2": 0.0 }
    }
  }
  ```

---

## 3. 尚未验证边界（打样与首板实测必测项）

当前验证覆盖双页原理图、对称四层 PCB、Gerber/钻孔/钢网/阻焊/丝印 CAM 几何、3D STEP 模型与 100% 原厂数据手册交叉核验，**尚未打样、贴片或进行实板通电验证**。投板前与回板后须执行：

1. **嘉立创下单工艺确认**：必须选择 **`JLC04161H-7628` 标准 1.6 mm 四层板** + **绿色阻焊油墨（Green Solder Mask）**；SMT 贴片上传 **`manufacturing/XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.xlsx`**（42 颗贴片件），在 3D 预览页人工复核全部有源器件与二极管极性；`J_XIAO_L/R`（`H5.7`，耐温 `200 °C`）与 `TP_*` 顶针在回流焊后后焊。
2. **机械落座与电池线序核对**：卡尺复测 XIAO 公排针落座高度（`8.2–9.3 mm`）；插接第三方 `JST-PH-2.0` 锂电前用万用表确认红黑极性与板面 `J_BAT`（`1=+ / 2=-`）一致。
3. **首板限流上电与高温测试**：使用 `≤4.20 V / ≤200 mA` 限流源（严禁超过 `D1` `4.5 V` 阈值）验证正接/反接/USB+反接、`Q2` 压降、`85 °C` 下 `D2` 反漏在 `R9` 上的 `5V` 残压、`U6` Auto PFM/PWM 轻载静态电流 `~35 µA` 及双工况满载温升（局部板温 `≤85 °C`）。
4. **I²C、电量计与调试实测**：验证 `U2 (MAX17260, 0x36)`（`NTC1 B=3435 K`）、`U5 (TMP102, 0x49)` 与外部 `0x48` `ADS1115` 同总线零冲突通信、`J_DEBUG_A (JTAG/EN)` 及 `J_DEBUG_B` USB Full-Speed 通信。
