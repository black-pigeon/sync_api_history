# Codex Shared History Sync

这个小工具用于解决 cc-switch 在多个 Codex API key/provider 之间切换时，VS Code Codex 插件的历史会话跟着 provider 分桶，导致切换后看不到之前会话的问题。

核心思路是把 Codex 外层看到的身份固定为同一个 provider：

- 固定 `~/.codex/config.toml` 的 `model_provider = "cc_switch_proxy"`
- 固定 Codex 请求入口到 cc-switch 本地代理：`http://127.0.0.1:15721/v1`
- 保持一个稳定的外层 `~/.codex/auth.json` API key
- 将已有 Codex 会话数据库和 session jsonl 的 `model_provider` 统一为 `cc_switch_proxy`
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

- `codex_model_provider` 应该是 `cc_switch_proxy`
- `codex_proxy_provider_configured` 应该是 `true`
- `thread_provider_counts` 最好只剩 `cc_switch_proxy`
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
- `~/.codex/config.toml`
- `~/.codex/auth.json`
- `~/.codex/state_5.sqlite`

备份目录在：

```text
~/.cc-switch/backups/codex_shared_history_YYYYMMDD_HHMMSS/
```

## 开机自动运行

脚本默认不会开机自动运行。需要你手动安装 systemd user service：

```bash
python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py install-systemd
systemctl --user daemon-reload
systemctl --user enable --now cc-switch-codex-unifier.service
```

查看状态：

```bash
systemctl --user status cc-switch-codex-unifier.service
```

停止自启：

```bash
systemctl --user disable --now cc-switch-codex-unifier.service
```

后台服务做的事情很简单：每隔 2 秒检查一次 Codex 配置、cc-switch 开关和历史 provider 桶，如果 cc-switch 切换 provider 后把配置写回去了，它会再改回共享历史模式。

## 迁移到其他电脑

1. 把整个目录复制到新电脑，例如：

   ```bash
   /home/wcc/vm_box/codex_sync
   ```

2. 确认新电脑已有 cc-switch，并且 cc-switch 本地代理端口仍是：

   ```text
   127.0.0.1:15721
   ```

3. 安装依赖：

   ```bash
   sudo apt install python3 python3-toml
   ```

4. 先预演：

   ```bash
   python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py apply --dry-run
   ```

5. 再应用：

   ```bash
   python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py apply
   ```

6. 如果希望开机自动维护，再安装 systemd user service：

   ```bash
   python3 /home/wcc/vm_box/codex_sync/codex_shared_history.py install-systemd
   systemctl --user daemon-reload
   systemctl --user enable --now cc-switch-codex-unifier.service
   ```

## 重要说明

这个工具统一的是本机 Codex 历史的 provider 桶，不会同步不同电脑之间的会话内容。换电脑后如果想带上旧会话，还需要迁移 `~/.codex/sessions` 和 `~/.codex/state_5.sqlite`。

它也不会替代 cc-switch 的路由逻辑。真正请求哪个 API key，仍然由 cc-switch 当前选择的 provider 或自动故障转移逻辑决定。
