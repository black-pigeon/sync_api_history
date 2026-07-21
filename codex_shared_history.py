#!/usr/bin/env python3
"""Keep Codex VS Code history shared while cc-switch routes to many API keys."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import sqlite3
import stat
import subprocess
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

LEGACY_PROXY_PROVIDER = "cc_switch_proxy"
PROXY_BASE_URL = "http://127.0.0.1:15721/v1"
STATE_FILE = CC_SWITCH_HOME / "codex_shared_history_state.json"
TOOL_LOG = CC_SWITCH_HOME / "logs" / "codex_shared_history.log"
SYSTEMD_UNIT = HOME / ".config" / "systemd" / "user" / "cc-switch-codex-unifier.service"
VSCODE_EXTENSIONS_HOME = Path(
    os.environ.get("VSCODE_EXTENSIONS_DIR", HOME / ".vscode" / "extensions")
)

PROVIDER_FIELD_RE = re.compile(
    r'(?<!\\)("model_provider"\s*:\s*)("(?:\\.|[^"\\])*")'
)

EXTENSION_HISTORY_PATCH_FILES = (
    "out/extension.js",
    "webview/assets/app-server-manager-signals-*.js",
)
EXTENSION_MAIN_NULL_PROVIDER_RE = re.compile(
    rb"(modelProviders:[A-Za-z_$][A-Za-z0-9_$]*\?"
    rb"\[[A-Za-z_$][A-Za-z0-9_$]*\]:)null"
)
EXTENSION_MAIN_EMPTY_PROVIDER_RE = re.compile(
    rb"modelProviders:[A-Za-z_$][A-Za-z0-9_$]*\?"
    rb"\[[A-Za-z_$][A-Za-z0-9_$]*\]:\[\]"
)
EXTENSION_WEBVIEW_NULL_PROVIDER = b"modelProviders:null"
EXTENSION_WEBVIEW_EMPTY_PROVIDER = b"modelProviders:[]"
EXTENSION_HISTORY_PATCH_VERSION = 3
LIVE_SESSION_GRACE_SECONDS = 300.0


@dataclass
class ApplyResult:
    config_changed: bool = False
    auth_changed: bool = False
    auth_managed: bool = False
    cc_settings_changed: bool = False
    db_rows_changed: int = 0
    jsonl_files_changed: int = 0
    backup_dir: Path | None = None


@dataclass
class ExtensionPatchResult:
    extension_dir: Path
    status: str
    changed: bool = False
    restart_required: bool = False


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


def write_bytes_atomic(path: Path, value: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", dir=str(path.parent))
    try:
        with os.fdopen(fd, "wb") as handle:
            handle.write(value)
        if path.exists():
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


def routing_provider() -> str:
    """Return the provider selected by cc-switch for live requests."""
    path = CODEX_HOME / "config.toml"
    config = toml.load(path) if path.exists() else {}
    provider = config.get("model_provider")
    if isinstance(provider, str) and provider:
        return provider
    return "custom"


def resolve_history_provider(explicit_provider: str | None) -> str:
    """Choose a configured provider so restored threads can also be opened."""
    provider = explicit_provider or routing_provider()
    path = CODEX_HOME / "config.toml"
    config = toml.load(path) if path.exists() else {}
    active = config.get("model_provider")
    configured = config.get("model_providers", {})
    if provider != active and provider not in configured:
        available = sorted(
            {str(active)} if isinstance(active, str) and active else set()
            | {str(name) for name in configured}
        )
        raise ValueError(
            f"model provider {provider!r} is not configured; available providers: "
            f"{', '.join(available) or '<none>'}"
        )
    return provider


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
    if config.get("model_provider") != LEGACY_PROXY_PROVIDER:
        config["model_provider"] = LEGACY_PROXY_PROVIDER
        changed = True
    providers = config.setdefault("model_providers", {})
    desired_provider = {
        "name": LEGACY_PROXY_PROVIDER,
        "base_url": PROXY_BASE_URL,
        "wire_api": "responses",
        "requires_openai_auth": True,
    }
    if providers.get(LEGACY_PROXY_PROVIDER) != desired_provider:
        providers[LEGACY_PROXY_PROVIDER] = desired_provider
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


def update_state_db(target_provider: str, dry_run: bool) -> int:
    path = CODEX_HOME / "state_5.sqlite"
    if not path.exists():
        return 0
    connection = sqlite3.connect(str(path), timeout=30)
    try:
        cursor = connection.execute(
            "select count(*) from threads where model_provider is not ?",
            (target_provider,),
        )
        count = int(cursor.fetchone()[0])
        if count and not dry_run:
            connection.execute(
                "update threads set model_provider = ? where model_provider is not ?",
                (target_provider, target_provider),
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


def session_provider(path: Path) -> str | None:
    """Read the provider from a session_meta record without loading the rollout."""
    with path.open("r", encoding="utf-8") as handle:
        for raw_line in handle:
            try:
                item = json.loads(raw_line)
            except json.JSONDecodeError:
                continue
            payload = item.get("payload") if isinstance(item, dict) else None
            if (
                isinstance(item, dict)
                and item.get("type") == "session_meta"
                and isinstance(payload, dict)
            ):
                provider = payload.get("model_provider")
                return provider if isinstance(provider, str) else None
    return None


def backup_session_providers(backup_dir: Path, target_provider: str) -> None:
    """Store a small, sufficient rollback manifest before changing JSONL metadata."""
    records = []
    for path in session_files():
        provider = session_provider(path)
        if provider is not None and provider != target_provider:
            records.append({"path": str(path), "model_provider": provider})
    write_json_atomic(
        backup_dir / "session_providers.json",
        {"target_provider": target_provider, "sessions": records},
        0o600,
    )


def rewrite_session_file(
    path: Path,
    target_provider: str,
    dry_run: bool,
    live_safe: bool = False,
) -> bool:
    """Rewrite only model_provider, preserving open rollout file descriptors when possible."""
    byte_offset = 0
    with path.open("rb") as handle:
        for raw_line in handle:
            try:
                line = raw_line.decode("utf-8")
                item = json.loads(line)
            except (UnicodeDecodeError, json.JSONDecodeError):
                byte_offset += len(raw_line)
                continue
            payload = item.get("payload") if isinstance(item, dict) else None
            if (
                not isinstance(item, dict)
                or item.get("type") != "session_meta"
                or not isinstance(payload, dict)
            ):
                byte_offset += len(raw_line)
                continue
            old_provider = payload.get("model_provider")
            if old_provider == target_provider:
                return False
            match = PROVIDER_FIELD_RE.search(line)
            if not match:
                raise ValueError(f"session_meta has no model_provider field: {path}")
            old_literal = match.group(2).encode("utf-8")
            new_literal = json.dumps(target_provider, ensure_ascii=False).encode("utf-8")
            literal_offset = byte_offset + len(line[: match.start(2)].encode("utf-8"))
            if dry_run:
                return True
            if len(old_literal) == len(new_literal):
                # Equal-length provider names can be updated in place even when
                # Codex currently has the append-only rollout open.
                with path.open("r+b", buffering=0) as writer:
                    writer.seek(literal_offset)
                    writer.write(new_literal)
                return True
            if live_safe and time.time() - path.stat().st_mtime < LIVE_SESSION_GRACE_SECONDS:
                log(
                    "defer live session rewrite with different provider length "
                    f"path={path} old={old_provider!r} target={target_provider!r}"
                )
                return False

            if live_safe:
                log(
                    "rewrite quiescent session with different provider length "
                    f"path={path} old={old_provider!r} target={target_provider!r}"
                )

            # Offline fallback for provider names with different byte lengths.
            fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", dir=str(path.parent))
            try:
                with os.fdopen(fd, "wb") as output, path.open("rb") as source:
                    output.write(source.read(literal_offset))
                    if source.read(len(old_literal)) != old_literal:
                        raise RuntimeError(f"session changed while rewriting: {path}")
                    output.write(new_literal)
                    shutil.copyfileobj(source, output, length=1024 * 1024)
                os.chmod(tmp_name, stat.S_IMODE(path.stat().st_mode))
                os.replace(tmp_name, path)
            finally:
                if os.path.exists(tmp_name):
                    os.unlink(tmp_name)
            return True
    return False


def update_session_files(target_provider: str, dry_run: bool, live_safe: bool = False) -> int:
    changed = 0
    for path in session_files():
        if rewrite_session_file(path, target_provider, dry_run, live_safe=live_safe):
            changed += 1
    return changed


def save_state(stable_key: str, target_provider: str, dry_run: bool) -> None:
    if dry_run:
        return
    state = load_tool_state()
    state.update(
        {
            "stable_provider": target_provider,
            "history_provider": target_provider,
            "proxy_base_url": PROXY_BASE_URL,
            "stable_api_key": stable_key,
            "stable_api_key_fingerprint": fingerprint(stable_key),
            "updated_at": datetime.now().isoformat(timespec="seconds"),
        }
    )
    save_tool_state(state)


def apply_all(
    stable_key: str,
    target_provider: str,
    dry_run: bool = False,
    backup: bool = True,
    include_sessions: bool = True,
    manage_auth: bool = False,
    manage_config: bool = False,
    live_safe_sessions: bool = False,
) -> ApplyResult:
    backup_dir = None
    if backup and not dry_run:
        paths = [
            CC_SWITCH_HOME / "settings.json",
            CODEX_HOME / "state_5.sqlite",
        ]
        if manage_config:
            paths.append(CODEX_HOME / "config.toml")
        if manage_auth:
            paths.append(CODEX_HOME / "auth.json")
        backup_dir = ensure_backup_dir(paths)
        if include_sessions:
            backup_session_providers(backup_dir, target_provider)
    result = ApplyResult(backup_dir=backup_dir, auth_managed=manage_auth)
    result.cc_settings_changed = update_cc_switch_settings(dry_run)
    if manage_config:
        result.config_changed = update_codex_config(dry_run)
    if manage_auth:
        result.auth_changed = update_codex_auth(stable_key, dry_run)
    result.db_rows_changed = update_state_db(target_provider, dry_run)
    if include_sessions:
        result.jsonl_files_changed = update_session_files(
            target_provider,
            dry_run,
            live_safe=live_safe_sessions,
        )
    save_state(stable_key, target_provider, dry_run)
    if backup or any(
        (
            result.config_changed,
            result.auth_changed,
            result.cc_settings_changed,
            result.db_rows_changed,
            result.jsonl_files_changed,
        )
    ):
        log(
            "apply "
            f"dry_run={dry_run} manage_config={manage_config} "
            f"config={result.config_changed} "
            f"manage_auth={manage_auth} auth={result.auth_changed} "
            f"settings={result.cc_settings_changed} db_rows={result.db_rows_changed} "
            f"jsonl_files={result.jsonl_files_changed} target_provider={target_provider} "
            f"key_fp={fingerprint(stable_key)}"
        )
    return result


def print_result(result: ApplyResult, dry_run: bool) -> None:
    prefix = "would change" if dry_run else "changed"
    print(f"cc-switch settings: {prefix if result.cc_settings_changed else 'unchanged'}")
    print(f"Codex config.toml: {prefix if result.config_changed else 'unchanged'}")
    if result.auth_managed:
        print(f"Codex auth.json: {prefix if result.auth_changed else 'unchanged'}")
    else:
        print("Codex auth.json: skipped (official auth preserved)")
    print(f"Codex state DB rows: {result.db_rows_changed}")
    print(f"Codex session jsonl files: {result.jsonl_files_changed}")
    if result.backup_dir:
        print(f"backup: {result.backup_dir}")


def status(target_provider: str) -> None:
    cc_settings = read_json(CC_SWITCH_HOME / "settings.json", {})
    codex_config = toml.load(CODEX_HOME / "config.toml") if (CODEX_HOME / "config.toml").exists() else {}
    auth = read_json(CODEX_HOME / "auth.json", {})
    state = load_tool_state()
    session_counts: dict[str, int] = {}
    for path in session_files():
        provider = session_provider(path) or "<missing>"
        session_counts[provider] = session_counts.get(provider, 0) + 1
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
            "stable_provider": target_provider,
            "routing_provider": routing_provider(),
            "proxy_base_url": PROXY_BASE_URL,
            "cc_switch_settings": {
                "preserveCodexOfficialAuthOnSwitch": cc_settings.get("preserveCodexOfficialAuthOnSwitch"),
                "unifyCodexSessionHistory": cc_settings.get("unifyCodexSessionHistory"),
                "currentProviderCodex": cc_settings.get("currentProviderCodex"),
            },
            "codex_model_provider": codex_config.get("model_provider"),
            "codex_proxy_provider_configured": LEGACY_PROXY_PROVIDER
            in codex_config.get("model_providers", {}),
            "auth_key_fingerprint": fingerprint(auth.get("OPENAI_API_KEY", ""))
            if auth.get("OPENAI_API_KEY")
            else None,
            "tool_state_key_fingerprint": state.get("stable_api_key_fingerprint"),
            "thread_provider_counts": db_counts,
            "session_provider_counts": sorted(
                session_counts.items(), key=lambda item: item[1], reverse=True
            ),
            "detected_versions": current_environment_versions(),
            "last_seen_versions": state.get("environment_versions"),
            "extension_patch_status": state.get("extension_patch_status"),
            "extension_patch_error": state.get("extension_patch_error"),
            "versions_checked_at": state.get("versions_checked_at"),
        },
        ensure_ascii=False,
        indent=2,
    ))


def install_systemd(target_provider: str | None) -> None:
    target_provider = resolve_history_provider(target_provider)
    if not re.fullmatch(r"[A-Za-z0-9_.-]+", target_provider):
        raise ValueError("target provider may contain only letters, digits, '.', '_' and '-'")
    script = Path(__file__).resolve()
    unit = f"""[Unit]
Description=Keep Codex UI history compatible across provider and version changes
After=default.target

[Service]
Type=simple
ExecStart={sys.executable} {script} watch --target-provider {target_provider}
Restart=always
RestartSec=3

[Install]
WantedBy=default.target
"""
    write_text_atomic(SYSTEMD_UNIT, unit, 0o644)
    subprocess.run(["systemctl", "--user", "daemon-reload"], check=True)
    subprocess.run(
        ["systemctl", "--user", "enable", SYSTEMD_UNIT.name],
        check=True,
    )
    subprocess.run(
        ["systemctl", "--user", "restart", SYSTEMD_UNIT.name],
        check=True,
    )
    print(f"installed and restarted: {SYSTEMD_UNIT}")


def active_vscode_codex_extension() -> Path:
    candidates = [
        path
        for path in VSCODE_EXTENSIONS_HOME.glob("openai.chatgpt-*")
        if path.is_dir() and (path / "package.json").exists()
    ]
    if not candidates:
        raise FileNotFoundError(
            f"no openai.chatgpt extension found under {VSCODE_EXTENSIONS_HOME}"
        )
    return max(candidates, key=lambda path: path.stat().st_mtime_ns)


def extension_patch_targets(extension_dir: Path) -> list[Path]:
    targets: list[Path] = []
    for relative_pattern in EXTENSION_HISTORY_PATCH_FILES:
        matches = sorted(extension_dir.glob(relative_pattern))
        if len(matches) != 1:
            raise RuntimeError(
                f"expected one extension file for {relative_pattern!r}, found {len(matches)}"
            )
        targets.append(matches[0])
    return targets


def patch_vscode_extension_history(
    dry_run: bool = False,
    verbose: bool = True,
) -> ExtensionPatchResult:
    """Patch null provider filters while tolerating minifier variable renames."""
    extension_dir = active_vscode_codex_extension()
    marker_path = extension_dir / ".codex-shared-history-patch.json"
    marker = read_json(marker_path, {})
    targets = extension_patch_targets(extension_dir)
    extension_js, webview_js = targets
    extension_content = extension_js.read_bytes()
    webview_content = webview_js.read_bytes()

    main_null_count = len(EXTENSION_MAIN_NULL_PROVIDER_RE.findall(extension_content))
    main_empty_count = len(EXTENSION_MAIN_EMPTY_PROVIDER_RE.findall(extension_content))
    webview_null_count = webview_content.count(EXTENSION_WEBVIEW_NULL_PROVIDER)
    webview_empty_count = webview_content.count(EXTENSION_WEBVIEW_EMPTY_PROVIDER)

    if main_null_count > 1:
        raise RuntimeError(
            f"extension signature mismatch in {extension_js}: expected at most one "
            f"conditional null provider filter, found {main_null_count}"
        )
    if webview_null_count > 20:
        raise RuntimeError(
            f"extension signature mismatch in {webview_js}: refusing to replace "
            f"{webview_null_count} null provider filters"
        )

    extension_patched = EXTENSION_MAIN_NULL_PROVIDER_RE.sub(
        rb"\1[]", extension_content
    )
    webview_patched = webview_content.replace(
        EXTENSION_WEBVIEW_NULL_PROVIDER,
        EXTENSION_WEBVIEW_EMPTY_PROVIDER,
    )
    prepared = [
        (path, before, after)
        for path, before, after in (
            (extension_js, extension_content, extension_patched),
            (webview_js, webview_content, webview_patched),
        )
        if before != after
    ]

    if not prepared:
        if main_empty_count or webview_empty_count or marker.get("patched"):
            status = "already-applied"
            message = f"extension history patch: already applied ({extension_dir.name})"
        else:
            status = "not-needed"
            message = f"extension history patch: no null provider filters ({extension_dir.name})"
        if verbose:
            print(message)
        return ExtensionPatchResult(extension_dir, status)

    if verbose:
        print(f"extension: {extension_dir}")
        for path, _before, _after in prepared:
            print(f"{'would patch' if dry_run else 'patching'}: {path}")
    if dry_run:
        return ExtensionPatchResult(extension_dir, "would-apply", changed=True)

    stamp = now_stamp()
    backups = []
    for path, _before, content in prepared:
        backup = path.with_name(f"{path.name}.bak-codex-history-{stamp}")
        shutil.copy2(path, backup)
        backups.append(str(backup))
        write_bytes_atomic(path, content)
    write_json_atomic(
        marker_path,
        {
            "patched": True,
            "patch_version": EXTENSION_HISTORY_PATCH_VERSION,
            "patched_at": datetime.now().isoformat(timespec="seconds"),
            "extension": extension_dir.name,
            "backups": backups,
            "reason": (
                "work around app-server treating modelProviders=null as no providers"
            ),
        },
        0o600,
    )
    if verbose:
        print("extension history patch: applied; restart VS Code to load it")
    return ExtensionPatchResult(
        extension_dir,
        "applied",
        changed=True,
        restart_required=True,
    )


def executable_version(
    candidates: tuple[str, ...],
    fallback_patterns: tuple[str, ...] = (),
) -> str | None:
    executables: list[Path] = []
    for candidate in candidates:
        executable = shutil.which(candidate)
        if executable:
            executables.append(Path(executable))
    for pattern in fallback_patterns:
        executables.extend(sorted(HOME.glob(pattern)))

    found: list[str] = []
    seen: set[Path] = set()
    for executable_path in executables:
        try:
            resolved = executable_path.resolve()
        except OSError:
            resolved = executable_path
        if resolved in seen:
            continue
        seen.add(resolved)
        command_env = os.environ.copy()
        command_env["PATH"] = (
            f"{executable_path.parent}{os.pathsep}"
            f"{command_env.get('PATH', os.defpath)}"
        )
        try:
            completed = subprocess.run(
                [str(executable_path), "--version"],
                check=False,
                stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL,
                text=True,
                timeout=10,
                env=command_env,
            )
        except (OSError, subprocess.SubprocessError):
            continue
        first_line = completed.stdout.strip().splitlines()
        if first_line:
            found.append(f"{executable_path}: {first_line[0]}")
    return " | ".join(found) or None


def current_environment_versions() -> dict[str, str | None]:
    versions: dict[str, str | None] = {
        "vscode": executable_version(("code", "code-insiders", "codium")),
        "codex_cli": executable_version(
            ("codex",),
            (
                ".nvm/versions/node/*/bin/codex",
                ".local/share/pnpm/codex",
                ".bun/bin/codex",
            ),
        ),
        "codex_extension": None,
        "extension_codex_cli": None,
    }
    try:
        extension_dir = active_vscode_codex_extension()
    except FileNotFoundError:
        return versions

    package = read_json(extension_dir / "package.json", {})
    extension_version = package.get("version")
    versions["codex_extension"] = (
        str(extension_version) if extension_version else extension_dir.name
    )
    bundled_package = read_json(
        extension_dir / "bin" / "linux-x86_64" / "codex-package.json",
        {},
    )
    bundled_version = bundled_package.get("version")
    if bundled_version:
        versions["extension_codex_cli"] = str(bundled_version)
    return versions


def monitor_environment_versions() -> tuple[dict[str, dict[str, str | None]], ExtensionPatchResult | None]:
    """Record version changes and keep a newly installed extension compatible."""
    state = load_tool_state()
    previous = state.get("environment_versions")
    if not isinstance(previous, dict):
        previous = {}
    current = current_environment_versions()
    changes = {
        name: {"old": previous.get(name), "new": value}
        for name, value in current.items()
        if previous.get(name) != value
    }
    if changes:
        log(f"environment version change: {json.dumps(changes, ensure_ascii=False)}")

    patch_result = None
    patch_error = None
    try:
        # This is deliberately idempotent and runs on every version scan. It
        # also repairs a same-version extension reinstall that overwrote files.
        patch_result = patch_vscode_extension_history(verbose=False)
    except Exception as exc:  # noqa: BLE001
        patch_error = repr(exc)

    previous_error = state.get("extension_patch_error")
    state.update(
        {
            "environment_versions": current,
            "versions_checked_at": datetime.now().isoformat(timespec="seconds"),
            "extension_patch_status": (
                patch_result.status if patch_result else "error"
            ),
            "extension_patch_error": patch_error,
        }
    )
    save_tool_state(state)

    if patch_error and patch_error != previous_error:
        log(f"automatic extension history patch failed: {patch_error}")
    if patch_result and patch_result.changed:
        log(
            "automatic extension history patch applied "
            f"extension={patch_result.extension_dir.name}; restart VS Code required"
        )
    return changes, patch_result


def watch(
    interval: float,
    session_scan_interval: float,
    version_scan_interval: float,
    stable_key: str,
    target_provider: str,
) -> None:
    log(
        "watch start "
        f"interval={interval} session_scan_interval={session_scan_interval} "
        f"version_scan_interval={version_scan_interval} "
        f"key_fp={fingerprint(stable_key)}"
    )
    next_session_scan = 0.0
    next_version_scan = 0.0
    while True:
        try:
            monotonic_now = time.monotonic()
            include_sessions = monotonic_now >= next_session_scan
            apply_all(
                stable_key,
                target_provider,
                dry_run=False,
                backup=False,
                include_sessions=include_sessions,
                manage_auth=False,
                manage_config=False,
                live_safe_sessions=True,
            )
            if include_sessions:
                next_session_scan = monotonic_now + session_scan_interval
            if monotonic_now >= next_version_scan:
                monitor_environment_versions()
                next_version_scan = monotonic_now + version_scan_interval
        except Exception as exc:  # noqa: BLE001
            log(f"watch error: {exc!r}")
        time.sleep(interval)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)

    apply_parser = sub.add_parser("apply", help="Apply shared Codex history settings once")
    apply_parser.add_argument("--dry-run", action="store_true")
    apply_parser.add_argument("--target-provider")
    apply_parser.add_argument("--stable-api-key")
    apply_parser.add_argument(
        "--manage-auth",
        action="store_true",
        help="Replace auth.json with the stable API key (disabled by default)",
    )
    apply_parser.add_argument(
        "--manage-config",
        action="store_true",
        help="Replace the active provider config (disabled by default)",
    )
    apply_parser.add_argument(
        "--stable-api-key-mode",
        choices=["current", "state", "synthetic"],
        default="current",
        help="How to choose the stable outer API key when --stable-api-key is omitted",
    )

    status_parser = sub.add_parser("status", help="Print current shared-history status")
    status_parser.add_argument("--target-provider")
    install_parser = sub.add_parser("install-systemd", help="Install the safe history-only watcher")
    install_parser.add_argument("--target-provider")
    patch_parser = sub.add_parser(
        "patch-extension",
        help="Patch the VS Code modelProviders=null empty-history regression",
    )
    patch_parser.add_argument("--dry-run", action="store_true")

    watch_parser = sub.add_parser(
        "watch",
        help="Keep DB/session history metadata in one UI provider bucket",
    )
    watch_parser.add_argument("--interval", type=float, default=10.0)
    watch_parser.add_argument("--session-scan-interval", type=float, default=60.0)
    watch_parser.add_argument("--version-scan-interval", type=float, default=60.0)
    watch_parser.add_argument("--stable-api-key")
    watch_parser.add_argument("--target-provider", required=True)
    watch_parser.add_argument(
        "--stable-api-key-mode",
        choices=["current", "state", "synthetic"],
        default="state",
    )

    args = parser.parse_args()
    if args.command == "status":
        status(resolve_history_provider(args.target_provider))
        return 0
    if args.command == "install-systemd":
        install_systemd(args.target_provider)
        return 0
    if args.command == "patch-extension":
        patch_vscode_extension_history(args.dry_run)
        return 0
    if args.command == "apply":
        stable_key = resolve_stable_key(args.stable_api_key_mode, args.stable_api_key)
        target_provider = resolve_history_provider(args.target_provider)
        result = apply_all(
            stable_key,
            target_provider,
            dry_run=args.dry_run,
            manage_auth=args.manage_auth,
            manage_config=args.manage_config,
        )
        print_result(result, args.dry_run)
        return 0
    if args.command == "watch":
        stable_key = resolve_stable_key(args.stable_api_key_mode, args.stable_api_key)
        target_provider = resolve_history_provider(args.target_provider)
        watch(
            args.interval,
            args.session_scan_interval,
            args.version_scan_interval,
            stable_key,
            target_provider,
        )
        return 0
    parser.print_help()
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
