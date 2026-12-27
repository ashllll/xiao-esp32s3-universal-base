# XIAO 通用扩展底板 v11 四层 PCB 实施与双 skill 收口记录

> **当前态（2026-12-22 晚 · `after-skill-polish` 同步版）**：v11 四层 PCB 已完成 `easyeda-pro-design` 与 `lceda-layout-skill` 双 skill 全量收口，**已同步至主目录 `hardware/XIAO-UNIVERSAL-BASE/project/` 与 `hardware/XIAO-UNIVERSAL-BASE/manufacturing/`**，并打包归档为 `hardware/XIAO_UNIVERSAL_BASE_V11.epro2` 与 `hardware/XIAO_UNIVERSAL_BASE_V11.zip`（写前备份 `evidence/v11-pcb-20261222/backup-before-skill-polish/project`）。早期 `phase4-final` 里程碑（712/714 线、170 孔、4 铺铜）已由本终态取代。

## 1. 变更摘要（四层改版 + 双 skill 最终收口）

- **机械与器件**：保留 58.0001 × 42.5 mm 板框（R2.54、无 M3 安装孔）与锁定边界；23 个固定/接口件全程锁定未动，61 器件 / 208 焊盘。四铜层叠层为 `Top Layer (1)` / `GND_L2 (15)` / `PWR_L3 (16)` / `Bottom Layer (2)`（总厚 66.680465 mil），保留 1 个天线禁布区 `RF_ANT_KEEPOUT`。
- **RT-34 归零与 712 vs 714 口径差根因关闭**：定位前期 `phase4-final` 中 live 回读 712 线与保存解析 714 线的 2 条差异为 `.epcb2` 中 2 条 `0.0024 mm` 旧 `3V3` 退化短线（`c08a9a6d0acba7ff`、`10da3467cfc4a376`）；清理后冷重开回读与保存 `.epro2` 解析完全统一为 **677 线段**，`dangling_stub_count: 4 → 0`。
- **PW-10 DC-DC SW 紧凑铺铜**：删除原 `BB_SW1` / `BB_SW2` 长细线，在 L1 按优先级 `L1_BB_SW1_POUR (1)` → `L1_BB_SW2_POUR (3)` → `L1_TOP_GND_POUR (5)` 铺设对称紧凑铜皮包裹 `L1.1`/`L1.2` 至 `U6.4`/`U6.2` 旁，保留 `0.28 mm × 1.526 mm` 引脚出线桥，实测面积均为 **5.79 mm²**（≪ 100 mm²）。总铺铜数 `4 → 6`。
- **RT-26 碎线段重构**：简化 `VSYS` 3 条主干（`31→3`）、`D4_SDA` `U5.6→R1.2`（`11→5`）、`D5_SCL` `U5.1→R2.2` 与 `J_XIAO_L.6`（`9→4`）、`DBG_TMS` L1（`1→0`）及 `GND` `U2.8`（`2→0`，由 L1 铺铜直连），总线段 `714→677`，`<0.5 mm` 碎段 `58 (8.12%) → 16 (2.36%)`（压降 72.4%），T 节点 `6→3`（0 自由 T）。
- **L-18 回流地孔补强**：为 `VSYS@a13352` `(17.450, 17.001)` 新增地孔 `(16.650, 17.521)`（距 0.954 mm）；将 `VSYS@0f5c90` `(14.200, 18.851)` 旁既有地孔移至 `(13.280, 18.851)`（距 0.920 mm），总过孔 `170→171`，`≤1 mm` 回流地孔率 `58/64 (90.62%) → 60/64 (93.75%)`。
- **制造包与主目录同步**：重新导出四层高清图、`.epro2`、Gerber、BOM/CPL（CSV+XLSX）、PCB Protel2 网表、`board.ipc` 与冷重开原生原理图网表（193,851 B `.enet`），同步至主目录 `project/` 与 `manufacturing/`，7 项制造文件与快照逐字节 SHA256 一致。

## 2. 最终验收结果（`after-skill-polish` 口径）

| 检查项 | 实测结果 | 证据文件（均在 `evidence/v11-pcb-20261222/`） |
|---|---|---|
| 官方无头 DRC 桥 | `ok=true, verified=true, passed=true, repourOk=6, repourErr=null` | `skill-polish-cli-bridge-drc.json` |
| 独立冷重开回读 | 61 器件 / 23 锁定 / 677 线 / 171 孔 / 6 铺铜 / 1 禁布区；`pcbDrcTotal=0`、`schDrc=[]`；规则 `自定义配置2` | `skill-polish-reopen-verify.json` |
| 保存 `.epro2` 解析 | 61 器件 / 208 焊盘 / 677 线 / 171 孔 / 6 铺铜；`errors=0`（与冷重开 0 差异） | `skill-polish-epru-board.json` |
| SCH↔PCB 逐脚网表 | 61/61 器件、198 脚（含 6 显式 NC）、**0 错网** | `skill-polish-dual-skill-audit.json` |
| `lceda-layout-skill` 评分 | `non45=0, longDiag=0, passThrough=0, bends90=0, foldbacks=0, via_in_pad=0, dangling_stub=0`；`sw_pours_measured`: BB_SW1=5.79 mm², BB_SW2=5.79 mm²；`frags<0.5mm=16 (2.36%)`；`return_via≤1mm=60/64 (93.75%)`；`t_junc=3`；`cost=167,623.89` | `skill-polish-route-score.json` |
| `auto_cleaner.py` 只读复核 | `stubs_removed=0, collinear_merged=0, parallel_removed=2`（候选确认非冗余） | `skill-polish-auto-cleaner.json` |
| Gerber 一致性门禁 | `passed=true`：板框 58.0×42.5 mm、171/171 钻孔（0.2997 mm×30、0.3 mm×141）、61/61 飞针器件、4 铜层 `GTL/G1/G2/GBL` | `skill-polish-gerber-gate.json` |
| `cam_mask_check` 阻焊桥量测 | 底面 `GBS`（72 开窗）最小阻焊桥 **0.7384 mm**（0 处 `<0.10 mm`）；顶面 `GTS`（208 开窗）排除同网/同脚叠盘后异网最小为 `U2` 0.4 mm QFN **0.0742 mm**（12 对 `<0.10 mm`）及 `U5` **0.0999 mm** | `skill-polish-cam-mask-check.json` |
| 四层高清截图目视 | L1 Top（含 SW1/SW2 铺铜）、L2 GND、L3 PWR、L4 Bottom 全板逐层核对通过 | `after-skill-polish/shots/{top-l1,l2-gnd,l3-pwr,bottom-l4}.png` |

## 3. 剩余限制与物理阻断数据

1. **顶面细间距阻焊桥工艺风险（`cam_mask_check` 实测）**：`U2`（MAX17260 0.4 mm QFN）相邻异网引脚阻焊桥名义值 `0.0742 mm`（`lower_bound=0.07419 mm < 0.10 mm`），`U5`（SOT-563）`0.0999 mm`；投板前需确认板厂绿油桥/LDI 工艺或接受 `U2` 脚间合并开窗。
2. **4 处物理受阻 L-18 过孔（均为低速 I²C/JTAG）**：
   - `D5_SCL@6e244fd149236216` `(25.350, 19.601)`，最近地孔 `2.578 mm`（南邻 `RF_ANT_KEEPOUT` `y≤19.20`，北侧 0.95 mm 内被 L1 `DBG_TDO` 占满，最优间隙 `-0.109 mm`）；
   - `D5_SCL@460415f555c5c184` `(35.000, 23.601)`，最近地孔 `2.110 mm`（紧邻锁定排母 `J_XIAO_R.3` `(36.49, 23.66)`，最大间隙 `0.003 mm`）；
   - `DBG_TMS@eef8ab08eddd37f1` `(21.250, 11.951)`，最近地孔 `1.250 mm`（受 L2 `DBG_TMS` 与 L3 `VBAT_FUSED` 夹逼，最大净距 `0.121 mm < 6 mil`）；
   - `DBG_TMS@30e80371ee894506` `(29.600, 25.901)`，最近地孔 `1.200 mm`（受 XIAO 底面测试点阵列与 L1 `DBG_TDO` 阻挡，最优间隙 `-0.090 mm`）。
3. **16 段剩余 `<0.5 mm` 碎段**：均为高密度焊盘/过孔紧邻出线（`D4_SDA` 5、`D5_SCL` 4、`VSYS` 3、`VBAT_IN` 2、`VBAT_CELL` 1、`DBG_EN` 1）。
4. **设计输入与实物/固件未闭环**：`design_inputs_check.py` 仍 `ready_for_freeze=false`（5 项 blocker：P-pogo / P-protection-board / P-U5-fp / P-sch-pcb-drift / P-v10-ripple-thermal）；固件 MAX17260/0x6C 适配与首板实测待做；`.epro2` 的 `project_meta.description` 仍为历史电池链文案；官方 DRC 0 不等同工厂 DFM 签核与实物验证。
5. **EP 散热与盘中孔（`via_in_pad=0`）复核与冻结定论（2026-12-22 补充）**：核对 `skill-polish-epru-board.json` 确认 `U6`（`SGM62112-3.3`，EP `2.3×1.5 mm`）左右紧贴边缘 `0.30–0.35 mm` 已有 4 颗 Ø0.3/0.6 mm GND 孔（`(16.05,16.15)/(16.05,17.05)/(12.50,16.15)/(12.50,17.05)`，2.5 mm 内共 7 颗）连通 L1/L2/L4 整板地铜（各 `2383 mm²`），在电池 0.8 A（自耗 ~0.22–0.30 W）与 USB 1.2 A（~0.35–0.50 W）下估算温升 ~18–34 °C，与 EP 内加 2×2 盘中孔仅差 ~6–10 °C；`U2`（<0.1 mW，上下已有 4 颗 GND 孔）与 `Q1`（~0.02 W）无发热压力。**定论：v11 维持现状直接投板，不返工改盘中孔**；首板实测 `P-v10-ripple-thermal` 闭环，若 v12 改板再顺手将 `U6` EP 改为直接连接并补 2×2 树脂塞孔盘中孔（详见 `20261222-v11-change-archive.md` §4）。

## 4. 备份、归档与回滚

- **正式归档**：`hardware/XIAO_UNIVERSAL_BASE_V11.epro2`（单文件便携工程）与 `hardware/XIAO_UNIVERSAL_BASE_V11.zip`（含 `.epro2` + `.eprj3` 项目目录 + 最新制造包 + 文档 + 双 skill 验证证据与四层图 + `SHA256SUMS.txt`）。
- **写前备份链**：`backup-before-skill-polish/`（双 skill 收口前）← `backup-before-final-polish/` ← `backup-before-no90/` ← `backup-before-autoroute-fix/` ← `backup-before-phase2-4layer/` ← `backup-before/`。
- **回滚方式**：整目录恢复对应备份的 `project/`（或导入对应 `.epro2`），在 EDA 中重开后复跑 `cli_bridge --drc` 与 `gerber_gate.py`。

## 5. 规则化结论

可复用经验见 [012-原生PCB批量改板的旧铜清理与回读闭环.md](../practices/012-原生PCB批量改板的旧铜清理与回读闭环.md)；复盘见 `docs/workflow/feedback/2026-12-22.md`；主仓状态落点见根 `README.md`、`docs/index.md`、`hardware/XIAO-UNIVERSAL-BASE/README.md`、`hardware/XIAO-UNIVERSAL-BASE/docs/verification.md` 与 `20261222-v11-change-archive.md`。
