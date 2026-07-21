# cc-switch 与 Codex 历史跨电脑迁移手册

本文记录这台机器已经验证成功的组合方式。目标是：

- cc-switch 负责 Codex Live 配置、代理路由和 provider 切换；
- `codex_shared_history.py` 对齐历史 provider，并由安全 watcher 持续修正新会话；
- VS Code Codex 能看到迁移前的历史会话；
- 不让多个程序同时改写 `~/.codex/config.toml` 或 `~/.codex/auth.json`。

## 1. 已验证的最终状态

| 项目 | 正确状态 |
| --- | --- |
| cc-switch 本地代理 | `127.0.0.1:15721` |
| cc-switch Codex 代理接管 | 已开启 |
| `unifyCodexSessionHistory` | `true` |
| `preserveCodexOfficialAuthOnSwitch` | `true` |
| 当前 Live provider | 由 cc-switch 管理；本机为 `custom` |
| `cc-switch-codex-unifier.service` | `enabled` 且 `active` |
| `codex_shared_history.py apply` | 默认不修改 `config.toml` 和 `auth.json` |
| 历史 provider | 当前已配置的 Live provider；本机为 `custom` |

本机恢复时验证到 296 条数据库线程和 298 个 session 文件。数字在其他机器上可以不同，
但迁移前后的数量应该一致。

## 2. 谁负责写哪些文件

必须保持单一写入者：

| 路径/数据 | 负责方 |
| --- | --- |
| `~/.codex/config.toml` Live provider/代理 | cc-switch |
| `~/.codex/auth.json` | Codex 登录流程及 cc-switch 官方认证保护 |
| `~/.codex/state_5.sqlite` 历史 provider | 本工具及其安全 watcher |
| `~/.codex/sessions/**/*.jsonl` session provider | 本工具及其安全 watcher |

安装当前安全 watcher：

```bash
python3 ~/vm_box/codex_sync/codex_shared_history.py install-systemd
```

不要在正常迁移中使用：

```text
--manage-auth
--manage-config
```

当前 watcher 不修改 `config.toml`/`auth.json`，不会与 cc-switch 抢写配置。它还会记录
VS Code、Codex CLI、Codex 扩展及扩展内置 CLI 的版本；扩展升级或同版本重装覆盖补丁后，
会自动重新校验和修补历史查询。已运行的 VS Code 需要在方便时执行一次
`Developer: Reload Window` 才会加载新文件。

## 3. 迁移内容与安全边界

### 必须迁移

- `~/.cc-switch/cc-switch.db`：provider、代理及 cc-switch 数据；
- `~/.cc-switch/settings.json`：cc-switch 设置；
- `~/.codex/sessions/`；
- `~/.codex/archived_sessions/`；
- `~/.codex/state_5.sqlite` 的一致性备份；
- `codex_sync/` 目录。

### 建议一并迁移

- `~/.codex/attachments/`；
- `~/.codex/history.jsonl`；
- `~/.codex/session_index.jsonl`。

### 不要跨电脑复制

- `~/.codex/auth.json`：在目标机器重新登录或由 cc-switch 重新接管；
- `~/.codex/config.toml`：让目标机器的 cc-switch 生成；
- VS Code 的 `Service Worker`、`Cache`、`WebStorage`；
- `~/.codex/shell_snapshots/`、`tmp/`、`cache/`、日志文件；
- VS Code 扩展目录。

`cc-switch.db` 可能包含 provider token/API key。迁移包必须视为密钥文件：不要上传到
Git、网盘公开链接或聊天窗口，传输后保持权限 `0600`。

## 4. 源机器导出

### 4.1 准备

1. 在 VS Code 中保存文件，然后完整退出所有 VS Code 窗口。
2. 正常退出 cc-switch，确保数据库不再写入。
3. 临时停用 watcher，以便做一致性导出：

```bash
systemctl --user disable --now cc-switch-codex-unifier.service
```

确认：

```bash
systemctl --user is-enabled cc-switch-codex-unifier.service
systemctl --user is-active cc-switch-codex-unifier.service
```

预期分别为 `disabled` 和 `inactive`。

### 4.2 创建导出目录

下面以 `~/codex-migration-export` 为例。该目录必须是新目录：

```bash
mkdir -p ~/codex-migration-export/cc-switch
mkdir -p ~/codex-migration-export/codex
mkdir -p ~/codex-migration-export/tool
chmod 700 ~/codex-migration-export
```

### 4.3 一致性备份 SQLite 数据库

不要在程序运行时直接复制 SQLite 主文件，因为数据可能还在 WAL 中。使用 SQLite
`.backup`：

```bash
sqlite3 ~/.cc-switch/cc-switch.db \
  ".backup '$HOME/codex-migration-export/cc-switch/cc-switch.db'"

sqlite3 ~/.codex/state_5.sqlite \
  ".backup '$HOME/codex-migration-export/codex/state_5.sqlite'"
```

### 4.4 复制其余数据

```bash
cp -a ~/.cc-switch/settings.json ~/codex-migration-export/cc-switch/
cp -a ~/.codex/sessions ~/codex-migration-export/codex/
cp -a ~/.codex/archived_sessions ~/codex-migration-export/codex/
cp -a ~/.codex/attachments ~/codex-migration-export/codex/
cp -a ~/.codex/history.jsonl ~/codex-migration-export/codex/
cp -a ~/.codex/session_index.jsonl ~/codex-migration-export/codex/
cp -a ~/vm_box/codex_sync/. ~/codex-migration-export/tool/
```

如果某个建议文件不存在，可以跳过该文件。

### 4.5 记录数量并打包

```bash
sqlite3 ~/codex-migration-export/codex/state_5.sqlite \
  "select model_provider, count(*) from threads group by model_provider;"

find ~/codex-migration-export/codex/sessions \
  ~/codex-migration-export/codex/archived_sessions \
  -type f -name '*.jsonl' | wc -l

tar -C ~ -caf ~/codex-migration-export.tar.zst codex-migration-export
chmod 600 ~/codex-migration-export.tar.zst
cd ~
sha256sum codex-migration-export.tar.zst \
  > codex-migration-export.tar.zst.sha256
```

通过受信任的加密通道传输 `.tar.zst` 和 `.sha256`。

## 5. 目标机器恢复

本流程以“目标机器没有需要保留的 Codex 历史”为前提。如果目标机器已有重要历史，
先单独导出；直接替换 `state_5.sqlite` 不会自动合并两个数据库。

### 5.1 安装并初始化软件

1. 安装 VS Code 和 Codex 扩展；
2. 安装与源机器相同或更新版本的 cc-switch；
3. 安装依赖：

```bash
sudo apt install python3 python3-toml sqlite3 zstd
```

4. 各启动一次 VS Code/Codex 和 cc-switch，让它们创建目录，然后完整退出两者。

### 5.2 校验并解包

```bash
cd ~
sha256sum -c codex-migration-export.tar.zst.sha256
tar -xaf codex-migration-export.tar.zst
```

### 5.3 备份目标机器现状

```bash
mkdir -p ~/.cc-switch/pre-migration-backup
mkdir -p ~/.codex/pre-migration-backup

sqlite3 ~/.cc-switch/cc-switch.db \
  ".backup '$HOME/.cc-switch/pre-migration-backup/cc-switch.db'"
sqlite3 ~/.codex/state_5.sqlite \
  ".backup '$HOME/.codex/pre-migration-backup/state_5.sqlite'"
```

如果目标目录中已有 `sessions`，也应单独复制或重命名备份。

### 5.4 恢复 cc-switch

确保 cc-switch 已退出：

```bash
sqlite3 ~/codex-migration-export/cc-switch/cc-switch.db \
  ".backup '$HOME/.cc-switch/cc-switch.db'"
cp -a ~/codex-migration-export/cc-switch/settings.json ~/.cc-switch/settings.json
chmod 600 ~/.cc-switch/cc-switch.db ~/.cc-switch/settings.json
```

启动 cc-switch，在设置中确认：

```text
unifyCodexSessionHistory = true
preserveCodexOfficialAuthOnSwitch = true
Codex 本地代理端口 = 15721
Codex 代理接管 = 开启
```

等待日志出现类似：

```text
代理服务器启动于 127.0.0.1:15721
Codex Live 配置已接管
```

然后确认当前 Live provider：

```bash
sed -n '1,25p' ~/.codex/config.toml
```

不要从源机器复制 `config.toml` 覆盖它。

### 5.5 恢复 Codex 历史文件

保持 VS Code 完全退出：

```bash
mkdir -p ~/.codex/sessions ~/.codex/archived_sessions ~/.codex/attachments

cp -a ~/codex-migration-export/codex/sessions/. ~/.codex/sessions/
cp -a ~/codex-migration-export/codex/archived_sessions/. ~/.codex/archived_sessions/
cp -a ~/codex-migration-export/codex/attachments/. ~/.codex/attachments/
cp -a ~/codex-migration-export/codex/history.jsonl ~/.codex/history.jsonl
cp -a ~/codex-migration-export/codex/session_index.jsonl ~/.codex/session_index.jsonl

sqlite3 ~/codex-migration-export/codex/state_5.sqlite \
  ".backup '$HOME/.codex/state_5.sqlite'"
```

复制工具到目标机器希望使用的位置，例如：

```bash
mkdir -p ~/vm_box/codex_sync
cp -a ~/codex-migration-export/tool/. ~/vm_box/codex_sync/
```

### 5.6 将历史对齐到目标机器已配置的 provider

cc-switch 保持运行，VS Code 保持退出。工具默认读取 `~/.codex/config.toml` 的
`model_provider`；本机为 `custom`。历史必须使用已配置的 provider，否则虽然可能出现在
列表中，点击时仍会因 provider 不存在而失败。

先预演：

```bash
python3 ~/vm_box/codex_sync/codex_shared_history.py status
python3 ~/vm_box/codex_sync/codex_shared_history.py apply --dry-run
```

确认输出只涉及历史数据库/session，且显示：

```text
Codex config.toml: unchanged
Codex auth.json: skipped (official auth preserved)
```

再正式执行：

```bash
python3 ~/vm_box/codex_sync/codex_shared_history.py apply
```

工具会将数据库和 session 元数据迁移到当前已配置的 provider，并为设置和数据库创建
`~/.cc-switch/backups/codex_shared_history_YYYYMMDD_HHMMSS/` 备份。

对于重要迁移，建议在执行 `apply` 前另外完整备份 `sessions/`；工具本身不会为约
1 GB 以上的 session 内容创建第二份副本。

## 6. 启动与验证

启动 VS Code，打开 Codex 侧栏。然后验证：

```bash
python3 ~/vm_box/codex_sync/codex_shared_history.py status
```

必须满足：

- `stable_provider`、`routing_provider` 和 `codex_model_provider` 相同；本机均为 `custom`；
- `thread_provider_counts` 和 `session_provider_counts` 只包含 `custom`；
- 数据库线程数量与源机器导出记录一致；
- VS Code 历史列表可见且旧会话能够打开；
- `cc-switch-codex-unifier.service` 为 `enabled/active`。

可直接检查数据库：

```bash
sqlite3 ~/.codex/state_5.sqlite \
  "select model_provider, count(*) from threads group by model_provider;"
```

## 7. 常见故障

### 7.1 历史文件存在，但 VS Code 显示为空

原因通常是数据库/session 的 `model_provider` 没有统一到当前已配置的 provider：

```bash
python3 ~/vm_box/codex_sync/codex_shared_history.py status
python3 ~/vm_box/codex_sync/codex_shared_history.py apply --dry-run
python3 ~/vm_box/codex_sync/codex_shared_history.py apply
```

执行时保持 VS Code 退出。

如果两项 provider 统计已经全部是 `custom`，但界面仍返回空列表，则不是数据迁移问题。
在仓库目录运行新版扩展兼容修复：

```bash
./fix-codex --history --dry-run
./fix-codex --history
```

普通 `./fix-codex` 只清理 Webview 缓存；修复扩展 `modelProviders=null` 回归必须带
`--history`。安装新版 watcher 后，扩展升级会自动重新应用补丁；这里的手动命令用于立即
修复、预演或处理 watcher 尚未重新安装的机器。

### 7.2 Codex 一直停在启动 Logo

先确认运行的是当前 history-only watcher；旧 unit 的 `ExecStart` 若仍指向未配置的
`OpenAI`，重新安装：

```bash
python3 ~/vm_box/codex_sync/codex_shared_history.py install-systemd
```

确认只有 cc-switch 管理 `config.toml`。然后完整退出 VS Code，备份并重建 Webview
Service Worker：

```bash
mv ~/.config/Code/'Service Worker' \
  ~/.config/Code/'Service Worker'.bak-codex
```

再次启动 VS Code。若目标备份名已存在，换一个带日期的名称，不要覆盖旧备份。

### 7.3 ChatGPT account/plan 或插件目录返回 401

API Key 登录不等同于 ChatGPT 账号登录。不要用同步脚本覆盖 `auth.json`。需要
ChatGPT 账号功能时，在目标机器通过 Codex 自己的登录流程重新登录。

### 7.4 回滚历史迁移

完整退出 VS Code，然后用迁移前备份恢复：

```bash
sqlite3 ~/.codex/pre-migration-backup/state_5.sqlite \
  ".backup '$HOME/.codex/state_5.sqlite'"
```

session 文件则从迁移前复制的 `sessions` 备份恢复。恢复后重新启动 VS Code。

## 8. 最终原则

1. cc-switch 是 Live 配置的唯一写入者；
2. `codex_shared_history.py` 只在 VS Code 退出时一次性运行；
3. 不跨机器复制 `auth.json`、`config.toml` 或 VS Code Webview 缓存；
4. 数据库用 SQLite `.backup` 迁移，避免遗漏 WAL；
5. 先备份、再预演、再应用、最后核对数量；
6. 永远不要重新启用旧 systemd watcher。
