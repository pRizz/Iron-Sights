"""Tests for the update probe's runner (UPD-005 Tasks 1 and 2): its texts, command lines, cleaning
and how a case reads what it measured. The cases themselves need a Mac and a notarized probe.

They start nothing and need no Mac, so CI's tests job runs them on Linux.
"""
from concurrent.futures import Future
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
import update_probe_core as core  # noqa: E402
import update_probe_reading as reading  # noqa: E402

LINE = "version=1 pid=77 self=/A p/P.app verb=swap-bundle result=errno:13:EACCES ms=2\n"


class Texts(unittest.TestCase):
    def test_a_command_is_tab_separated_and_one_a_line(self):
        # Act
        text = core.command_text([("swap-bundle", "/a b/x.app", "/k"), ("verify", "/v.app")])

        # Assert
        self.assertEqual(text, "swap-bundle\t/a b/x.app\t/k\nverify\t/v.app\n")

    def test_a_field_that_would_split_a_command_is_refused(self):
        # Act and assert
        for field in ("/a\tb", "/a\nb"):
            with self.assertRaises(ValueError):
                core.command_text([("verify", field)])

    def test_a_report_line_is_read_into_its_fields(self):
        # Act and assert
        self.assertEqual(core.parse_report(LINE), [dict(version="1", pid="77", self="/A p/P.app",
                                                        verb="swap-bundle", result="errno:13:EACCES", ms="2")])

    def test_a_line_that_is_not_a_report_is_refused(self):
        # Act and assert
        with self.assertRaises(ValueError):
            core.parse_report(LINE + "version=1 pid=77\n")


class Starting(unittest.TestCase):
    def test_every_case_starts_the_probe_through_launch_services(self):
        # Act and assert
        self.assertEqual(core.open_args(Path("/x/P.app")), ["/usr/bin/open", "-g", "-n", "-W", "/x/P.app"])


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
        self.enterContext(mock.patch.object(core, "SUPPORT", self.support))
        self.folders = probe.Folders(root / "build", root / "build/work")

    def test_clean_removes_the_copies_the_image_and_the_folder(self):
        # Arrange
        copy = self.folders.work / "home" / probe.BUNDLE_NAME
        image = self.folders.build / probe.IMAGE_NAME
        watch = self.folders.work / "screen"
        copy.mkdir(parents=True)
        watch.mkdir()
        self.support.mkdir()
        image.touch()
        before = probe.left(self.folders)

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertEqual((set(before), probe.left(self.folders)), ({copy, image, watch, self.support}, []))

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


APP_INFO = '''"Iron Sights Update Probe" ASN:0x0-0x5a15a1:
    bundleID="io.github.prizz.iron-sights.update-probe"
    bundle path="/w/a b/P.app"
    executable path="/w/a b/P.app/Contents/MacOS/UpdateProbe"
    pid = 77 token=[sess=100002 pid=77 uid:501] type="Foreground" flavor=3 Version="2" fileType="APPL"
'''


class Reading(unittest.TestCase):
    def lines(self) -> list:
        return core.parse_report(LINE)

    def test_an_answer_is_the_result_and_its_time(self):
        # Act and assert
        self.assertEqual(probe.answer(self.lines(), "swap-bundle"), ("errno:13:EACCES", "2"))

    def test_a_command_with_no_line_has_no_answer(self):
        # Act and assert
        self.assertEqual(probe.answer(self.lines(), "verify"), probe.NO_ANSWER)

    def test_another_versions_line_is_not_the_answer(self):
        # Act and assert
        self.assertEqual(probe.answer(self.lines(), "swap-bundle", version="2"), probe.NO_ANSWER)

    def test_silence_is_neither_accepted_nor_refused(self):
        # Act and assert
        self.assertEqual((probe.accepted(probe.NO_ANSWER), probe.refused(probe.NO_ANSWER)), (False, False))

    def test_a_status_is_a_refusal(self):
        # Act and assert
        self.assertTrue(probe.refused(reading.Answer("status:-67054", "9")))

    def test_launch_services_record_is_read(self):
        # Act and assert
        self.assertEqual(reading.app_info(APP_INFO), reading.Seen("77", "/w/a b/P.app", "Foreground", "2"))

    def test_an_app_launch_services_does_not_know_is_nothing(self):
        # Act and assert
        self.assertIsNone(reading.app_info(""))


class Watching(unittest.TestCase):
    def test_a_record_that_comes_back_is_seen_again(self):
        # Arrange
        texts = [f'bundle path="{place}" pid = 7 type="Foreground" Version="{version}"'
                 for place, version in (("/old", 1), ("/old", 1), ("/new", 2), ("/old", 1))]
        # each look asks for the processes, then for the one's record; the last finds none running
        answers = iter([said for text in texts for said in ("7\n", text)] + [""])
        self.enterContext(mock.patch.object(core.package_macos.checks, "output",
                                            side_effect=lambda *_: mock.Mock(stdout=next(answers))))
        self.enterContext(mock.patch.object(core.time, "sleep"))
        first = Future()
        first.set_result(None)

        # Act
        seen = core.watch(first)

        # Assert
        self.assertEqual([record.bundle for record in seen], ["/old", "/new", "/old"])


class OpenedAgain(unittest.TestCase):
    APP = Path("/work/locked/P.app")

    def agrees(self, version: str, **started) -> bool | None:
        """Whether the row for APP, opened when VERSION is expected, agrees; STARTED is what start does."""
        with mock.patch.object(core, "start", **started):
            return probe.opened_again(self.APP, probe.Folders(Path("/build"), Path("/work")), version).agrees

    def line(self, version: str, path: str = "/work/locked/P.app") -> list:
        return [{"version": version, "self": path, "verb": "launched", "result": "ok"}]

    def test_silence_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees("2", return_value=[]), False)

    def test_an_app_that_does_not_start_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees("2", side_effect=probe.ProbeFailed("it had not exited")), False)

    def test_the_old_version_after_a_swap_that_worked_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees("2", return_value=self.line("1")), False)

    def test_another_path_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees("2", return_value=self.line("2", "/work/kept/P.app")), False)

    def test_the_expected_version_at_the_path_agrees(self):
        # Act and assert
        self.assertIs(self.agrees("2", return_value=self.line("2")), True)

    def test_after_a_refused_swap_the_old_version_agrees(self):
        # Act and assert
        self.assertIs(self.agrees("1", return_value=self.line("1")), True)


class Tables(unittest.TestCase):
    def rows(self) -> list:
        return [probe.Row("one", "ok", "-", "ok", True), probe.Row("two", "no answer", "-", "ok", False),
                probe.Row("three", "status:1", "-", "recorded", None)]

    def test_only_a_row_against_the_design_is_a_problem(self):
        # Act
        problems = reading.disagreements(self.rows())

        # Assert
        self.assertEqual(problems, ["two: the design expects ok; the probe: no answer; the system: -"])

    def test_a_table_says_how_each_row_stands(self):
        # Act
        endings = [line.split(" | ")[-1] for line in reading.table(self.rows()).splitlines()[2:]]

        # Assert
        self.assertEqual(endings, ["yes |", "NO |", "recorded |"])


class ReadOnly(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name) / "locked"
        self.folder.mkdir(mode=0o755)

    def mode(self) -> int:
        return self.folder.stat().st_mode & 0o777

    def test_the_folder_refuses_writes_meanwhile(self):
        # Act and assert
        with probe.read_only(self.folder):
            self.assertEqual(self.mode(), 0o555)

    def test_the_mode_comes_back_when_the_case_fails(self):
        # Act
        with self.assertRaises(probe.ProbeFailed), probe.read_only(self.folder):
            raise probe.ProbeFailed("the case failed")

        # Assert
        self.assertEqual(self.mode(), 0o755)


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

    def test_a_session_case_needs_no_leave(self):
        # Act and assert
        for name in ("launched", "home", "unwritable", "verify", "moved-start"):
            self.assertFalse(probe.CASES[name].applications)

    def test_what_the_probe_said_is_shown_when_a_case_breaks_off(self):
        # Arrange
        measure = mock.Mock(side_effect=probe.ProbeFailed("it had not exited"))
        folders, shown = probe.Folders(Path("/build"), Path("/work")), io.StringIO()
        self.enterContext(mock.patch.object(core, "SUPPORT", Path("/no such folder")))
        self.enterContext(mock.patch.object(probe, "report_text", return_value=LINE))

        # Act
        with mock.patch.dict(probe.CASES, {"breaks": probe.Case(measure, applications=False)}):
            with contextlib.redirect_stdout(shown), self.assertRaises(probe.ProbeFailed):
                probe.run_case("breaks", folders, applications=False)

        # Assert
        self.assertEqual(shown.getvalue(), LINE)


if __name__ == "__main__":
    unittest.main()
