"""UPD-008: the Windows and Linux packagers refuse an updater test build by its bytes.

Beside test_distribution.py, whose stand-in build trees it uses; the Mac's packager has its cases
in test_package_macos_updater.py.
"""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0,str(Path(__file__).resolve().parent))
import test_distribution as distribution  # noqa: E402  (beside this file)

ROOT=distribution.ROOT

# The name only a test build's program holds (UPD-008).
TEST_SWITCH=b"\0GE_UPDATE_TEST_DOWNLOADS\0"


class UpdaterTestBuilds(unittest.TestCase):
    """UPD-008: a test build is refused by its bytes, since a CMake cache can be absent or say anything."""

    def linux_tree(self,root,game_bytes):
        build=root/"build";(build/"generated").mkdir(parents=True)
        (build/"CMakeCache.txt").write_text("GE_UPDATE_TEST:BOOL=OFF\nGE_VIDEO:BOOL=ON\n")
        (build/"IronSights").write_bytes(b"\x7fELF\x02\x01\x01"+bytes(11)+b"\x3e\x00"+game_bytes)
        (build/"generated/build-info.json").write_text(json.dumps({"architecture":"x86_64"}))
        return build

    def windows_tree(self,root,game_bytes):
        build=root/"build";(build/"generated").mkdir(parents=True)
        (build/"generated/build-info.json").write_text(json.dumps(distribution.build_info.metadata(root,{"SOURCE_DATE_EPOCH":"0"})))
        distribution.windows_build(build)
        (build/"CMakeCache.txt").write_text("GE_UPDATE_TEST:BOOL=OFF\n")
        (build/"IronSights.exe").write_bytes(distribution.pe_stub(0x14C)+game_bytes)
        license=root/"SDL-LICENSE";license.write_text("license fixture")
        return build,license

    def test_the_helper_finds_the_test_switch_in_a_games_bytes(self):
        with tempfile.TemporaryDirectory() as folder:
            for data,expected in ((b"a game"+TEST_SWITCH,True),(b"a game GE_UPDATE_TEST_BUILD",False)):
                with self.subTest(expected=expected):
                    # Arrange
                    game=Path(folder)/"game";game.write_bytes(data)
                    # Act, Assert
                    self.assertIs(distribution.linux_packager.holds_update_test_switch(game),expected)

    def test_the_linux_packager_refuses_a_game_holding_the_test_switch(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root=Path(folder);build=self.linux_tree(root,TEST_SWITCH);out=root/"dist"
            # Act, Assert
            with self.assertRaisesRegex(ValueError,"IronSights is an updater test build.*never shipped"):
                distribution.linux_packager.package(build,out,arch="x86_64")
            self.assertFalse(out.exists())

    def test_the_windows_packager_refuses_a_game_holding_the_test_switch(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root=Path(folder);build,license=self.windows_tree(root,TEST_SWITCH);out=root/"dist"
            # Act, Assert
            with self.assertRaisesRegex(ValueError,"IronSights.exe is an updater test build.*never shipped"):
                distribution.packager.package(build,out,sdl_license=license)
            self.assertFalse(out.exists())

    def test_the_linux_packager_refuses_a_game_it_cannot_read(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root=Path(folder);build=self.linux_tree(root,b"");out=root/"dist"
            denied=PermissionError(13,"Permission denied")
            # Act, Assert
            with mock.patch.object(distribution.linux_packager,"holds_update_test_switch",side_effect=denied), \
                    self.assertRaisesRegex(ValueError,"cannot be read.*updater test build: Permission denied"):
                distribution.linux_packager.package(build,out,arch="x86_64")
            self.assertFalse(out.exists())

    def test_the_windows_packager_refuses_a_game_it_cannot_read(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root=Path(folder);build,license=self.windows_tree(root,b"");out=root/"dist"
            read=Path.read_bytes
            def denied(path):
                if path.name=="IronSights.exe":
                    raise PermissionError(13,"Permission denied")
                return read(path)
            # Act, Assert
            with mock.patch.object(Path,"read_bytes",denied), \
                    self.assertRaisesRegex(ValueError,"cannot be read.*updater test build: Permission denied"):
                distribution.packager.package(build,out,sdl_license=license)
            self.assertFalse(out.exists())

    def test_the_switch_is_in_the_updaters_source_and_no_other(self):
        # Act
        holders=[path.name for folder in ("port","src") for path in (ROOT/folder).rglob("*.c*")
                 if path.is_file() and b"GE_UPDATE_TEST_DOWNLOADS" in path.read_bytes()]
        # Assert
        self.assertEqual(holders,["port_update_startup.c"])


if __name__ == "__main__":
    unittest.main()
