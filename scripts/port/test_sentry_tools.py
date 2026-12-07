"""ROM-free checks of Sentry artifact integrity and public configuration."""
import importlib.util
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location("sentry_tools", Path(__file__).with_name("sentry_tools.py"))
tools = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tools)


class SentryTools(unittest.TestCase):
    def cli_fixture(self, work, data):
        filename, name = tools.cli_asset()
        target = work / name
        config = dict(tools.CONFIG, cli_sha256={filename: tools.hashlib.sha256(data).hexdigest()})
        return target, filename, config

    def test_valid_cli_cache_needs_no_github_api_or_download(self):
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary)
            target, _, config = self.cli_fixture(work, b"verified CLI")
            target.write_bytes(b"verified CLI")
            with patch.dict(tools.CONFIG, config), patch.object(tools.urllib.request, "urlopen") as download:
                self.assertEqual(tools.cli(work), target)
                download.assert_not_called()

    def test_corrupt_cli_cache_uses_pinned_direct_download(self):
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary)
            target, filename, config = self.cli_fixture(work, b"verified CLI")
            target.write_bytes(b"tampered")
            with patch.dict(tools.CONFIG, config), patch.object(tools.urllib.request, "urlopen", return_value=io.BytesIO(b"verified CLI")) as download:
                self.assertEqual(tools.cli(work).read_bytes(), b"verified CLI")
                download.assert_called_once_with(
                    f"https://github.com/getsentry/sentry-cli/releases/download/{config['cli_version']}/{filename}", timeout=60)

    def test_cli_download_checksum_mismatch_is_rejected_without_execution(self):
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary)
            target, _, config = self.cli_fixture(work, b"verified CLI")
            with patch.dict(tools.CONFIG, config), patch.object(tools.urllib.request, "urlopen", return_value=io.BytesIO(b"tampered")):
                with self.assertRaisesRegex(ValueError, "checksum mismatch"):
                    tools.cli(work)
                self.assertFalse(target.exists())

    def test_cli_rejects_malformed_pin_without_network(self):
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary)
            _, filename, config = self.cli_fixture(work, b"verified CLI")
            config["cli_sha256"][filename] = "invalid"
            with patch.dict(tools.CONFIG, config), patch.object(tools.urllib.request, "urlopen") as download:
                with self.assertRaisesRegex(ValueError, "pinned SHA256"):
                    tools.cli(work)
                download.assert_not_called()

    def test_the_cli_asset_follows_the_host(self):
        # Act / Assert: a Mac gets the macOS binary, not the Linux one os.name would choose
        self.assertEqual(tools.cli_asset("darwin"), ("sentry-cli-Darwin-universal", "sentry-cli"))
        self.assertEqual(tools.cli_asset("win32"), ("sentry-cli-Windows-x86_64.exe", "sentry-cli.exe"))
        self.assertEqual(tools.cli_asset("linux"), ("sentry-cli-Linux-x86_64", "sentry-cli"))

    def test_every_cli_asset_is_pinned(self):
        # Act
        pins = {tools.cli_asset(host)[0]: tools.CONFIG["cli_sha256"].get(tools.cli_asset(host)[0], "")
                for host in ("darwin", "win32", "linux")}
        # Assert
        self.assertTrue(all(tools.re.fullmatch(r"[0-9a-f]{64}", pin) for pin in pins.values()), pins)

    def test_source_count_counts_only_the_trees_sources(self):
        # Arrange
        root = "/work/Iron-Sights"
        names = ["manifest.json", f"files{root}/src/game/front.c", f"files{root}/port/src/main.c",
                 f"files{root}/build/mac/release/generated/x.h",
                 "files/Applications/Xcode.app/Contents/Developer/usr/include/stdio.h"]
        # Act
        count = tools.source_count(names, Path(root))
        # Assert
        self.assertEqual(count, 2)

    def test_header_escapes_public_dsn(self):
        # Arrange
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "generated/config.h"
            # Act
            tools.header(output, "http://public@127.0.0.1:1234/1")
            # Assert
            self.assertIn('"http://public@127.0.0.1:1234/1"', output.read_text())

    def test_header_rejects_arbitrary_plain_http_destination(self):
        # Arrange
        with tempfile.TemporaryDirectory() as temporary:
            # Act / Assert
            with self.assertRaises(ValueError):
                tools.header(Path(temporary) / "config.h", "http://untrusted.example/1")

    def test_stage_rejects_changed_runtime_bytes(self):
        # Arrange
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary) / "sdk"
            source.mkdir()
            info = dict(sdk_commit=tools.CONFIG["sdk_commit"], architecture="x86", sha256={})
            for name in tools.RUNTIME_FILES:
                (source / name).write_bytes(b"runtime")
                info["sha256"][name] = tools.hashlib.sha256(b"runtime").hexdigest()
            (source / "sentry-build.json").write_text(json.dumps(info))
            (source / "sentry.dll").write_bytes(b"tampered")
            # Act / Assert
            with self.assertRaisesRegex(ValueError, "hash mismatch"):
                tools.stage(source, Path(temporary) / "player")

    def test_stage_rejects_wrong_sdk_revision(self):
        # Arrange
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary)
            (source / "sentry-build.json").write_text(json.dumps(dict(sdk_commit="wrong", architecture="x86")))
            # Act / Assert
            with self.assertRaisesRegex(ValueError, "pinned"):
                tools.stage(source, source / "player")

    def test_stage_rejects_a_runtime_of_another_architecture(self):
        # Arrange: an x64 runtime staged as the default x86 one
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary)
            info = dict(sdk_commit=tools.CONFIG["sdk_commit"], architecture="x64", sha256={})
            (source / "sentry-build.json").write_text(json.dumps(info))
            # Act / Assert
            with self.assertRaisesRegex(ValueError, "pinned x86 SDK"):
                tools.stage(source, source / "player")

    def test_stage_copies_an_x64_runtime_asked_for_by_architecture(self):
        # Arrange
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary) / "sdk"
            source.mkdir()
            info = dict(sdk_commit=tools.CONFIG["sdk_commit"], architecture="x64", sha256={})
            for name in tools.RUNTIME_FILES:
                (source / name).write_bytes(b"runtime")
                info["sha256"][name] = tools.hashlib.sha256(b"runtime").hexdigest()
            (source / "sentry-build.json").write_text(json.dumps(info))
            (source / "Sentry-LICENSE.txt").write_text("license")
            # Act
            tools.stage(source, Path(temporary) / "player", "x64")
            # Assert
            self.assertEqual((Path(temporary) / "player" / "sentry.dll").read_bytes(), b"runtime")


if __name__ == "__main__":
    unittest.main()
