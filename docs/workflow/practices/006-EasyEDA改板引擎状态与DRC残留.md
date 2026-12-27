# 006 · EasyEDA 自动化改板：引擎状态过期、并行命令与 DRC 残留排查

- **症状**：`easyeda pcb` 写命令返回 ok，但紧接着 `drc`/`layout-lint` 结果自相矛盾或提示 `staleRisk`；easyeda 命令并行跑偶发 daemon 只读守卫瞬时失败；DRC 只剩少数 Clearance Error，反复挪过孔仍清不掉（U2p6 附近连改多轮）；playbook 里 `modify`/`silk-set` 返回 `attempted: false` 且未写入。
- **根因**：
  1. `pcb.line.create` 等变异后引擎状态未重载，后续 DRC/lint 读的是旧状态；并行 CLI 调用触发 daemon 只读守卫瞬时拒绝。
  2. DRC 报错里的 obj 是内部 ID，不能直接按名字对上 track/via；定位几何冲突必须同时把**无网络焊盘**（`net=""`）算进去——U2p6 的过孔/走线正是压到 U2 pad 5（无网络）才反复不收敛。
  3. GND 铺铜覆盖全板，先铺铜再 `route-short` 会制造大量 Clearance Error；autoroute 忽略 GND 后，被走线围住的孤立 GND 焊盘要靠过孔+短走线连到底层地，而 `rip-up --net GND` 只能整网清除、不能只删单个过孔/走线。
  4. playbook 用了 primitiveId 前缀而非回读的完整 18 位 ID，身份断言失败（`attempted:false`，完全未写入）。
- **解法**：
  1. 任何写操作后走 `save` → `doc reload`（必要时 `doc open` + `doc reload`）→ 重新 `dump`/读 DRC；不信任 mutate 同事务里的 DRC/lint 结果。
  2. easyeda 命令一律串行执行，批量脚本加短暂 sleep 再回读；丝印/器件 ID 用回读的完整 `primitiveId`。
  3. 布局阶段旧走线先 `rip-up`，用 `layout-lint` 核对 0 short / 0 overlap / 0 off-board / 0 tight；布线顺序为 先信号（autoroute 可 `--ignore-net GND`）→ 铺 GND → 逐一补连孤立 GND 焊盘；找过孔位置用带铜 `dump` 检查所有 track/via/pad（含无网络 pad）的距离，必要时整网 rip-up 后重来，不要只挪单个。
  4. 残余 DRC 逐条 dump 几何定位；像 0.23 mil Hole-to-Hole、dist=0 Track-to-Via 这类疑似 autoroute 自交的微残差，如实报告为“未清零项”，不宣称 DRC passed。
- **验证**：最终 `Connection Error 0`；`layout-lint` 0 short / 0 overlap / 0 off-board / 0 tight / 0 silk-over-pad；文字-器件/文字-文字冲突扫描 0；DRC 仅剩 3 条 Clearance（2 条 Track-to-Via dist=0，1 条 Hole-to-Hole 0.23 mil），未清零项如实报告。布局重构与审计门禁分别经 grunt 独立复核；审计脚本 15 个单测（含 40 轮随机属性测试）通过，提交 `fbb8e09`（布线改动与残留 DRC 未打板/真机验证）。
- **已固化到**：vodyanoy 的 `scripts/pcb_layout_audit.py` + `tests/test_pcb_layout_audit.py`（活板门禁与阈值，单测内属性式覆盖几何判定）、vodyanoy `CHANGELOG.md`；本条 practices；`lceda-layout-skill/references/cli_workflow.md` §2.1（写后 save→doc reload 读回、CLI 串行、先信号后铺 GND、完整 primitiveId 与微残差如实列未清零）。
- **首次/复发**：2026-12-20，vodyanoy 会话内 `staleRisk` 与 GND 过孔冲突各复发多轮；任何用 easyeda CLI 改板的场景先套此流程。
