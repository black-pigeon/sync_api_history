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
├── fix-codex
└── README.md
```

## VS Code Codex 界面不刷新时一键恢复

`fix-codex` 用于恢复卡在加载、页面空白或内容不再刷新的 VS Code
Codex 面板。它适用于 Linux 版 VS Code，依赖 Bash、`flock`、`pgrep`/`pkill`、
`setsid` 以及可用的 `code` 命令。

### 直接运行

先保存正在编辑的文件，在仓库目录执行：

```bash
./fix-codex
```

脚本会完整退出 VS Code，将 `~/.config/Code/Service Worker` 原子改名为
带时间戳的备份，然后重新启动 VS Code。即使从 VS Code 集成终端执行，
恢复任务也会脱离终端继续运行。它不会修改 Codex 登录态、会话数据库、
VS Code 设置或工作区文件。执行日志保存在 `~/.cache/fix-codex/`。

如果想在任意目录直接输入 `fix-codex`，可安装到当前用户的命令目录：

```bash
install -Dm755 ./fix-codex ~/.local/bin/fix-codex
fix-codex
```

如果 `~/.local/bin` 不在 `PATH` 中，请重新登录系统，或将它加入 shell 的
`PATH`。

### 可用选项

```text
--dry-run      只显示将要执行的操作
--deep         额外重建 Cache、CachedData 和 GPUCache
--no-restart   修复完成后不重新启动 VS Code
-h, --help     显示帮助
```

如果默认恢复仍无效，可以再执行深度缓存恢复：

```bash
fix-codex --deep
```

深度模式还会备份并重建 `Cache`、`CachedData` 和 `GPUCache`，但仍不碰
Codex 认证和历史。可先用 `fix-codex --dry-run` 预览操作。

### 备份和回滚

脚本不会删除旧缓存，而是在原目录旁边生成类似下面的备份：

```text
Service Worker.bak-fix-codex-YYYYMMDD-HHMMSS
```

如需回滚，请先完全退出 VS Code，移走新生成的 `Service Worker`，再将所需备份
改回 `Service Worker`。深度模式的其他缓存目录也采用相同命名方式。

> 说明：这是本地 UI/缓存恢复工具，不会重装 Codex 扩展，也不会修复账号认证、
> API 配置或网络故障。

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
