"""Tests for the update probe's runner (UPD-005 Task 1): its texts, command lines and cleaning.

They start nothing and need no Mac, so CI's tests job runs them on Linux.
"""
import contextlib
import io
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

    def kept_by_swaps(self) -> list:
        """What the two swaps keep under another name: a bundle, and a bundle's Contents."""
        bundle, contents = self.folders.work / "a/kept", self.folders.work / "b/kept"
        for folder in (bundle / "Contents", contents):
            (folder / "MacOS").mkdir(parents=True)
            (folder / "MacOS" / probe.EXECUTABLE).touch()
        return [bundle, contents]

    def make_build(self) -> Path:
        build = self.folders.build / "v1" / probe.BUNDLE_NAME
        build.mkdir(parents=True)
        return build

    def test_what_a_swap_kept_under_another_name_is_left(self):
        # Arrange
        kept = self.kept_by_swaps()

        # Act and assert
        self.assertEqual(probe.left(self.folders), kept)

    def test_clean_removes_the_whole_of_what_a_swap_kept(self):
        # Arrange
        kept = self.kept_by_swaps()

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertEqual([path for path in kept if path.exists()], [])

    def test_contents_loose_in_the_work_folder_do_not_take_the_folder_along(self):
        # Arrange
        contents = self.folders.work / "Contents"
        (contents / "MacOS").mkdir(parents=True)
        (contents / "MacOS" / probe.EXECUTABLE).touch()

        # Act and assert
        self.assertEqual(probe.left(self.folders), [contents])

    def test_an_emptied_bundle_is_left_until_clean(self):
        # Arrange
        shell = self.folders.work / "e/to.app"
        shell.mkdir(parents=True)
        before = probe.left(self.folders)

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertEqual((before, shell.exists(), probe.left(self.folders)), ([shell], False, []))

    def test_empty_folders_outside_the_build_folder_are_not_the_probes(self):
        # Arrange
        elsewhere = self.folders.build.parent / "elsewhere"
        (elsewhere / "empty").mkdir(parents=True)

        # Act and assert
        self.assertEqual(probe.left(probe.Folders(self.folders.build, elsewhere)), [])

    def test_clean_keeps_the_builds_and_other_files(self):
        # Arrange
        build = self.make_build()
        other = self.folders.work / checks.BUNDLE_NAME / "file"
        other.parent.mkdir(parents=True)
        other.touch()

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertTrue(build.is_dir() and other.is_file())

    def test_clean_all_removes_the_builds(self):
        # Arrange
        build = self.make_build()

        # Act
        probe.clean(self.folders, builds=True)

        # Assert
        self.assertFalse(build.exists())

    def test_the_check_counts_a_build_only_with_all(self):
        # Arrange
        self.make_build()

        # Act
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            statuses = [probe.clean_main(self.folders, check=True, builds=builds) for builds in (False, True)]

        # Assert
        self.assertEqual(statuses, [0, 1])


class Leave(unittest.TestCase):
    def test_a_case_that_writes_to_applications_needs_the_owners_leave(self):
        # Arrange
        measure = mock.Mock(return_value=[])
        folders = probe.Folders(Path("/build"), Path("/work"))

        # Act
        with mock.patch.dict(probe.CASES, {"writes": probe.Case(measure, applications=True)}):
            with self.assertRaisesRegex(probe.ProbeFailed, "--applications.*owner's leave"):
                probe.run_case("writes", folders, applications=False)

        # Assert
        measure.assert_not_called()

    def test_launched_needs_no_leave(self):
        # Act and assert
        self.assertFalse(probe.CASES["launched"].applications)


if __name__ == "__main__":
    unittest.main()
