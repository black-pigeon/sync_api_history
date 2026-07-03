#!/usr/bin/env python3
"""Keep Codex VS Code history shared while cc-switch routes to many API keys."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import sqlite3
import stat
import sys
import tempfile
import time
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path
from typing import Any

import toml


HOME = Path.home()
CC_SWITCH_HOME = Path(os.environ.get("CC_SWITCH_HOME", HOME / ".cc-switch"))
CODEX_HOME = Path(os.environ.get("CODEX_HOME", HOME / ".codex"))

STABLE_PROVIDER = "cc_switch_proxy"
PROXY_BASE_URL = "http://127.0.0.1:15721/v1"
STATE_FILE = CC_SWITCH_HOME / "codex_shared_history_state.json"
TOOL_LOG = CC_SWITCH_HOME / "logs" / "codex_shared_history.log"


@dataclass
class ApplyResult:
    config_changed: bool = False
    auth_changed: bool = False
    cc_settings_changed: bool = False
    db_rows_changed: int = 0
    jsonl_files_changed: int = 0
    backup_dir: Path | None = None


def now_stamp() -> str:
    return datetime.now().strftime("%Y%m%d_%H%M%S")


def log(message: str) -> None:
    TOOL_LOG.parent.mkdir(parents=True, exist_ok=True)
    line = f"[{datetime.now().isoformat(timespec='seconds')}] {message}\n"
    with TOOL_LOG.open("a", encoding="utf-8") as handle:
        handle.write(line)


def read_json(path: Path, default: Any) -> Any:
    if not path.exists():
        return default
    with path.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def write_json_atomic(path: Path, value: Any, mode: int | None = None) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    encoded = json.dumps(value, ensure_ascii=False, indent=2) + "\n"
    fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", dir=str(path.parent), text=True)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as handle:
            handle.write(encoded)
        if mode is not None:
            os.chmod(tmp_name, mode)
        elif path.exists():
            os.chmod(tmp_name, stat.S_IMODE(path.stat().st_mode))
        os.replace(tmp_name, path)
    finally:
        if os.path.exists(tmp_name):
            os.unlink(tmp_name)


def write_text_atomic(path: Path, text: str, mode: int | None = None) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", dir=str(path.parent), text=True)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as handle:
            handle.write(text)
        if mode is not None:
            os.chmod(tmp_name, mode)
        elif path.exists():
            os.chmod(tmp_name, stat.S_IMODE(path.stat().st_mode))
        os.replace(tmp_name, path)
    finally:
        if os.path.exists(tmp_name):
            os.unlink(tmp_name)


def copy_for_backup(path: Path, backup_dir: Path) -> None:
    if not path.exists():
        return
    try:
        relative = path.relative_to(HOME)
    except ValueError:
        relative = Path(path.name)
    destination = backup_dir / relative
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, destination)


def sqlite_backup(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    source = sqlite3.connect(str(src))
    try:
        target = sqlite3.connect(str(dst))
        try:
            source.backup(target)
        finally:
            target.close()
    finally:
        source.close()


def ensure_backup_dir(paths: list[Path]) -> Path:
    backup_dir = CC_SWITCH_HOME / "backups" / f"codex_shared_history_{now_stamp()}"
    backup_dir.mkdir(parents=True, exist_ok=False)
    for path in paths:
        if path.name.endswith(".sqlite") and path.exists():
            try:
                relative = path.relative_to(HOME)
            except ValueError:
                relative = Path(path.name)
            sqlite_backup(path, backup_dir / relative)
        else:
            copy_for_backup(path, backup_dir)
    return backup_dir


def fingerprint(value: str) -> str:
    return hashlib.sha256(value.encode("utf-8")).hexdigest()[:12]


def load_tool_state() -> dict[str, Any]:
    return read_json(STATE_FILE, {})


def save_tool_state(state: dict[str, Any]) -> None:
    write_json_atomic(STATE_FILE, state, 0o600)


def current_auth_key() -> str:
    auth = read_json(CODEX_HOME / "auth.json", {})
    key = auth.get("OPENAI_API_KEY")
    if isinstance(key, str) and key:
        return key
    return "sk-cc-switch-shared-session-00000000000000000000000000000000"


def resolve_stable_key(mode: str, explicit_key: str | None) -> str:
    if explicit_key:
        return explicit_key
    state = load_tool_state()
    if mode == "state" and isinstance(state.get("stable_api_key"), str):
        return state["stable_api_key"]
    if mode == "synthetic":
        return "sk-cc-switch-shared-session-00000000000000000000000000000000"
    if isinstance(state.get("stable_api_key"), str):
        return state["stable_api_key"]
    return current_auth_key()


def update_cc_switch_settings(dry_run: bool) -> bool:
    path = CC_SWITCH_HOME / "settings.json"
    settings = read_json(path, {})
    changed = False
    desired = {
        "preserveCodexOfficialAuthOnSwitch": True,
        "unifyCodexSessionHistory": True,
    }
    for key, value in desired.items():
        if settings.get(key) != value:
            settings[key] = value
            changed = True
    if changed and not dry_run:
        write_json_atomic(path, settings, 0o600)
    return changed


def update_codex_config(dry_run: bool) -> bool:
    path = CODEX_HOME / "config.toml"
    config = toml.load(path) if path.exists() else {}
    changed = False
    if config.get("model_provider") != STABLE_PROVIDER:
        config["model_provider"] = STABLE_PROVIDER
        changed = True
    providers = config.setdefault("model_providers", {})
    desired_provider = {
        "name": STABLE_PROVIDER,
        "base_url": PROXY_BASE_URL,
        "wire_api": "responses",
        "requires_openai_auth": True,
    }
    if providers.get(STABLE_PROVIDER) != desired_provider:
        providers[STABLE_PROVIDER] = desired_provider
        changed = True
    if changed and not dry_run:
        write_text_atomic(path, toml.dumps(config), 0o600)
    return changed


def update_codex_auth(stable_key: str, dry_run: bool) -> bool:
    path = CODEX_HOME / "auth.json"
    auth = read_json(path, {})
    desired = {"OPENAI_API_KEY": stable_key}
    if auth == desired:
        return False
    if not dry_run:
        write_json_atomic(path, desired, 0o600)
    return True


def update_state_db(dry_run: bool) -> int:
    path = CODEX_HOME / "state_5.sqlite"
    if not path.exists():
        return 0
    connection = sqlite3.connect(str(path), timeout=30)
    try:
        cursor = connection.execute(
            "select count(*) from threads where model_provider != ?",
            (STABLE_PROVIDER,),
        )
        count = int(cursor.fetchone()[0])
        if count and not dry_run:
            connection.execute(
                "update threads set model_provider = ? where model_provider != ?",
                (STABLE_PROVIDER, STABLE_PROVIDER),
            )
            connection.commit()
        return count
    finally:
        connection.close()


def session_files() -> list[Path]:
    roots = [CODEX_HOME / "sessions", CODEX_HOME / "archived_sessions"]
    files: list[Path] = []
    for root in roots:
        if root.exists():
            files.extend(sorted(root.rglob("*.jsonl")))
    return files


def rewrite_session_file(path: Path, dry_run: bool) -> bool:
    changed = False
    tmp_name: str | None = None
    tmp_handle = None
    if not dry_run:
        fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", dir=str(path.parent), text=True)
        tmp_handle = os.fdopen(fd, "w", encoding="utf-8")
    with path.open("r", encoding="utf-8") as handle:
        try:
            for raw_line in handle:
                line_to_write = raw_line
                line = raw_line.rstrip("\n")
                if line:
                    try:
                        item = json.loads(line)
                    except json.JSONDecodeError:
                        item = None
                    if isinstance(item, dict):
                        payload = item.get("payload")
                        if item.get("type") == "session_meta" and isinstance(payload, dict):
                            if payload.get("model_provider") != STABLE_PROVIDER:
                                payload["model_provider"] = STABLE_PROVIDER
                                changed = True
                                line_to_write = (
                                    json.dumps(
                                        item,
                                        ensure_ascii=False,
                                        separators=(",", ":"),
                                    )
                                    + "\n"
                                )
                if tmp_handle is not None:
                    tmp_handle.write(line_to_write)
        finally:
            if tmp_handle is not None:
                tmp_handle.close()
    if not dry_run and tmp_name is not None:
        if changed:
            os.chmod(tmp_name, stat.S_IMODE(path.stat().st_mode))
            os.replace(tmp_name, path)
        elif os.path.exists(tmp_name):
            os.unlink(tmp_name)
    return changed


def update_session_files(dry_run: bool) -> int:
    changed = 0
    for path in session_files():
        if rewrite_session_file(path, dry_run):
            changed += 1
    return changed


def save_state(stable_key: str, dry_run: bool) -> None:
    if dry_run:
        return
    state = load_tool_state()
    state.update(
        {
            "stable_provider": STABLE_PROVIDER,
            "proxy_base_url": PROXY_BASE_URL,
            "stable_api_key": stable_key,
            "stable_api_key_fingerprint": fingerprint(stable_key),
            "updated_at": datetime.now().isoformat(timespec="seconds"),
        }
    )
    save_tool_state(state)


def apply_all(
    stable_key: str,
    dry_run: bool = False,
    backup: bool = True,
    include_sessions: bool = True,
) -> ApplyResult:
    backup_dir = None
    if backup and not dry_run:
        backup_dir = ensure_backup_dir(
            [
                CC_SWITCH_HOME / "settings.json",
                CODEX_HOME / "config.toml",
                CODEX_HOME / "auth.json",
                CODEX_HOME / "state_5.sqlite",
            ]
        )
    result = ApplyResult(backup_dir=backup_dir)
    result.cc_settings_changed = update_cc_switch_settings(dry_run)
    result.config_changed = update_codex_config(dry_run)
    result.auth_changed = update_codex_auth(stable_key, dry_run)
    result.db_rows_changed = update_state_db(dry_run)
    if include_sessions:
        result.jsonl_files_changed = update_session_files(dry_run)
    save_state(stable_key, dry_run)
    log(
        "apply "
        f"dry_run={dry_run} config={result.config_changed} auth={result.auth_changed} "
        f"settings={result.cc_settings_changed} db_rows={result.db_rows_changed} "
        f"jsonl_files={result.jsonl_files_changed} key_fp={fingerprint(stable_key)}"
    )
    return result


def print_result(result: ApplyResult, dry_run: bool) -> None:
    prefix = "would change" if dry_run else "changed"
    print(f"cc-switch settings: {prefix if result.cc_settings_changed else 'unchanged'}")
    print(f"Codex config.toml: {prefix if result.config_changed else 'unchanged'}")
    print(f"Codex auth.json: {prefix if result.auth_changed else 'unchanged'}")
    print(f"Codex state DB rows: {result.db_rows_changed}")
    print(f"Codex session jsonl files: {result.jsonl_files_changed}")
    if result.backup_dir:
        print(f"backup: {result.backup_dir}")


def status() -> None:
    cc_settings = read_json(CC_SWITCH_HOME / "settings.json", {})
    codex_config = toml.load(CODEX_HOME / "config.toml") if (CODEX_HOME / "config.toml").exists() else {}
    auth = read_json(CODEX_HOME / "auth.json", {})
    state = load_tool_state()
    db_counts: list[tuple[str, int]] = []
    db_path = CODEX_HOME / "state_5.sqlite"
    if db_path.exists():
        connection = sqlite3.connect(str(db_path), timeout=30)
        try:
            rows = connection.execute(
                "select model_provider, count(*) from threads group by model_provider order by count(*) desc"
            ).fetchall()
            db_counts = [(str(provider), int(count)) for provider, count in rows]
        finally:
            connection.close()
    print(json.dumps(
        {
            "stable_provider": STABLE_PROVIDER,
            "proxy_base_url": PROXY_BASE_URL,
            "cc_switch_settings": {
                "preserveCodexOfficialAuthOnSwitch": cc_settings.get("preserveCodexOfficialAuthOnSwitch"),
                "unifyCodexSessionHistory": cc_settings.get("unifyCodexSessionHistory"),
                "currentProviderCodex": cc_settings.get("currentProviderCodex"),
            },
            "codex_model_provider": codex_config.get("model_provider"),
            "codex_proxy_provider_configured": STABLE_PROVIDER
            in codex_config.get("model_providers", {}),
            "auth_key_fingerprint": fingerprint(auth.get("OPENAI_API_KEY", ""))
            if auth.get("OPENAI_API_KEY")
            else None,
            "tool_state_key_fingerprint": state.get("stable_api_key_fingerprint"),
            "thread_provider_counts": db_counts,
        },
        ensure_ascii=False,
        indent=2,
    ))


def install_systemd() -> None:
    service_dir = HOME / ".config" / "systemd" / "user"
    service_path = service_dir / "cc-switch-codex-unifier.service"
    service_dir.mkdir(parents=True, exist_ok=True)
    python = shutil.which("python3") or sys.executable
    service = f"""[Unit]
Description=Keep Codex history shared across cc-switch API key routes
After=default.target

[Service]
Type=simple
ExecStart={python} {Path(__file__).resolve()} watch
Restart=always
RestartSec=3

[Install]
WantedBy=default.target
"""
    write_text_atomic(service_path, service, 0o644)
    print(service_path)


def watch(interval: float, session_scan_interval: float, stable_key: str) -> None:
    log(
        "watch start "
        f"interval={interval} session_scan_interval={session_scan_interval} "
        f"key_fp={fingerprint(stable_key)}"
    )
    next_session_scan = 0.0
    while True:
        try:
            monotonic_now = time.monotonic()
            include_sessions = monotonic_now >= next_session_scan
            apply_all(
                stable_key,
                dry_run=False,
                backup=False,
                include_sessions=include_sessions,
            )
            if include_sessions:
                next_session_scan = monotonic_now + session_scan_interval
        except Exception as exc:  # noqa: BLE001
            log(f"watch error: {exc!r}")
        time.sleep(interval)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)

    apply_parser = sub.add_parser("apply", help="Apply shared Codex history settings once")
    apply_parser.add_argument("--dry-run", action="store_true")
    apply_parser.add_argument("--stable-api-key")
    apply_parser.add_argument(
        "--stable-api-key-mode",
        choices=["current", "state", "synthetic"],
        default="current",
        help="How to choose the stable outer API key when --stable-api-key is omitted",
    )

    sub.add_parser("status", help="Print current shared-history status")
    sub.add_parser("install-systemd", help="Create a user systemd service")

    watch_parser = sub.add_parser("watch", help="Continuously enforce shared Codex history settings")
    watch_parser.add_argument("--interval", type=float, default=10.0)
    watch_parser.add_argument("--session-scan-interval", type=float, default=60.0)
    watch_parser.add_argument("--stable-api-key")
    watch_parser.add_argument(
        "--stable-api-key-mode",
        choices=["current", "state", "synthetic"],
        default="state",
    )

    args = parser.parse_args()
    if args.command == "status":
        status()
        return 0
    if args.command == "install-systemd":
        install_systemd()
        return 0
    if args.command == "apply":
        stable_key = resolve_stable_key(args.stable_api_key_mode, args.stable_api_key)
        result = apply_all(stable_key, dry_run=args.dry_run)
        print_result(result, args.dry_run)
        return 0
    if args.command == "watch":
        stable_key = resolve_stable_key(args.stable_api_key_mode, args.stable_api_key)
        watch(args.interval, args.session_scan_interval, stable_key)
        return 0
    parser.print_help()
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
