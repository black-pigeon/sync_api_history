# Codex Shared History Sync

这个小工具用于解决 cc-switch 在多个 Codex API key/provider 之间切换时，VS Code Codex 插件的历史会话跟着 provider 分桶，导致切换后看不到之前会话的问题。

历史迁移的核心思路是把旧会话统一到同一个 provider 桶，同时让当前 cc-switch 成为
Live 配置的唯一管理者：

- 默认不修改 `~/.codex/config.toml`，避免与 cc-switch 的代理接管竞争
- 保留 Codex 官方维护的 `~/.codex/auth.json`，避免破坏 ChatGPT 登录态
- 将已有 Codex 会话数据库和 session JSONL 的 `model_provider` 统一为 cc-switch 当前接管的 provider
- 打开 cc-switch 里已有的共享历史相关开关

这样 cc-switch 内部可以继续切换不同 API key 或不同服务商，但 VS Code Codex 插件会一直使用同一个历史会话桶。

## 文件

```text
/home/wcc/vm_box/codex_sync/
├── codex_shared_history.py
└── README.md
```

## 依赖

需要 Python 3 和 `toml` 模块。

Ubuntu/Debian:

```bash
sudo apt install python3 python3-toml
```

或者用 pip:

```bash
python3 -m pip install --user toml
```

## 查看当前状态

```bash
python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py status
```

重点看这些字段：

- `codex_model_provider` 应与 cc-switch 当前接管的 provider 一致
- `thread_provider_counts` 应保持在 cc-switch 已统一的 provider 桶
- `cc_switch_settings.unifyCodexSessionHistory` 应该是 `true`
- `cc_switch_settings.preserveCodexOfficialAuthOnSwitch` 应该是 `true`

## 预演修改

不会写入文件，只显示会改什么：

```bash
python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py apply --dry-run
```

## 一次性应用

```bash
python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py apply
```

执行后会自动备份这些文件：

- `~/.cc-switch/settings.json`
- `~/.codex/state_5.sqlite`

只有显式传入 `--manage-config` 时才会额外备份并修改 `~/.codex/config.toml`。

默认不会读取后再覆盖 `~/.codex/auth.json`。如果明确只使用 API Key、并且确实需要
用稳定 key 替换认证文件，可以一次性执行：

```bash
python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py apply --manage-auth
```

不要在需要 ChatGPT 登录的 VS Code Codex 插件上使用 `--manage-auth`。

同样，默认不会修改 cc-switch 正在接管的 `~/.codex/config.toml`。旧环境只有在
cc-switch 完全退出时才可显式使用 `--manage-config`；当前版本通常不需要此选项。

备份目录在：

```text
~/.cc-switch/backups/codex_shared_history_YYYYMMDD_HHMMSS/
```

## 不要作为后台服务运行

当前 cc-switch 已内置共享历史和官方认证保护。不要再启用旧的
`cc-switch-codex-unifier.service`：它与 cc-switch 同时写入 `config.toml` 时会形成配置
竞争，可能导致 VS Code Codex 插件停在启动 Logo。

如果旧服务曾经安装过，请保持禁用：

```bash
systemctl --user disable --now cc-switch-codex-unifier.service
```

本脚本现在只用于一次性迁移、预演和状态检查。`install-systemd` 命令会拒绝安装旧
watcher，避免以后误操作重新引入冲突。

## 迁移到其他电脑

完整、经过本机验证的跨电脑迁移流程见：

[MIGRATION.md](MIGRATION.md)

概要：完整退出 VS Code/cc-switch，使用 SQLite `.backup` 导出两个数据库，迁移
`sessions`、`archived_sessions` 和 cc-switch 数据；在目标机器先让 cc-switch 接管
Live 配置，再执行 `apply --dry-run` 和一次性 `apply` 对齐历史 provider。不要复制
`auth.json`、`config.toml` 或安装 systemd watcher。

## 重要说明

这个工具统一的是本机 Codex 历史的 provider 桶，不会同步不同电脑之间的会话内容。换电脑后如果想带上旧会话，还需要迁移 `~/.codex/sessions` 和 `~/.codex/state_5.sqlite`。

它也不会替代 cc-switch 的路由逻辑。真正请求哪个 API key，仍然由 cc-switch 当前选择的 provider 或自动故障转移逻辑决定。
