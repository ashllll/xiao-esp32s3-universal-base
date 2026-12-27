# 009 · easyeda-agent 技能装进项目目录：skill sync 忽略 EASYEDA_SKILLS_DIR 写全局

- **症状**：本机已装 `easyeda` CLI v1.27.0 + daemon（60832）+ LCEDA 扩展 EDA Agent Connector v1.27.0，但 CLI 提示 skill 尚未同步；在项目目录设置 `EASYEDA_SKILLS_DIR=<repo>/.agents/skills` 跑 `easyeda skill sync --create-missing --client agents` 后，技能仍落到全局 `~/.agents/skills/easyeda-agent`，项目内没有。
- **根因**：`skill sync` 按客户端全局目录解析并忽略环境变量覆盖；而 OpenCode 会自动发现项目内 `.agents/skills/<name>/SKILL.md`（向上探测），项目级技能必须放在仓库目录里。
- **解法**：
  1. 先 `easyeda health` / `easyeda daemon status` 确认 daemon 与窗口连接，并确认 CLI、daemon、连接器三者版本一致（本次均 1.27.0）。
  2. 跑 `easyeda skill sync --create-missing --client agents` 物化技能（落到全局），把 `~/.agents/skills/easyeda-agent` 复制到 `<repo>/.agents/skills/easyeda-agent`，再删除全局那份，避免两份并存。
  3. 让 OpenCode 自动发现项目技能，用 `easyeda skill status` 确认显示 `Active: 1.27.0 (repository)`。
  4. `.agents/` 约 3.1MB 默认未跟踪，是否入库由用户决定；先看 `.gitignore`/`git status`。
  5. daemon 重启/握手被拒按 004 条目（Origin 白名单）；所有 easyeda 命令串行执行（见 006 条目）。
- **验证**：`easyeda skill status` 显示 `Active: 1.27.0 (repository)`；OpenCode 能加载 easyeda-agent 技能；`easyeda health` 窗口非空且指向目标工程/文档；jiaolong 会话只做只读验证，未执行 EDA 写操作。
- **已固化到**：jiaolong 的 `CHANGELOG.md`（技能落点与版本记录）、项目内 `.agents/skills/easyeda-agent/`；本条 practices。
- **首次/复发**：2026-12-20，1 次；凡 CLI 自带 `skill sync` 的工具先确认落点是全局还是项目，别只看命令成功。
