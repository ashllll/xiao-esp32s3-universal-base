# 013 · v11 全板 NGspice 仿真与原生 EDA 仿真页：流程、错误与复用清单

- **适用**：XIAO 通用扩展底板 v11 的逐块 NGspice 仿真、嘉立创EDA专业版（EasyEDA Pro）4.1.128 的官方原生 NGspice 仿真页，以及 v5 的 TVS 瞬态 / 容差专项。
- **当前事实**：9 个 canonical 网表、9 个原生 NGspice 仿真页、9 个插件手动网表场景；基线 61 器件 / 41 网 / 192 连接 / 6 显式 NC；v5 共 1539 次 ngspice-47 运行，失败列表为空；自检 333/333，MANIFEST 183/183（SHA-256 `387242b45beb87e0ced2c6467cae39c18bef288d8c5df62dee15ed25ccd90b40`）。
- **不能声称**：未打样、未实板验证、不得签核。A 级原厂模型只有 D3 USBLC6-2SC6（ST PSpice，仅 27 °C）；其余是 B/C 级或接口等效。
- **证据总入口**：[simulation/README.md](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/README.md)、[总报告](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/simulation-report.md)。
- **首次/复发**：2026-12-22 首次系统整理；下列失败多为一次就足以卡住交付的坑。

## 1. 先分清三种证据，互不冒充

| 证据 | 生成方式 | 能证明什么 | 不能替代什么 |
|---|---|---|---|
| 独立 canonical（ngspice-47） | `netlists/B*.cir` 直接由本机 ngspice-47 运行，存 `results/canonical/` | 全电路、探针、扫参、原始数值；是模型/激励层面的事实基准 | 不能证明 EDA 原生页真的能保存、重开、运行 |
| 插件手动网表（官方 NGspice 插件 v1.11.2，内置 ngspice-wasm） | 清空插件网表面板，粘贴 `netlists/eda/*_eda.cir`，点运行并导出 | 在官方插件中的实跑对照；可见 EDA 版本差异 | **不是**原生仿真页，不能拿来填 A2/G2 |
| 原生 NGspice 仿真页 | 项目树菜单新建仿真 → NGspice；官方页生成网表，内置 ngspice-wasm 运行 | 页面承载真实电路、保存、关闭重开、读回、再次运行 | 只覆盖页面暴露的顶层节点与 `.tran 5u 25m 0` 单端点，不能替代全部扫描与模型验证 |

可读的顺序是先 canonical 定电路与数值，再用插件手动网表对照 EDA 版本，最后用原生页证明交付形态；任一层的数字不在容差内就先定位，不直接改报告。

## 2. 完整工作流（可按序复用）

1. **定界与副本**：确认对象版本（v11）、范围（全部功能块）、验收判据与引擎（NGspice）；交付仿真仅改 `simulation/` 拷贝，另改根 CHANGELOG 与相关文档索引，原 v11 工程/PCB/制造文件只读。开工前记录原工程 7 个文件的 SHA-256；结束时逐个复核。
2. **覆盖矩阵先行**：从 `manufacturing/XIAO_UNIVERSAL_BASE_NETLIST.enet` 的 `pinInfoMap` 与 `design/v11-pin-net-contract.json` 交叉生成 61 器件 / 41 网 / 192 连接 / 6 显式 NC（U2.2–5、U3.4、U5.3）。六块责任唯一且加总 61：B01 12、B02 5、B03 15、B04 6、B05 10、B06 13；B01b、B03a/b/c 是同一批器件的风险/边界场景，不能重复计数。用脚本断言，不手抄。
3. **模型登记与来源**：按 A（原厂 SPICE）/B（手册推导紧凑）/C（接口等效）分级，逐项登记文件、URL/手册页、适用温度与不可声称项（[model-register.md](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/model-register.md)）。原厂模型优先；找不到就诚实简化。ST USBLC6-2SC6 原厂 PSpice 从 Internet Archive 快照取回并保留 ZIP 与 `.lib` 哈希，明确只在 27 °C 有效；B06 `.temp 27`，其 D3.6/D3.4 的 1 mΩ 串阻是数值正则化，不是厂商参数。
4. **独立 canonical 网表**：9 份 `netlists/B*.cir` 覆盖 9 个场景（B01、B01b、B02、B03a/b/c、B04、B05、B06）。使用明确边界源/负载；`.op` 为主，B04 用三点 `.dc`，B01b 用 1 A / 5 A `.op`；B06 引原厂模型与 `.temp 27`。`scripts/run_all.sh` 只接受恰好 9 份、退出码 0、日志无 `Error:` / `Fatal error` / `no simulations run`（[run_all.sh](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/scripts/run_all.sh)）。
5. **EDA 插件对照（辅助）**：`make_eda_netlists.py` 把 `.include` 内联为扁平网表、去掉 `.control`、把 `.op` 改成等价单点 `.dc`；在官方 NGspice 插件 v1.11.2 逐份手动运行并导出 CSV 到 `results/eda/`；独立重跑用 `run_eda_raw.py`，在 `results/eda_raw/` 保留 raw 与 log。不要把它当原生页。
6. **原生页（交付主路径）**：用项目树菜单为每个场景建**官方** NGspice 页（Simulation2…Simulation10），不是手写/克隆 `.esch2`。每页放内置仿真器件 holder（承载真实子电路）、V1、R1、PRV1、GND 与连线；满足 ERC 后保存。读取 `getSimulationNetlistFile()` 的网表，在工具栏点“开始/暂停”运行，导出 CSV；关闭标签并从项目树**双击**重开，重新读回并再次运行。每页证据含 `netlist-readback.cir`、`waveform.csv`、`screenshot.webp`、运行记录（[native-eda-pages.md](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/native-eda-pages.md)）。
7. **v5 高级专项**：只扩展委托的第 1、5 项。B01b 热插拔 6×6 网格（R/L 各六档）+ 自设 T8H20 5 A 浪涌 7×6 网格，仅 D1 支路；B01、B01b、B03 各 300 个固定种子 MC 样本 + 扫参 + 角点。`Seed=20261222`，offset 101/202/303/404。`scripts/run_advanced.py` 生成 deck、运行、写 CSV/summary；先对齐 canonical 标称，再统计。
8. **验证、复核、交付**：`validate_simulation.py` 从原始输出重算并重建 `verification.json`；在全部改动结束后生成 `MANIFEST.sha256` 并 `shasum -a 256 -c`；独立复核者三轮（自检 → 独立副本重跑/复算 → 最终清单复验）；CHANGELOG 与结果卡更新；清理临时副本和 `__pycache__`，确认最终目录实际文件 = 清单集合。

## 3. 做得对的地方（可复用做法）

1. **把覆盖当数据结构而不是清单**：以 `.enet` 为单一事实源，脚本算分块、网络与 NC；`coverage-summary.json` 与逐器件/逐网 CSV 可复算。
2. **独立基准先于 EDA**：先跑 ngspice-47 canonical，再跑插件和原生页，三者数值互相约束；不把插件手动网表当原生页，不把空壳当运行。
3. **对“原生页”使用真实生命周期验收**：新建 → 保存 → 运行 → 关闭 → 双击重开 → 读回网表 → 再运行 → 导出 CSV。只验证 `format validate` 或打开截图不算。
4. **模型来源可追溯**：A/B/C 等级、原厂文件哈希、温度与不可声称范围逐条落盘；B01b 明确警告 VBAT_RAW 是 U2 CSPH、VBAT_CELL 是 BATT，BATT 绝对最大 6 V 而 CSPH 仅 VBATT±0.3 V。不把 B01b 的 1 A/5 A D1 子集当 U2 完整仿真。
5. **数值必须写参考点**：B01 报告相对 BAT_NEG；原生 CSV/截图相对 GND。把 `V(node)-V(bat_neg)` 当比较口径，B01 的 3.61315 V 与 3.631150 V 才一致。
6. **可重复优先**：固定 seed；MC 每次抽样的输入（B03 的 R6/R7/R8/R9 等）写进 CSV；同一代码两次全量运行，比数值输出而不比时间戳（见 §5.11）。
7. **失败与多解不藏**：B01 plain `.op` 的伪解单独留 `B01_branch_probe.csv`，不混进统计；明确它是失败对照，不是“未清理的无用结果”。`.nodeset` 只作支路选择，不约束解。
8. **自设阈值有标签**：100 mV、EN 1.0 V、BATT 6 V、CSPH 4.0/4.5 V 都写明“自设筛查线，不是设计规格”；均匀分布是假设，不是概率；有限网格/角点不是全局最坏。
9. **机器校验写进 validator**：行数、表头、seed 重放、统计量、越限计数、原始值与报告一致性都可自动重算；本轮 validator 333/333，保留既有 302 项不回退；复核者另做独立复算（55 项 0 mismatch）。
10. **清单与复核闭合**：validator 会改写 `verification.json`，所以改完报告后先重跑 validator、再重建 MANIFEST；写完复核记录会改变文件哈希，还要再重建并复验。原工程哈希单列，既存陈旧 `project/sha256.txt` 不擅自改。

## 4. 错误 / bug 的根因与修复记录

### 4.1 读数、页面与 EDA API

- **参考点误读（B01）**：截图 `V(PRV1)=3.61315 V` 与报告 `vbat_fused=3.631150 V` 看似差 18 mV；根因是前者以 GND、后者以 BAT_NEG（−0.018 V）为参考。修正：所有指标写成差分 `V(x)−V(bat_neg)`，报告与原生表都注明参考点。
- **空壳/插件结果冒充原生页**：手写或克隆的 `SIM-01` / `SIM-02` 页能在 `format validate` 与界面打开，但 `getSimulationNetlistFile()` 只有 62 B 空壳或没有器件模型；`lib_SimulationModel.create` 在 4.1.128 返回 undefined，写库绑定路线走不通。修正：从项目树“新建仿真 → NGspice”创建官方页，真实子电路放进 holder 的 `NGspice Params.modelData`；删除空壳页与其根索引；插件手动网表只记辅助。
- **holder 的 `Name` 塞了节点名**：`Name` 写成 `N1 0 XIAO_CAP_TEST` 时，官方网表构造器先按导线加 nets，再把 Name 当模型名追加，得到多出节点的 `XB01 testnet1 testnet2 N1 0 XIAO_CAP_TEST`。修正：`Name` 只写纯 subckt 名，`Pins` 写 `1=IN,2=OUT`，节点由导线自动生成。
- **创建组件的参数个数错**：给 `eda.sch_PrimitiveComponent.create(item,x,y,...)` 多传一个 `0`（9 参）会得到 `数据不符合规范`。正确为 8 参 `create(item,x,y,undefined,0,false,false,false)`。放置后立即 `getAll()` 属性为空，必须先 save 并等约 500 ms 再读；属性 ID 在不同页面/重开后可能变，每次重读，不能硬编码上一页的 UUID。
- **重开后看到旧文本**：重开页面后 EDA 的“NGspice 电路仿真”面板（AX textarea）仍显示上一个测试电路 `XIAO_CAP_TEST`，但 `getSimulationNetlistFile()` 的文档网表已是新电路。修正：以页面生成网表 + 重新点“开始/暂停”触发 EDA 仿真事件导入为准；不要仅凭 ARIA/截图判数据错。
- **关闭与重开操作**：标签页菜单“关闭标签”之后，AX 树可能有隐藏残留，必须用 `getSplitScreenTree()` / 页签清单确认；重开用项目树“仿真: NGspice1”的 **双击**（单 `invoke` 只选中）；重开后重读网表并再运行。
- **替换分析语句**：canonical 用 `.op` / `.dc` + `.control`；官方原生页自动追加 `.tran 5u 25m 0`。放进 holder 的 modelData 前，要剥掉 `.op/.dc/.tran/.ac/.end`（保留 `.temp` 等），前置 `.subckt XIAO_V11_<块>_PAGE A B` + `R_HOLDER A B 1e12` + `R_HOLDER_RETURN B 0 1e9`，末尾加 `VEDAALIAS1 testnet1 <主节点> 0`。页面的 V1/R1 仅给 ERC 偏置；holder 两脚的一端仅数值端接。页面只导出顶层节点，B04 只 0 mA、B01b 只 1 A；全扫参由 canonical/插件补。
- **B06 原厂子电路的直流环**：ST USBLC6-2SC6 宏模型内部含绑定电感，在板上同网引脚（D3.1/6、D3.3/4）直接短接会使静态求解出现零阻环；在 D3.6 与 D3.4 各串 1 mΩ 数值正则化后才收敛。该电阻不是厂商/布局参数，不能当板级阻抗证据；模型限 27 °C。

### 4.2 仿真 bug 与多解

- **B01 的第二个直流解**：无 `.nodeset` 的 plain `.op` 在 VCELL=3.0 V、ILOAD=1.0 A 的部分样本收敛到低电压支路（`BAT_NEG≈−4.19 V`、`VBAT_FUSED≈−2.41 V`），得到 5410.559 mV 的假“压降”。根因是 U3 的 2.0 V 自设供电门限形成门控环路，存在双稳。修正：每个 B01 `.op` deck 按当前参数计算 `.nodeset` 初值（vbat_cell、vbat_raw、vbat_in、vbat_fused、bat_neg、q1_gate），仅用于选支路；同点 plain_op 与 nodeset 各留一行于 `B01_branch_probe.csv`（5410.559 vs 173.831 mV），不计入结果。
- **浪涌 raw 变量名写错**：浪涌 deck 的电感叫 `LSOURCE`，raw 变量是 `i(lsource)`；网格统计却用 `raw.col("i(lwire)")`，抛 `ValueError: list.index(x): x not in list`。修法：先解析 raw 的变量名，再把网格与基线重跑路径都改为 `i(lsource)`；热插拔仍为 `i(lwire)`。不要按元件的“应有名字”猜变量。
- **波形源列没有跟上升沿一致**：热插拔 `PULSE(0 4.2 5u 50n ...)` 实际有 50 ns 线性上升，但导出 CSV 的 `v_src_v` 原实现只写 `4.2 if t≥5µs else 0`。修正：按 `4.2 * clamp((t-5µs)/50ns, 0, 1)` 生成；validator 断言 5 µs 前为 0、5.05 µs 后为 4.2、单调。导出波形也要接受同样的断言。
- **循环变量覆盖基线数据**：浪涌循环复用 `vraw/vn/il` 后，summary 的 `hotplug_baseline` 引到了浪涌值。修正：写完 `B01b_hotplug_waveform.csv` 后立刻缓存基线峰/时刻等标量，summary 只引用缓存。生成完整性校验时同时检查 baseline 的数值范围。
- **MC 抽样了 R8/R9 却没写进 CSV**：B03 两个 MC 循环确实把 R8/R9 传入 deck，但 `b03_row(...)` 漏传，导致输入证据不完整。修正：两处都补 `r8=r8, r9=r9`，MC 表头由 13 列变 15 列，重跑后各 300 行；统计数值不变。教训：抽样的每个随机量必须出现在样本输出里，validator 用 seed 重放核对。
- **把 `mode` 列转成数字**：通用 CSV 解析 `Number(v)` 把 `mode` 变成 NaN，过滤 empty 结果是空数组。修正：按列 schema 保留字符串列，其余转 float；并断言 battery 36 / usb 36 / disabled 1、corner 32+32。

### 4.3 校验器、清单和文档

- **validator 自己崩于角点结构**：`adv_close()` 对 corners 没有 `min` 时收到 None，随后又收到 `max` 是行 dict 的 TypeError。根因是把 sweeps 的标量 min/max 形状套在 corners 的 `{max: row}` 上。修法：按组结构断言——sweeps 比 min/max 与 max_row，corners 只比 max 行；不要临时 try/except 掩盖。
- **原文短语断言与实际措辞不一致**：检查 `"不是全局最坏" in report` 失败，因为正文自然写的是“不保证全局最坏 / 不能称全局最坏”。修正断言为语义子串（含“全局最坏”和“不能称”）；复核记录断言要求字面 `PASS`，结论只写“已通过”曾导致 1/333 失败，补字面 `PASS` 后全绿。教训：写断言前先读最终文本；保留机器要求时可调整文字，但不得弱化事实。
- **清单、计数与当前树脱节**：交付曾出现 109 条旧 MANIFEST（缺 49 个新文件、6 个已删、8 个哈希错）、旧 `independent-review.md` 仍说“62 B 空壳”和 210/210、报告写 331/332 而实际 333。修正：每次改动后按 `actual files − MANIFEST − __pycache__ ≡ manifest paths` 断言；先跑 validator 得到真实总数，再回填所有 `当前自检 N/N` 与 CHANGELOG；旧 v4 复核文件加“当时范围”声明并指向 `advanced-review.md`；不把旧计数当现状。
- **旧 raw 未随模型更新**：改了 B06 模型/网表后 `validate_simulation.py` 203/203 仍绿，但 `results/eda_raw/B06...raw` 是旧 23 列、缺 `v(d3_p6)`/`v(d3_p4)` 的旧输出；validator 当时没有检查 `eda_raw`。修正：重跑 9 份 raw，断言 B06 35 列、27 °C、raw 变量包含 d3 节点，并把这些断言接入 validator。凡派生输出升级，都必须纳入校验或重生成窗口。
- **报告事实错**：复核独立抓到 C6 实际 100 nF 而表写 10 µF；MAX17260 的 6 V 是 BATT 脚绝对最大，CSPH 限 VBATT±0.3 V，不能混指；截图名 `.png` 实际是 RIFF/WebP 字节（已统一 `.webp`）；CSV 扫描列重复单位 `(V) (V)`，B06 的 `v(dbg_*) (dB)` 数值实际是电压；曲线数曾写 4–40 实为 4–18。修正：所有数值表回查 `.enet`/coverage CSV/原始 raw；文件扩展名按魔数修；表头按名称归一化但保留原始文件，并在 README 披露。
- **结果可重复性误报**：连续两次运行后两个 `.raw` 哈希不同，日志也不同。根因只是 raw 头 `Date:` 与 log 里的耗时/路径/内存等元数据不同；`Binary:\n` 后的双精度载荷逐字节一致，16 份 CSV/JSON 字节级相同。修正：分别记录 `16 个文件字节级一致` 与 `raw仅Date头不同、maxdiff 0.0`，不把时间戳差当数值回归；测完生成器后要重建清单。
- **过程哈希不等于最终清单哈希**：`reports/advanced-review.md` 记录的 `38734a7b…` 是复核中途（182→183 条过渡）的清单值；最终清单 SHA-256 是 `387242b4…`。过程记录已有“补写结论后重建清单”说明，引用当前值时只认根 `MANIFEST.sha256` 实际值。
- **既存哈希陈旧期望**：`project/sha256.txt` 任务前就对 manifest 与 PCB 两条 FAILED（期望值比实际旧）。没有为了让校验变绿去改；把真实任务前 7 文件哈希另存 `reports/hash-before-after.txt`，报告明确列出两条既存失败。原工程保护的前提是“先测后记”，不是“改期望值”。

### 4.4 4.1.128 中走过的死路（不要再当主路线）

- 直接手改或克隆 `.esch2` 的 `SIM-01/SIM-02` 仿真页、往旧页硬塞器件：只得到空壳或不可运行，最终从交付副本删除；不要把它们留作“以后修”。
- `lib_SimulationModel.create('project', ...)` 返回 undefined，库写绑定路线不通；`sch_Document` 原型没有创建仿真文档的方法；`DMT_EditorControl.openDocument` 在该版本只支持 docType 1/26/3，docType 8（仿真）无入口。
- 官方页必须经项目树菜单“新建仿真 → NGspice → 确认”创建；之后用官方内置仿真器件 API 置件、连线、保存。不要重复尝试 headless 造壳或调用 `eda.sch_SimulationEngine` 的未公开方法。
- CLI 调用时外壳的 `ELECTRON_RUN_AS_NODE=1` 会让 LCEDA-Pro 当普通 Node 程序解析而失败；用 `env -u ELECTRON_RUN_AS_NODE '/Applications/嘉立创EDA(专业版).app/Contents/MacOS/LCEDA-Pro' ...`，不要改全局环境。

## 5. 下次直接套用的检查单

- [ ] 明确对象版本、范围、引擎、模型等级与“通过”的判据；确认不改原工程，记录 7 个基准哈希。
- [ ] 覆盖矩阵来自 `.enet` + contract；每块归属唯一、总数一致、6 个 NC 有理由；不从报告标题或记忆凑。
- [ ] 模型登记区分 A/B/C；原厂件有原始来源与哈希；温度限制写进 deck 与报告；缺失模型不包装成原厂。
- [ ] 9 份 canonical 全部返回码 0 且日志无 Error/Fatal；关键结果含参考点；测量指标写成明确差分表达式。
- [ ] 扁平 EDA 网表由脚本从 canonical 生成并保留；插件手动网表截图/CSV/运行记录齐全且与 canonical 比对。
- [ ] 原生页只用官方入口新建；页面文本含 holder 子电路；`getSimulationNetlistFile` 非空且包含真实块内容；每页关闭重开后再运行并读回、导出 CSV。
- [ ] 页面/插件的显示层不复用为数据源：raw/CSV 的变量名与类型按实际解析，不信单位后缀（B06 的 dB 误标）。
- [ ] 高级扫描脚本打印并保存 seed/inputs；每次 MC 的全部抽样（R6–R9 等）落在 CSV；两次连续运行的确定性文件哈希一致；若不一致先分离元数据。
- [ ] `.op` 多解先检查物理支路（`.nodeset` 初始引导，保留 probe 对照）；`i(L...)` 名称、PULSE 的上升沿、summary 引用的变量不靠猜测。
- [ ] 每个报告数字都能追到 raw/CSV 或独立复算；更新后重跑 validator，处理所有 FAIL 字面断言；不弱化记录。
- [ ] 最终执行顺序：验证器 → 重建 MANIFEST → `shasum -a 256 -c`（183/183）→ 文件集合相等断言 → 独立复核。复核记录写回后再重建一次。
- [ ] 清理只删验证过的临时副本与 `__pycache__`；不删最终 pass 的证据、复现输入、报告引用的异常对照（如 B01_branch_probe.csv）。

## 6. 复现与验证命令

    cd hardware/XIAO-UNIVERSAL-BASE/simulation
    NGSPICE=/opt/homebrew/bin/ngspice ./scripts/run_all.sh
    python3 scripts/build_coverage.py
    python3 scripts/make_eda_netlists.py
    NGSPICE=/opt/homebrew/bin/ngspice python3 scripts/run_eda_raw.py
    NGSPICE=/opt/homebrew/bin/ngspice python3 scripts/run_advanced.py
    python3 scripts/validate_simulation.py
    shasum -a 256 -c MANIFEST.sha256

注意：运行生成器会重写日志/raw 里的时间与路径；`validate_simulation.py` 会重写 `reports/verification.json`，所以复跑后需要重建 MANIFEST 才能回到交付态。`validate_simulation.py` 还会读同级 `../project/` 下的原工程文件核哈希，拷贝验证时必须保留该相对目录。重建清单的写法：

    cd hardware/XIAO-UNIVERSAL-BASE/simulation
    find . -type f ! -name MANIFEST.sha256 ! -path '*/__pycache__/*' -print0 \
      | LC_ALL=C sort -z | xargs -0 shasum -a 256 > /tmp/MANIFEST.new
    mv /tmp/MANIFEST.new MANIFEST.sha256

## 7. 当前证据索引

- [simulation/README.md](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/README.md)、[总报告](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/simulation-report.md)、[原生页报告](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/native-eda-pages.md)
- [覆盖矩阵](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/coverage-matrix.md)、[模型登记](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/model-register.md)、[v4 独立复核](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/independent-review.md)、[EDA 环境验收](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/review-eda.md)
- v5：[瞬态](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/advanced-transient.md)、[容差](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/advanced-tolerance.md)、[可重复性](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/advanced-repeatability.md)、[独立复核](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/reports/advanced-review.md)
- 机器：[run_advanced.py](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/scripts/run_advanced.py)、[validate_simulation.py](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/scripts/validate_simulation.py)、[MANIFEST.sha256](../../../hardware/XIAO-UNIVERSAL-BASE/simulation/MANIFEST.sha256)
- 相关经验：[012 · 原生 PCB 批量改板](012-原生PCB批量改板的旧铜清理与回读闭环.md)（原生页面操作与状态回读）；v4 原生页取证时产生的 `CUA/WebP`、`AX` 缓存与异常读回经验在本条 §4.1。

## 8. 判据与边界（写报告前先读）

- **通过的是工程检查，不是产品合格**：覆盖、运行、清单、复核通过 ≠ 模型精度合格；V1/R1 是 ERC 辅助，不代表真实负载。
- **三条自设假设**：100 mV 压降线、EN 1.0 V（U6 模型门限）、BATT 6 V / CSPH 3.7±0.3 V 或 4.2±0.3 V 都是筛查线；不能写成设计规格或合格判据。
- **B01b 仍是风险项**：准静态 1 A → 6.992712 V、5 A → 7.514656 V；D1 是 C 级紧凑模型，不含热。B01b 瞬态只到 D1 支路；自设 T8H20 不是 IEC 61000-4-5，无 TVS 对照只做基线、未做网格。
- **数字范围**：B01 总压降 64 点角点最大 138.986 mV；300 MC 中 20 个 >100 mV；B01b 角点最大 7.814650 V、MC 300/300 >6 V；B03 EN 最小 2.722273 V；热插拔 35/36 >6 V；浪涌 30/42 >6 V。它们是有限参数网格/假设分布的观测值，不是“全局最坏”或“失效概率”。
- **未覆盖**：纹波、效率、环路稳定、限流、温度、PTC 跳闸、ESD/EMI、USB/I²C 协议、MCU 固件、PCB 寄生、重复脉冲和热；原厂 D3 模型也只跑 27 °C 静态，未做 TLP/ESD。

## 9. 清理与复用状态

- 最终 `simulation/` 的清单是 183 条（另含 `MANIFEST.sha256` 本身）；实际文件集合除 `__pycache__` 外与清单相等，`shasum -a 256 -c` 为 183/183。
- 2026-12-22 的清理删除了 `simulation/scripts/__pycache__/` 2 个字节码与 `/private/tmp` 中 457 个本次仿真的临时副本/预检/复核条目（431 个文件 + 26 个目录，约 1.91 GiB）；`/private/tmp/xiao_v11_ngspice_install.log` 因 `simulation/README.md` 引用而保留。临时目录不是交付物，下一次可重复清理；不要删清单内任何证据或 `B01_branch_probe.csv` 这个显式失败对照。
- **已固化到**：本文件、`docs/workflow/practices/README.md` 索引、`docs/index.md` 的仿真入口、`CHANGELOG.md`；机器断言在 `simulation/scripts/validate_simulation.py`，可复算输出在 `simulation/advanced/results/`；`easyeda-pro-design/references/native-simulation.md`（原生 NGspice 页创建、holder 嵌入、生命周期验收与结果复核边界）及 `references/official-extensions.md` §五 挂接。