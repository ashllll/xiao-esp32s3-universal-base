<!-- deep-ptc:project-cards v1 next=R1,F1,Q1,T25 -->
# Project cards

> Maintained by Deep PTC in DeepSeek Harness: edit in a Deep PTC conversation, view 特点卡片 / Project cards.
> User-approved settings guide this project. Features and requirements are records that can be checked and corrected.

## Completed tasks / 已完成任务
<!-- card id=tasks kind=tasks rev=24 updated=2026-12-23T03:01:13.590Z -->

- **T1** [done] 盘点这个项目当前的整体进度、各位协作者/分支的进展与正在做的工作，给用户一份现状说明。 — 只读盘点完成：主线为未提交的 v9 纯硬件设计（软件/制造 72/72，未打样），7 个 Orca 会话中仅充放电电源拓扑核查仍 working；发现根文档与经验库 008 过期。 (12/20)
- **T2** [done] 参考立创 EDA 开源广场中真实 ESP32 工程的画法与电路做法，完全重构本项目的原理图，让功能分区、供电与信号路径、 — v9 原理图已按 8 个功能区重构并保存重开验证；网表逐脚不变，实际渲染图与独立复核均通过。 (12/20)
- **T3** [done] 扩大立创开源广场调研范围：在上一轮的 3 个指定项目 + 10 个补充样本基础上，继续检索并审阅更多有针性的 ESP32 — v3 只读调研评估完成：新增 30 个已复核样本，交付六维度优化评估、10 项排序建议；未改原理图或工程。 (12/20)
- **T4** [done] 按 v3 评估报告 §5 的 O1–O9 逐项实施优化：区号读序、图例层级与线型说明、图签 Description、供电 — v9 原理图优化与验证完成：44/33/142/4NC 保持一致，最终 O6.png 与 v4-final.epro2 已冻结并经独立 DeepSeek 复核 PASS；O7/O9 限制与紧凑布局豁免已如实披露。 (12/20)
- **T5** [done] 读取 https://x509p6c8to.feishu.cn/docx/O9rNdezCPo3pZFxCap0cxIz — 文档可用点清单与优化建议已交付（卡片），全部为建议、未落地改码 (12/20)
- **T6** [done] 重做 v9 原理图连线与摆位：把同一功能区内能直接相连的外围器件（上下拉、滤波/去耦、阻容、保护与接口回路等）用连续导线 — v9 A4 四功能区原理图重做完成：44/33/142/4NC 不变，check/DRC/bridge 通过，规则 0 ERROR/0 WARN，DeepSeek QA PASS。 (12/21)
- **T7** [done] 收口 XIAO-BASE-V11 四层 PCB 全部剩余待办（消除自由 T 型分叉、>3mm 长斜线、>1mm 换层回流 — 完成 XIAO v11 四层 PCB 全部剩余布线收口、工程与制造产物同步、四层布线展示及 easyeda-pro-design + lceda-layout-skill 双技能全量验收。 (12/22)
- **T8** [done] 核对并汇总本次所有修改（含原理图/工程/文档/证据/规则），形成完整总结。 (12/22)
- **T9** [done] 基于 easyeda-pro-design 与 lceda-layout-skill 修复 v11 四层 PCB 全部剩 — RT-34 孤立短线 4→0，BB_SW1/SW2 铺设 5.79 mm² 紧凑铜皮，RT-26 碎段 58→16（-72.4%），L-18 回流地孔 60/64（93.75%），冷重开原生 ERC/DRC=0、Gerber 门禁通过、cam_mask_check 阻焊桥量测与主目录/文档同步全部完成。 (12/22)
- **T10** [done] 排查剩余问题、全面同步 v11 核心文档并归档最终 EDA 工程包 — 已完成全仓剩余问题盘点、全部 8 份核心现行文档同步更新，并按既有版本归档规范生成且校验 hardware/XIAO_UNIVERSAL_BASE_V11.epro2 与 hardware/XIAO_UNIVERSAL_BASE_V11.zip。 (12/22)
- **T11** [done] 归档 v11 投板决策与 EP 散热/盘中孔评估结论 — 已将 v11 维持现状直接投板决策及 EP 散热/盘中孔热评估结论同步归档至 6 份仓库核心文档与 Mnemon 项目文档（84f58774），未改板。 (12/22)
- **T12** [done] 对 XIAO 通用扩展底板 v11 的全部电路逐块进行 NGspice 仿真，不遗漏功能块。 — v11 逐块 NGspice 仿真与 9 个官方原生仿真页已交付；独立复核 PASS，最终 MANIFEST 152/152 与自检 302/302 通过。 (12/22)
- **T13** [done] 把上一轮建议的第 1 项（B01b TVS 热插拔/浪涌瞬态）与第 5 项（现有模型的容差/最坏情况扫描）合并做完，不扩 — v5 高级专项（B01b TVS 热插拔/浪涌 + B01/B01b/B03 容差/最坏情况）已交付；三轮独立复核 PASS，validator 333/333、MANIFEST 183/183、1539 次 ngspice-47 运行无失败。 (12/22)
- **T14** [done] 产出一份项目内可检索的仿真经验文档，并接入现有文档索引与变更记录。 — 已交付 v11 NGspice 全流程经验文档（013）并登记双索引、更新 CHANGELOG；清理 2 个 pyc 与 457 条临时仿真产物，最终 183 个通过证据完整保留；独立复核三轮 PASS。 (12/22)
- **T15** [done] 从头到尾梳理本项目所有改版/图纸的演变历史，按时间轴总结，说明为完成当前最终版式每一步做了什么 — 已按时间轴梳理 v4→v11 全部改版历史，只述事实不提建议 (12/22)
- **T16** [done] 补齐 XIAO 通用扩展底板 v11 PCB 缺失的 3D 模型 — 已完成 XIAO 通用扩展底板 v11 PCB 全板 61/61 器件 3D 模型补齐与解析修复、STEP 导出与多视角目视校验、冷重开 ERC=0/DRC=0 验收及 V11.epro2/.zip 归档同步。 (12/22)
- **T17** [done] 在项目已有时间线基础上做详尽梳理：逐版本、逐事件列出具体做了什么（含日期、器件/网络变化、验证结果），并用 archif — v3→v11 改版史详尽梳理 + 时间轴流程图 HTML 交付 (12/22)
- **T18** [done] 盘点立创 EDA（EasyEDA Pro）环境中，DSH 当前可以通过本地服务或插件调用的全部能力，并给出入口与在线状态 — 已盘点立创 EDA 相关的 DSH 服务插件与当前可用状态。 (12/23)
- **T19** [done] 接通立创 EDA 的两条调用通道（easyeda-agent-dsh MCP 与 Run API Gateway），让 — 两条立创 EDA 通道均已接通并在 DSH 中完成只读工具验收。 (12/23)
- **T20** [done] 扫描立创 EDA 中全部已安装扩展，识别哪些可以通过本地服务/接口接入 DSH，并把所有可接入的扩展接通、完成只读实测。 — 已扫描全部已安装 EDA 扩展；共 2 个且均已接通并实测通过，没有发现第三个可接入扩展。 (12/23)
- **T21** [done] 重新核对 EasyEDA“已安装”扩展列表，提供当前界面截图，并查明为何与用户记忆中的数量不一致。 — 已提供 09:01 实时截图并核对数据库，当前已安装页确实只有两项。 (12/23)
- **T22** [done] 扫描立创 EDA 扩展广场中的插件，梳理哪些能协助整个 PCB 绘制流程，并按设计阶段给出可执行推荐。 — 已查明原因并恢复昨晚的 7 个扩展；已按 PCB 各阶段整理可协助全流程的插件推荐。 (12/23)
- **T23** [done] 对每条候选经验先对照本机现有 skill 去重：已有覆盖的不重复添加，真正缺失且可泛化的才写入 easyeda-pro- — 总结文档全量审阅并反哺三个本机 skill，完成三轮审核 (12/23)
- **T24** [done] 把 lceda-layout-skill（上游 staystrongluo-eng/lceda-layout-skill — 创建三个个人 GitHub 仓库并推送已审核的 skill 改动 (12/23)
