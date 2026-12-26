"""Tests for the update probe's runner (UPD-005 Task 1): its texts, command lines and cleaning.

They start nothing and need no Mac, so CI's tests job runs them on Linux.
"""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos_checks as checks  # noqa: E402  (beside this file)
import update_probe as probe  # noqa: E402

LINE = "version=1 pid=77 self=/A p/P.app verb=swap-bundle result=errno:13:EACCES ms=2\n"


class Texts(unittest.TestCase):
    def test_a_command_is_tab_separated_and_one_a_line(self):
        # Act
        text = probe.command_text([("swap-bundle", "/a b/x.app", "/k"), ("verify", "/v.app")])

        # Assert
        self.assertEqual(text, "swap-bundle\t/a b/x.app\t/k\nverify\t/v.app\n")

    def test_a_field_that_would_split_a_command_is_refused(self):
        # Act and assert
        for field in ("/a\tb", "/a\nb"):
            with self.assertRaises(ValueError):
                probe.command_text([("verify", field)])

    def test_a_report_line_is_read_into_its_fields(self):
        # Act and assert
        self.assertEqual(probe.parse_report(LINE), [dict(version="1", pid="77", self="/A p/P.app",
                                                         verb="swap-bundle", result="errno:13:EACCES", ms="2")])

    def test_a_line_that_is_not_a_report_is_refused(self):
        # Act and assert
        with self.assertRaises(ValueError):
            probe.parse_report(LINE + "version=1 pid=77\n")

    def test_the_quarantine_value_is_a_browser_download(self):
        # Act and assert
        self.assertEqual(probe.quarantine_value(0x65000000), "0083;65000000;Safari;")


class Starting(unittest.TestCase):
    def test_every_case_starts_the_probe_through_launch_services(self):
        # Act and assert
        self.assertEqual(probe.open_args(Path("/x/P.app")), ["/usr/bin/open", "-g", "-n", "-W", "/x/P.app"])


class Bundle(unittest.TestCase):
    def test_the_probe_is_never_the_game(self):
        # Act and assert
        self.assertNotEqual(probe.IDENTIFIER, checks.IDENTIFIER)
        self.assertNotEqual(probe.BUNDLE_NAME, checks.BUNDLE_NAME)

    def test_the_probe_stays_out_of_the_dock_until_it_is_told(self):
        # Act and assert
        self.assertIs(probe.info_plist(1, "26.0")["LSUIElement"], True)

    def test_the_bundle_names_its_version_and_identifier(self):
        # Act
        plist = probe.info_plist(2, "26.0")

        # Assert
        self.assertEqual((plist["CFBundleShortVersionString"], plist["CFBundleIdentifier"]),
                         ("2", "io.github.prizz.iron-sights.update-probe"))


class Cleaning(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        self.support = root / "support"
        self.enterContext(mock.patch.object(probe, "SUPPORT", self.support))
        self.folders = probe.Folders(root / "build", root / "build/work")

    def test_clean_removes_the_copies_the_image_and_the_folder(self):
        # Arrange
        copy = self.folders.work / "home" / probe.BUNDLE_NAME
        image = self.folders.build / probe.IMAGE_NAME
        copy.mkdir(parents=True)
        self.support.mkdir()
        image.touch()
        before = probe.left(self.folders)

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertEqual((set(before), probe.left(self.folders)), ({copy, image, self.support}, []))

    def test_what_a_swap_kept_under_another_name_is_left(self):
        # Arrange
        bundle, contents = self.folders.work / "a/kept/Contents", self.folders.work / "b/kept"
        for folder in (bundle, contents):
            (folder / "MacOS").mkdir(parents=True)
            (folder / "MacOS" / probe.EXECUTABLE).touch()

        # Act and assert
        self.assertEqual(probe.left(self.folders), [bundle, contents])

    def test_clean_keeps_the_builds_and_other_files(self):
        # Arrange
        build = self.folders.build / "v1" / probe.BUNDLE_NAME
        other = self.folders.work / checks.BUNDLE_NAME
        build.mkdir(parents=True)
        other.mkdir(parents=True)

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertTrue(build.is_dir() and other.is_dir())


if __name__ == "__main__":
    unittest.main()
