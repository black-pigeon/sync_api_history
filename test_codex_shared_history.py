import json
import io
import os
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest import mock

import codex_shared_history as sync


class SessionRewriteTests(unittest.TestCase):
    def make_rollout(self, provider: str) -> tuple[tempfile.TemporaryDirectory, Path]:
        temporary = tempfile.TemporaryDirectory()
        path = Path(temporary.name) / "rollout.jsonl"
        records = [
            {
                "timestamp": "2026-07-17T00:00:00Z",
                "type": "session_meta",
                "payload": {
                    "cwd": "/tmp/中文目录",
                    "note": 'escaped JSON: "model_provider":"do-not-touch"',
                    "model_provider": provider,
                },
            },
            {"type": "response_item", "payload": {"text": "保留正文"}},
        ]
        path.write_text(
            "".join(json.dumps(record, ensure_ascii=False) + "\n" for record in records),
            encoding="utf-8",
        )
        return temporary, path

    def test_equal_length_provider_is_rewritten_in_place(self) -> None:
        temporary, path = self.make_rollout("custom")
        self.addCleanup(temporary.cleanup)
        inode = path.stat().st_ino

        self.assertTrue(sync.rewrite_session_file(path, "OpenAI", False, live_safe=True))

        self.assertEqual(path.stat().st_ino, inode)
        self.assertEqual(sync.session_provider(path), "OpenAI")
        self.assertIn("保留正文", path.read_text(encoding="utf-8"))

    def test_live_watcher_defers_different_length_provider(self) -> None:
        temporary, path = self.make_rollout("x")
        self.addCleanup(temporary.cleanup)
        sync.TOOL_LOG = Path(temporary.name) / "watch.log"

        self.assertFalse(sync.rewrite_session_file(path, "OpenAI", False, live_safe=True))
        self.assertEqual(sync.session_provider(path), "x")

    def test_offline_rewrite_supports_different_lengths(self) -> None:
        temporary, path = self.make_rollout("x")
        self.addCleanup(temporary.cleanup)

        self.assertTrue(sync.rewrite_session_file(path, "OpenAI", False))

        self.assertEqual(sync.session_provider(path), "OpenAI")
        self.assertIn("保留正文", path.read_text(encoding="utf-8"))

    def test_live_watcher_rewrites_quiescent_different_length_provider(self) -> None:
        temporary, path = self.make_rollout("right_code")
        self.addCleanup(temporary.cleanup)
        sync.TOOL_LOG = Path(temporary.name) / "watch.log"
        old_mtime = path.stat().st_mtime - sync.LIVE_SESSION_GRACE_SECONDS - 1
        os.utime(path, (old_mtime, old_mtime))

        self.assertTrue(sync.rewrite_session_file(path, "custom", False, live_safe=True))

        self.assertEqual(sync.session_provider(path), "custom")


class ProviderResolutionTests(unittest.TestCase):
    def test_stale_saved_provider_does_not_override_routing_provider(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        (root / "config.toml").write_text(
            'model_provider = "custom"\n\n[model_providers.custom]\nname = "Proxy"\n',
            encoding="utf-8",
        )
        old_home = sync.CODEX_HOME
        sync.CODEX_HOME = root
        self.addCleanup(setattr, sync, "CODEX_HOME", old_home)

        self.assertEqual(sync.resolve_history_provider(None), "custom")

    def test_unconfigured_provider_is_rejected(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        (root / "config.toml").write_text(
            'model_provider = "custom"\n\n[model_providers.custom]\nname = "Proxy"\n',
            encoding="utf-8",
        )
        old_home = sync.CODEX_HOME
        sync.CODEX_HOME = root
        self.addCleanup(setattr, sync, "CODEX_HOME", old_home)

        with self.assertRaisesRegex(ValueError, "OpenAI.*not configured"):
            sync.resolve_history_provider("OpenAI")


class ExtensionPatchTests(unittest.TestCase):
    def make_extension(self) -> tuple[tempfile.TemporaryDirectory, Path]:
        temporary = tempfile.TemporaryDirectory()
        root = Path(temporary.name)
        extension = root / "openai.chatgpt-26.707.91948-linux-x64"
        (extension / "out").mkdir(parents=True)
        (extension / "webview" / "assets").mkdir(parents=True)
        (extension / "package.json").write_text("{}\n", encoding="utf-8")
        (extension / "out" / "extension.js").write_bytes(
            b"a sourceKinds:Sh b sourceKinds:Sh "
            b"modelProviders:e?[vx]:null c"
        )
        (extension / "webview" / "assets" / "app-server-manager-signals-test.js").write_bytes(
            b"sourceKinds:r=p sourceKinds:p x sourceKinds:p "
            b"modelProviders:null modelProviders:null modelProviders:null "
            b"modelProviders:null modelProviders:null"
        )
        return temporary, root

    def test_extension_patch_is_backed_up_and_idempotent(self) -> None:
        temporary, root = self.make_extension()
        self.addCleanup(temporary.cleanup)
        old_root = sync.VSCODE_EXTENSIONS_HOME
        sync.VSCODE_EXTENSIONS_HOME = root
        self.addCleanup(setattr, sync, "VSCODE_EXTENSIONS_HOME", old_root)

        with redirect_stdout(io.StringIO()):
            sync.patch_vscode_extension_history()
            sync.patch_vscode_extension_history()

        extension = next(root.iterdir())
        self.assertIn(
            b"modelProviders:e?[vx]:[]",
            (extension / "out" / "extension.js").read_bytes(),
        )
        webview = next((extension / "webview" / "assets").glob("app-server-manager-*.js"))
        self.assertEqual(webview.read_bytes().count(b"modelProviders:[]"), 5)
        self.assertTrue((extension / ".codex-shared-history-patch.json").exists())
        marker = json.loads(
            (extension / ".codex-shared-history-patch.json").read_text(encoding="utf-8")
        )
        self.assertEqual(marker["patch_version"], 3)
        self.assertEqual(
            len(list(extension.rglob("*.bak-codex-history-*"))),
            2,
        )

    def test_extension_patch_upgrades_previous_source_kinds_patch(self) -> None:
        temporary, root = self.make_extension()
        self.addCleanup(temporary.cleanup)
        extension = next(root.iterdir())
        extension_js = extension / "out" / "extension.js"
        webview = next((extension / "webview" / "assets").glob("app-server-manager-*.js"))
        extension_js.write_bytes(
            extension_js.read_bytes().replace(b"sourceKinds:Sh", b"sourceKinds:null")
        )
        webview.write_bytes(
            webview.read_bytes()
            .replace(b"sourceKinds:r=p", b"sourceKinds:r=null")
            .replace(b"sourceKinds:p", b"sourceKinds:null")
        )
        (extension / ".codex-shared-history-patch.json").write_text(
            json.dumps({"patched": True}) + "\n", encoding="utf-8"
        )
        old_root = sync.VSCODE_EXTENSIONS_HOME
        sync.VSCODE_EXTENSIONS_HOME = root
        self.addCleanup(setattr, sync, "VSCODE_EXTENSIONS_HOME", old_root)

        with redirect_stdout(io.StringIO()):
            sync.patch_vscode_extension_history()

        self.assertIn(b"modelProviders:e?[vx]:[]", extension_js.read_bytes())
        self.assertNotIn(b"modelProviders:null", webview.read_bytes())

    def test_extension_patch_tolerates_new_minifier_variable_names(self) -> None:
        temporary, root = self.make_extension()
        self.addCleanup(temporary.cleanup)
        extension = next(root.iterdir())
        extension_js = extension / "out" / "extension.js"
        extension_js.write_bytes(
            extension_js.read_bytes().replace(
                b"modelProviders:e?[vx]:null",
                b"modelProviders:e?[h_]:null",
            )
        )
        old_root = sync.VSCODE_EXTENSIONS_HOME
        sync.VSCODE_EXTENSIONS_HOME = root
        self.addCleanup(setattr, sync, "VSCODE_EXTENSIONS_HOME", old_root)

        with redirect_stdout(io.StringIO()):
            result = sync.patch_vscode_extension_history()

        self.assertEqual(result.status, "applied")
        self.assertIn(b"modelProviders:e?[h_]:[]", extension_js.read_bytes())


class VersionMonitorTests(unittest.TestCase):
    def test_version_change_is_recorded_and_extension_patch_runs(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        old_state = sync.STATE_FILE
        old_log = sync.TOOL_LOG
        sync.STATE_FILE = root / "state.json"
        sync.TOOL_LOG = root / "watch.log"
        self.addCleanup(setattr, sync, "STATE_FILE", old_state)
        self.addCleanup(setattr, sync, "TOOL_LOG", old_log)
        sync.write_json_atomic(
            sync.STATE_FILE,
            {"environment_versions": {"vscode": "code 1.0"}},
        )
        versions = {
            "vscode": "code 2.0",
            "codex_cli": "codex-cli 3.0",
            "codex_extension": "4.0",
            "extension_codex_cli": "5.0",
        }
        patch_result = sync.ExtensionPatchResult(root / "extension", "already-applied")

        with mock.patch.object(
            sync,
            "current_environment_versions",
            return_value=versions,
        ):
            with mock.patch.object(
                sync,
                "patch_vscode_extension_history",
                return_value=patch_result,
            ) as patch:
                changes, result = sync.monitor_environment_versions()

        self.assertEqual(changes["vscode"], {"old": "code 1.0", "new": "code 2.0"})
        self.assertIs(result, patch_result)
        patch.assert_called_once_with(verbose=False)
        state = sync.read_json(sync.STATE_FILE, {})
        self.assertEqual(state["environment_versions"], versions)
        self.assertEqual(state["extension_patch_status"], "already-applied")

if __name__ == "__main__":
    unittest.main()
