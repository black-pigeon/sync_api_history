# Codex Shared History Sync

用于修复 cc-switch 切换 API key/provider 后，VS Code Codex 历史会话消失或只能看到
一部分的问题。

历史会话必须使用 `config.toml` 中真实存在的 provider，才能同时做到“列表可见”和
“点击可打开”。当前机器的统一 provider 是：

| 用途 | 当前值 | 管理者 |
| --- | --- | --- |
| API 请求路由 | `custom` | cc-switch / `~/.codex/config.toml` |
| Codex 历史会话 | `custom` | 本工具跟随当前路由 provider |

工具只统一 `~/.codex/state_5.sqlite` 和 session JSONL 中的历史 provider，并确保
cc-switch 的共享历史开关开启。默认不修改 `auth.json` 和 `config.toml`。

## 快速修复

以下命令均在普通用户的终端中运行，不要使用 `sudo`。

### 1. 安装依赖

Ubuntu/Debian：

```bash
sudo apt install python3 python3-toml sqlite3
```

也可以只安装 Python 模块：

```bash
python3 -m pip install --user toml
```

### 2. 查看现状

```bash
cd /home/wcc/vm_box/codex_sync
python3 codex_shared_history.py status
```

`stable_provider` 必须等于 `routing_provider`，并且该名称必须出现在
`config.toml` 的 `model_providers` 中。当前机器正确值均为 `custom`。

### 3. 预演迁移

```bash
python3 codex_shared_history.py apply \
  --dry-run
```

预演只报告将要修改的线程和 session 数量。正常情况下应该同时显示：

```text
Codex config.toml: unchanged
Codex auth.json: skipped (official auth preserved)
```

### 4. 正式迁移

建议先保存工作；如果方便，使用系统终端运行并暂时退出 VS Code：

```bash
python3 codex_shared_history.py apply
```

工具会先创建 SQLite 一致性备份和 session provider 回滚清单，再进行迁移。备份位于：

```text
~/.cc-switch/backups/codex_shared_history_YYYYMMDD_HHMMSS/
```

### 5. 安装后台同步服务

```bash
python3 codex_shared_history.py install-systemd
```

该命令会安装、启用并立即重启（确保已运行进程载入最新版脚本）：

```text
cc-switch-codex-unifier.service
```

watcher 每 10 秒检查数据库、每 60 秒扫描 session 文件，并每 60 秒记录一次 VS Code、
全局 Codex CLI、Codex 扩展和扩展内置 Codex CLI 的版本。发现扩展升级或同版本重装后，
它会自动重新校验并修补 `modelProviders=null` 回归；补丁落盘后需要下一次 VS Code
启动或 `Developer: Reload Window` 才会加载。它不会主动关闭或重启 VS Code，也不会写入
`auth.json` 或 `config.toml`，可以与 cc-switch 同时运行。

### 6. 验证结果

```bash
systemctl --user is-enabled cc-switch-codex-unifier.service
systemctl --user is-active cc-switch-codex-unifier.service
python3 codex_shared_history.py status
sqlite3 ~/.codex/state_5.sqlite 'pragma integrity_check;'
```

正确结果应满足：

- systemd 服务分别显示 `enabled` 和 `active`；
- `stable_provider`、`routing_provider` 和 `codex_model_provider` 都是 `custom`；
- `thread_provider_counts` 和 `session_provider_counts` 只包含 `custom`；
- `detected_versions` 与 `last_seen_versions` 一致，`extension_patch_status` 为
  `applied`、`already-applied` 或 `not-needed`；
- SQLite 完整性检查返回 `ok`。

如果数据已经统一但侧栏没有立即刷新，请在 VS Code 中执行
`Developer: Reload Window`。

如果刷新后仍完全没有历史，而 `status` 已显示全部为 `custom`，检查并修补当前扩展的
`modelProviders=null` 兼容问题：

```bash
./fix-codex --history --dry-run
./fix-codex --history
```

这里必须带 `--history`。普通 `./fix-codex` 只重建 Webview 缓存，不会修改扩展发出的
历史查询参数。也可以手动执行 `patch-extension` 后再运行普通 `./fix-codex`。

Codex 扩展 `26.707.91948`/`26.715.31925` 搭配相应 app-server 时，多个历史列表请求会发送
`modelProviders: null`。实测当前 app-server 会将它解释成“不允许任何 provider”，导致
历史接口返回 0 条；改成空数组（不限制 provider）后，同一接口立即返回历史。
`sourceKinds` 取空数组、`null` 或省略均不影响这批历史。补丁命令会严格校验文件签名并
先创建备份。新版 watcher 会在扩展更新后自动重新应用；如果当时 VS Code 已在运行，
只需执行一次 `Developer: Reload Window` 加载落盘后的补丁。

## 日常管理

查看服务状态：

```bash
systemctl --user status cc-switch-codex-unifier.service
```

查看近期日志：

```bash
journalctl --user -u cc-switch-codex-unifier.service -n 100 --no-pager
tail -100 ~/.cc-switch/logs/codex_shared_history.log
```

重启服务：

```bash
systemctl --user restart cc-switch-codex-unifier.service
```

停止或重新启用服务：

```bash
systemctl --user disable --now cc-switch-codex-unifier.service
python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py \
  install-systemd
```

Codex/VS Code 扩展升级后如果历史再次消失，先运行 `status`。watcher 会自动记录版本变化
并修补新扩展；`extension_patch_error` 非空表示新版本代码结构已变化，需要更新本工具，
此时不会冒险修改未知代码。历史 provider 必须是
`config.toml` 中存在的 provider；写成未定义的 `OpenAI` 虽然可能显示列表，但会导致
点击会话时报 `Model provider 'OpenAI' not found`。

## VS Code Codex 界面卡住时

如果数据库已经正确，但 Codex 面板卡在 Logo、空白或停止刷新，可以使用独立的缓存
恢复脚本：

```bash
cd /home/wcc/vm_box/codex_sync
./fix-codex --dry-run
./fix-codex
```

脚本会退出 VS Code，将 `~/.config/Code/Service Worker` 改名备份，然后重新启动
VS Code。它不会修改认证、会话数据库、设置或工作区文件。

默认恢复无效时可使用深度模式：

```bash
./fix-codex --deep
```

如果会话数据库正常但历史列表仍为空，使用：

```bash
./fix-codex --history --dry-run
./fix-codex --history
```

`--history` 会先调用 `patch-extension`，然后重建 Service Worker 并重启 VS Code。

在任意目录使用：

```bash
install -Dm755 ./fix-codex ~/.local/bin/fix-codex
fix-codex
```

单独安装到 `~/.local/bin` 的脚本可以做普通缓存恢复；`--history` 需要旁边的
`codex_shared_history.py`，请从本仓库目录运行。

可用选项：

```text
--dry-run      只显示将要执行的操作
--deep         额外重建 Cache、CachedData 和 GPUCache
--history      修补 modelProviders=null 历史为空回归
--no-restart   修复后不重新启动 VS Code
```

缓存备份名称类似：

```text
Service Worker.bak-fix-codex-YYYYMMDD-HHMMSS
```

## 故障复盘：2026-07-17

本次故障分为两个阶段：

1. 历史数据实际存在（当时数据库有 308 条线程、310 个 session），但 VS Code 列表为空。
   直接调用 app-server 0.144.5 验证发现，扩展发送 `modelProviders: null` 时返回 0 条，
   改为 `modelProviders: []` 后立即返回历史。`sourceKinds` 不是这次故障的决定因素。
2. 中间曾把历史 provider 统一成 `OpenAI`，列表因此出现，但点击会话时报
   `Model provider 'OpenAI' not found`。原因是本机 `config.toml` 只配置了 `custom`；
   会话 provider 不仅用于列表分组，也会在打开会话时被校验。

最终正确组合是：

| 项目 | 正确值 |
| --- | --- |
| `config.toml` 当前 provider | `custom` |
| 数据库和 session 的 `model_provider` | `custom` |
| watcher 参数 | `--target-provider custom` |
| 扩展历史查询 | `modelProviders: []` |

结论：扩展补丁负责取消错误的列表过滤；同步工具负责将所有会话统一到当前真实配置的
provider。不要为了让列表出现而写入一个 `config.toml` 中不存在的 provider。

以后遇到相同现象，按以下顺序恢复：

```bash
cd /home/wcc/vm_box/codex_sync
python3 codex_shared_history.py status
python3 codex_shared_history.py apply --dry-run
python3 codex_shared_history.py apply
python3 codex_shared_history.py install-systemd
./fix-codex --history
```

其中 `status` 的 `stable_provider`、`routing_provider`、`codex_model_provider` 以及两项
provider 统计应该一致。工具现在会拒绝未配置的目标 provider，防止再次产生“能看到但
打不开”的会话。

## 安全边界

- 正常使用只需要 `status`、`apply` 和 `install-systemd`。三者默认读取当前
  `config.toml` 的 `model_provider`，不要手工填写未配置的 provider。
- 只有在数据状态正常但扩展返回空列表时才需要 `patch-extension`/`fix-codex --history`。
- 不要在需要 ChatGPT 登录的 Codex 插件上使用 `--manage-auth`。
- `--manage-config` 是旧环境兼容选项，当前 cc-switch 环境通常不应使用。
- 不要复制其他电脑的 `auth.json` 或 `config.toml` 覆盖本机文件。
- watcher 遇到长度不同且最近 5 分钟仍在写入的 provider 名称时会延后修改 session
  文件；文件停止写入后会自动完成迁移，既避免替换活动 JSONL，也不会永久留下无法打开的
  旧 provider 会话。

## 备份与回滚

每次正式 `apply` 会备份：

- `~/.cc-switch/settings.json`；
- `~/.codex/state_5.sqlite`（使用 SQLite backup API）；
- `session_providers.json`，记录每个被修改 session 的原始 provider。

`patch-extension` 会在原 JS 文件旁创建：

```text
*.bak-codex-history-YYYYMMDD_HHMMSS
```

回滚前必须完整退出 VS Code，并先停止 watcher。不要在 Codex 正在写数据库时直接覆盖
`state_5.sqlite`。完整恢复和跨电脑迁移流程见 [MIGRATION.md](MIGRATION.md)。

## 项目文件

```text
codex_sync/
├── codex_shared_history.py       # 迁移、状态检查和 watcher
├── fix-codex                     # VS Code Webview 缓存恢复
├── test_codex_shared_history.py  # session 安全改写测试
├── README.md
└── MIGRATION.md                  # 跨电脑迁移和恢复
```

运行测试：

```bash
cd /home/wcc/vm_box/codex_sync
python3 -B -m unittest -v test_codex_shared_history.py
```

## 作用范围

本工具统一的是当前电脑上的 Codex 历史桶，不会通过网络同步两台电脑的会话文件，也不
替代 cc-switch 的 API 路由或故障转移。跨电脑同步仍需迁移 `sessions`、
`archived_sessions` 和 `state_5.sqlite`，具体按 [MIGRATION.md](MIGRATION.md) 操作。
