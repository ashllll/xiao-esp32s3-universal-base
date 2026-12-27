# 004 · easyeda-agent 连接器连不上 daemon：先查 Origin 白名单

- **症状**：`easyeda health` 一直 `windows: []`；连接器 .eext 已导入、扩展显示「已启用」、配置里「允许外部交互」已勾选、工程已打开，但 LCEDA 进程对 60832 端口**零 TCP 连接**；GUI 扩展面板在无障碍树里读不到状态，容易误判为"没启用"。
- **根因**：daemon 的 WebSocket 握手有 Origin 白名单（默认只认 `lceda.cn`/`easyeda.com` 系 host，见 `internal/daemon/connect.go` 的 `defaultConnectorOrigins`）。某些 EDA 实例（本地/半离线模式）发出的 Origin 是 `client`，不在白名单 → 每次握手被静默拒绝，连接器只反复退避重试，界面上看不出任何错误。
- **解法**：
  1. 先看 daemon 日志找铁证：`connector accept failed ... Origin "client" is not authorized ... EASYEDA_CONNECTOR_ORIGINS`（daemon 由 `nohup easyeda daemon start` 启动时看其输出重定向文件；GUI 自动拉起时找 daemon 进程 stdout）；
  2. 带环境变量重启 daemon：`EASYEDA_CONNECTOR_ORIGINS="client,https://client" easyeda daemon start`（值取自日志里的 origin）；
  3. 连接器会自动重连（指数退避、永不放弃），约 10–30 秒后 `health` 出现窗口注册。
- **验证**：`easyeda health` 的 `windows` 非空，含 projectUuid/documentUuid；跑一条只读动作（如 `pcb 3d models`）返回 ok。
- **排查顺序备忘**（本次烧了很多轮才定位，按此顺序可省时间）：daemon 在听（lsof 60832）→ 连接器已装已启用（扩展列表）→ **daemon 日志有无 accept failed**（根因常在这）→ 才轮到 GUI/重启折腾。GUI 里读不到的东西用 `easyeda debug exec` 走 JS API，别跟 Electron 面板较劲。
- **已固化到**：根 `CHANGELOG.md` v9 修复条目（记录 daemon 需带该环境变量）；本条 practices。
- **首次/复发**：2026-12-20，1 次；任何"连接器装好却连不上"的场景先查这里。