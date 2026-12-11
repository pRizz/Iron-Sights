"""Tests for tvos_no_rom.py (TV-005 Task 2) against tvos_sim_testkit's stand-in simulator.

    python3 scripts/port/test_tvos_no_rom.py
"""
import os
from pathlib import Path
import plistlib
import shutil
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
from tvos_sim_testkit import FakeSimulator  # noqa: E402
import tvos_build  # noqa: E402
import tvos_sim  # noqa: E402
import tvos_no_rom  # noqa: E402

NO_ROM = "ge: romdata: NO ROM - tried argv[1], GE_ROM"


class NoRomTests(unittest.TestCase):
    def setUp(self):
        self.folder = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.folder)
        settle = mock.patch.object(tvos_build, "UNINSTALL_SETTLE_SECONDS", 0)
        settle.start()
        self.addCleanup(settle.stop)

    def stand_in(self, body: str) -> Path:
        game = self.folder / "IronSights"
        game.write_text(f"#!/bin/sh\n{body}\n")
        game.chmod(0o755)
        return game

    def app(self) -> Path:
        bundle = self.folder / "IronSights.app"
        bundle.mkdir()
        (bundle / "Info.plist").write_bytes(plistlib.dumps({"CFBundleIdentifier": "org.example.sights"}))
        return bundle

    def test_headless_stops_by_name(self):
        # Arrange
        game = self.stand_in(f"echo '{NO_ROM}' >&2; exit 3")
        with FakeSimulator():
            # Act
            line = tvos_no_rom.check_headless(game)
        # Assert
        self.assertIn("OK: stopped without a ROM", line)

    def test_crash_is_a_failure(self):
        # Arrange
        game = self.stand_in(f"echo '{NO_ROM}' >&2; kill -SEGV $$")
        with FakeSimulator():
            # Act / Assert
            with self.assertRaisesRegex(tvos_no_rom.NoRomError, "signal 11"):
                tvos_no_rom.check_headless(game)

    def test_wrong_message_is_a_failure(self):
        # Arrange
        game = self.stand_in("echo 'ge: something else' >&2; exit 3")
        with FakeSimulator():
            # Act / Assert
            with self.assertRaisesRegex(tvos_no_rom.NoRomError, "lacks"):
                tvos_no_rom.check_headless(game)

    def test_rom_variable_never_passed(self):
        # Arrange
        game = self.stand_in(f"echo '{NO_ROM}' >&2; exit 3")
        with FakeSimulator() as simulator, mock.patch.dict(os.environ, {"GE_ROM": "/somewhere/rom.z64"}):
            # Act
            tvos_no_rom.check_headless(game)
            env = simulator.spawns()[-1]["env"]
        # Assert
        self.assertEqual(("GE_ROM" in env, env.get("GE_NOMSGBOX")), (False, "1"))

    def test_app_stops_by_name(self):
        # Arrange
        bundle = self.app()
        with FakeSimulator() as simulator, mock.patch.dict(os.environ, {"FAKE_LAUNCH_OUTPUT": NO_ROM + "\n"}):
            # Act
            line = tvos_no_rom.check_app(bundle)
            verbs = [spawn["argv"][1] for spawn in simulator.spawns()]
        # Assert
        self.assertEqual((line.startswith("OK: stopped without a ROM"), verbs[0], "uninstall" in verbs),
                         (True, "install", True))

    def test_app_uninstalled_after_failed_launch(self):
        # Arrange
        bundle = self.app()
        with FakeSimulator() as simulator, mock.patch.dict(os.environ, {"FAKE_LAUNCH_EXIT": "1"}):
            # Act
            with self.assertRaises(tvos_no_rom.NoRomError):
                tvos_no_rom.check_app(bundle)
            verbs = [spawn["argv"][1] for spawn in simulator.spawns()]
        # Assert
        self.assertIn("uninstall", verbs)

    def test_app_waits_until_the_uninstall_is_done(self):
        # Arrange
        bundle = self.app()
        with FakeSimulator() as simulator, mock.patch.dict(os.environ, {"FAKE_LAUNCH_OUTPUT": NO_ROM + "\n"}):
            # Act
            tvos_no_rom.check_app(bundle)
            verbs = [spawn["argv"][1] for spawn in simulator.spawns()]
        # Assert
        self.assertEqual(verbs[-2:], ["uninstall", "get_app_container"])

    def test_app_uninstalled_after_failed_install(self):
        # Arrange
        bundle = self.app()
        with FakeSimulator() as simulator, mock.patch.dict(os.environ, {"FAKE_INSTALL_EXIT": "1"}):
            # Act
            with self.assertRaises(tvos_sim.SimulatorError):
                tvos_no_rom.check_app(bundle)
            verbs = [spawn["argv"][1] for spawn in simulator.spawns()]
        # Assert
        self.assertEqual(verbs[-2:], ["uninstall", "get_app_container"])


if __name__ == "__main__":
    unittest.main()
