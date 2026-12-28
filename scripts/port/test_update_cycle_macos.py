"""ROM-free checks of update_cycle.py's Mac leg (FORK-095, UPD-008): layouts, verdicts, what it refuses
and how a run ends. The download, the game and every Mac tool are stood in for."""
import contextlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos_archive as archive_form  # noqa: E402  (beside this file)
import update_cycle  # noqa: E402
import update_cycle_checks as checks  # noqa: E402
import update_cycle_macos as mac  # noqa: E402
from test_update_cycle import AUTOMATIC_LOG, MAC, NOTIFY_LOG, ROM, TAG, app_files  # noqa: E402


def completed(status=0, out="", err=""):
    return subprocess.CompletedProcess([], status, out, err)


@unittest.skipIf(os.name == "nt", "Windows has no executable bit or pwd, and runs no Mac case")
class MacCase(unittest.TestCase):
    """A Mac case laid out from release 100, with no Mac tool run."""

    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.work = Path(temporary.name).resolve()
        self.case = self.work / "cases" / f"{MAC}-automatic"
        self.app = self.case / "game/Iron Sights.app"

    def lay_out(self, mode="automatic"):
        data = archive_form.update_archive_bytes(app_files(100))
        return checks.lay_out(self.case, MAC, mode, "m.tar.gz", data, ROM, 100)

    def install(self, build):
        for name, (data, _) in app_files(build).items():
            (self.app / name).write_bytes(data)

    def verdict(self, before, log, new=101, signed=True):
        return checks.verdict(self.case, before, log, maybe_new_files=app_files(new), signed=signed)


class MacLayout(MacCase):
    def test_the_app_is_in_a_folder_of_its_own_and_the_data_beside_it(self):
        # Act
        before = self.lay_out()

        # Assert
        self.assertEqual([path.name for path in (self.case / "game").iterdir()], ["Iron Sights.app"])
        self.assertEqual((self.case / "data" / checks.ROM).read_bytes(), ROM)
        self.assertIn("mode=automatic", (self.case / "data/midas.ini").read_text())
        self.assertTrue((self.case / "data" / checks.EDITED).read_bytes().endswith(checks.EDIT_MARK))
        self.assertEqual(before["build"], 100)

    def test_the_games_executable_bit_is_kept(self):
        # Act
        self.lay_out()

        # Assert
        self.assertTrue(os.access(self.app / "Contents/MacOS/IronSights", os.X_OK))

    def test_the_app_holds_exactly_the_releases_files(self):
        # Act
        self.lay_out()

        # Assert
        self.assertEqual(archive_form.bundle_files(self.app).keys(), app_files(100).keys())


class MacVerdicts(MacCase):
    def failed(self, results):
        return [name for name, ok in results.items() if not ok]

    def test_an_automatic_install_passes(self):
        before = self.lay_out()
        self.install(101)
        self.assertEqual(self.failed(self.verdict(before, AUTOMATIC_LOG)), [])

    def test_an_app_that_is_not_the_new_releases_fails(self):
        before = self.lay_out()
        self.install(101)
        (self.app / "Contents/MacOS/IronSights").write_bytes(b"something else")
        self.assertEqual(self.failed(self.verdict(before, AUTOMATIC_LOG)), ["the app is the new release's"])

    def test_a_broken_signature_fails(self):
        before = self.lay_out()
        self.install(101)
        results = self.verdict(before, AUTOMATIC_LOG, signed=False)
        self.assertEqual(self.failed(results), ["the app's signature is valid"])

    def test_a_changed_controller_file_fails(self):
        before = self.lay_out()
        self.install(101)
        (self.case / "data" / checks.EDITED).write_bytes(b"replaced")
        self.assertEqual(self.failed(self.verdict(before, AUTOMATIC_LOG)), ["the edited file is untouched"])

    def test_notify_passes(self):
        before = self.lay_out("notify")
        self.assertEqual(self.failed(self.verdict(before, NOTIFY_LOG)), [])

    def test_notify_catches_an_install(self):
        before = self.lay_out("notify")
        self.install(101)
        self.assertIn("nothing was installed", self.failed(self.verdict(before, NOTIFY_LOG)))

    def test_a_move_ends_the_wait_and_fails(self):
        before = self.lay_out()
        self.install(101)
        log = AUTOMATIC_LOG + "6 build 100: moving to /Applications/Iron Sights.app without asking\n"
        self.assertTrue(checks.finished("1 build 100: moving to /x without asking\n", "automatic"))
        self.assertIn("the app did not move", self.failed(self.verdict(before, log)))


class MacStart(MacCase):
    def tools(self, verify=0, attributes="", xattr_status=0, ps_status=0):
        """subprocess.run standing in for codesign, xattr and ps."""
        def run(command, **_):
            name = Path(str(command[0])).name
            if name == "xattr":
                return completed(xattr_status, attributes, "xattr: Permission denied\n" if xattr_status else "")
            if name == "ps":
                return completed(ps_status, "", "ps: not permitted\n" if ps_status else "")
            return completed(verify)
        return mock.patch.object(mac.subprocess, "run", side_effect=run)

    def refusal(self, **tools):
        self.lay_out()
        with mock.patch.object(sys, "platform", "darwin"), self.tools(**tools):
            return mac.refusal(self.case)

    def test_a_sound_case_is_not_refused(self):
        self.assertIsNone(self.refusal())

    def test_a_quarantined_app_is_refused(self):
        self.assertIn("quarantine", self.refusal(attributes="x: com.apple.quarantine: 0081;\n"))

    def test_an_app_whose_signature_does_not_verify_is_refused(self):
        self.assertIn("codesign", self.refusal(verify=1))

    def test_an_app_the_updater_could_not_replace_is_refused(self):
        with mock.patch.object(mac.os, "access", return_value=False):
            self.assertIn("could move itself", self.refusal())

    def test_an_app_xattr_cannot_ask_about_is_refused(self):
        self.assertIn("xattr could not ask (status 1: xattr: Permission denied)", self.refusal(xattr_status=1))

    def test_a_process_listing_that_fails_is_not_taken_for_nothing_left(self):
        with self.tools(ps_status=1), self.assertRaisesRegex(RuntimeError, "ps could not list.*not permitted"):
            mac.end_processes(self.case)

    def test_a_case_that_has_been_run_is_refused_before_the_game(self):
        # Arrange: what a first run leaves, whose state may hold the mark that makes the app move
        before = self.lay_out()
        (self.case / "data/Data/Updates").mkdir()

        # Act and assert
        with mock.patch.object(sys, "platform", "darwin"), self.tools(), \
                mock.patch.object(mac.subprocess, "Popen", side_effect=AssertionError("it started")), \
                self.assertRaisesRegex(SystemExit, "not started: it has already run: prepare it again"):
            update_cycle.start_case(self.case, before, "image")

    def test_a_case_inside_a_folder_of_the_owners_is_refused(self):
        for folder in mac.owners_folders():
            with self.subTest(str(folder)), mock.patch.object(sys, "platform", "darwin"):
                self.assertIn(str(folder), mac.refusal(folder / "update-cycle/cases/x"))

    def test_another_system_is_refused(self):
        with mock.patch.object(sys, "platform", "linux"):
            self.assertIn("on a Mac", mac.refusal(self.case))

    def test_a_refused_case_starts_nothing(self):
        before = self.lay_out()
        with mock.patch.object(mac, "refusal", return_value="it is quarantined"), \
                mock.patch.object(mac.subprocess, "Popen", side_effect=AssertionError("it started")), \
                self.assertRaisesRegex(SystemExit, "not started: it is quarantined"):
            update_cycle.start_case(self.case, before, "image")

    def test_the_games_environment_has_no_test_switch_and_its_own_folders(self):
        inherited = {"GE_FRAMES": "1", "GE_NOUPDATE": "1", "GE_UPDATE_TEST_DOWNLOADS": "x", "HOME": "/Users/x",
                     "GE_DATA_ROOT": "/elsewhere", "PATH": "/bin"}

        env = mac.environment(inherited, self.case)

        self.assertEqual([name for name in env if name == "GE_FRAMES" or name == "GE_NOUPDATE"
                          or name.startswith("GE_UPDATE_TEST")], [])
        self.assertEqual(env["GE_DATA_ROOT"], str(self.case / "data"))
        self.assertEqual(env["HOME"], str(self.case / "home"))
        self.assertEqual((env["GE_WINDOW_HIDDEN"], env["SDL_MAC_BACKGROUND_APP"], env["PATH"]), ("1", "1", "/bin"))


class Game:
    """A Popen standing in for the game: at its start it writes LOG and, after an install, build 101."""

    def __init__(self, case_test, log):
        self.case_test, self.log, self.killed, self.commands = case_test, log, False, []

    def __call__(self, command, **_):
        self.commands.append(command)
        updates = self.case_test.case / "data/Data/Updates"
        updates.mkdir(parents=True, exist_ok=True)
        (updates / "log.txt").write_text(self.log)
        if "installed (installed:" in self.log:
            self.case_test.install(101)
        return self

    def poll(self):
        return -9 if self.killed else None

    def kill(self):
        self.killed = True

    def wait(self, timeout=None):
        return -9


class MacRun(MacCase):
    def run_case(self, log, timeout=60):
        """update_cycle.run_case with the download, the game and the Mac's tools stood in for."""
        self.lay_out()
        self.slept, game, printed = [], Game(self, log), io.StringIO()
        self.printed = printed
        release = archive_form.update_archive_bytes(app_files(101))
        with mock.patch.object(sys, "platform", "darwin"), \
                mock.patch.object(update_cycle, "package_of", return_value=("m.tar.gz", release)) as fetched, \
                mock.patch.object(mac.subprocess, "Popen", game), \
                mock.patch.object(mac.subprocess, "run", return_value=completed()), \
                mock.patch.object(update_cycle.time, "sleep", self.slept.append), contextlib.redirect_stdout(printed):
            record = update_cycle.run_case(self.work, self.case, "image", timeout)
        return record, game, fetched, printed.getvalue()

    def test_a_move_tells_the_owner_which_app_to_check(self):
        *_, printed = self.run_case("1 build 100: moving to /Applications/Iron Sights.app without asking\n")

        self.assertIn("check /Applications/Iron Sights.app: the game said it was moving there. "
                      "This tool removed nothing there.", printed)

    def test_the_app_to_check_is_named_even_when_what_is_left_cannot_be_listed(self):
        with mock.patch.object(mac, "end_processes", side_effect=RuntimeError("ps could not list")), \
                self.assertRaisesRegex(RuntimeError, "ps could not list"):
            self.run_case("1 build 100: moving to /Applications/Iron Sights.app without asking\n")

        self.assertEqual(self.printed.getvalue().count("check /Applications/Iron Sights.app: "), 1)

    def test_a_move_is_named_once(self):
        *_, printed = self.run_case("1 build 100: moving to /Applications/Iron Sights.app without asking\n")

        self.assertEqual(printed.count("check /Applications/Iron Sights.app: "), 1)

    def test_a_run_without_a_move_asks_the_owner_to_check_nothing(self):
        *_, printed = self.run_case(AUTOMATIC_LOG)

        self.assertNotIn("removed nothing there", printed)

    def test_an_update_in_place_passes_and_the_game_is_ended(self):
        record, game, fetched, _ = self.run_case(AUTOMATIC_LOG)

        self.assertEqual([name for name, ok in record["checks"].items() if not ok], [])
        self.assertEqual(game.commands, [[str(self.app / "Contents/MacOS/IronSights")]])
        self.assertTrue(game.killed)
        self.assertEqual(fetched.call_args.args[1:], (TAG, MAC))

    def test_a_move_ends_the_game_with_no_grace(self):
        self.run_case("1 build 100: moving to /Applications/Iron Sights.app without asking\n")

        self.assertEqual(self.slept, [])

    def test_a_finished_run_waits_for_the_confirmations_deletions(self):
        self.run_case(AUTOMATIC_LOG)

        self.assertEqual(self.slept, [2])

    def test_the_deadline_fails_the_case_and_names_the_last_line(self):
        record, game, _, printed = self.run_case("1 build 100: looking for a build to install at launch\n",
                                                 timeout=0)

        self.assertFalse(record["checks"]["the run ended within its deadline"])
        self.assertIn("0 s passed waiting for the updater to finish (automatic); its log's last line: "
                      "1 build 100: looking for a build", printed)
        self.assertTrue(game.killed)


class MacRefusals(MacCase):
    """run over the Mac's two cases, with what refuses a case and a case's own run stood in for."""

    def run_with(self, refusals, run_case):
        """run's exit status; REFUSALS holds the reason of each case that is refused before any start."""
        for mode in checks.MODES:
            case = self.work / "cases" / f"{MAC}-{mode}"
            case.mkdir(parents=True)
            (case / "before.json").write_text("{}")
        with mock.patch.object(mac, "refusal", side_effect=lambda case: refusals.get(case.name)), \
                mock.patch.object(update_cycle, "run_case", run_case), contextlib.redirect_stdout(io.StringIO()):
            return update_cycle.main(["run", "--work", str(self.work), "--flavors", MAC])

    def test_one_refused_case_starts_none_and_is_named_with_its_reason(self):
        run_case = mock.Mock()

        with self.assertRaises(SystemExit) as caught:
            self.run_with({f"{MAC}-notify": "it has already run: prepare it again"}, run_case)

        run_case.assert_not_called()
        self.assertIn(f"{MAC}-notify: it has already run: prepare it again", str(caught.exception))
        self.assertNotIn(f"{MAC}-automatic", str(caught.exception))

    def test_every_refused_case_is_named(self):
        with self.assertRaises(SystemExit) as caught:
            self.run_with({f"{MAC}-{mode}": f"why {mode}" for mode in checks.MODES}, mock.Mock())

        for mode in checks.MODES:
            self.assertIn(f"{MAC}-{mode}: why {mode}", str(caught.exception))

    def test_with_none_refused_every_case_runs(self):
        run_case = mock.Mock(return_value={"case": "x", "checks": {"y": True}})

        self.assertEqual(self.run_with({}, run_case), 0)
        self.assertEqual(run_case.call_count, 2)

    def test_a_refusal_at_a_cases_own_turn_leaves_the_others_results(self):
        # Arrange: sound before any start, refused when its turn comes
        good = {"case": "good", "checks": {"y": True}}
        run_case = mock.Mock(side_effect=[SystemExit("not started: it is quarantined"), good])

        # Act
        status = self.run_with({}, run_case)

        # Assert
        records = json.loads((self.work / "cycle.json").read_text())
        self.assertEqual(status, 1)
        self.assertIn("it is quarantined", records[0]["error"])
        self.assertEqual(records[1], good)


@unittest.skipIf(os.name == "nt", "Windows runs no Mac case, and links need a privilege there")
class MacPrepare(unittest.TestCase):
    """prepare, with a temporary folder standing in for an Applications folder and no download."""

    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()
        self.applications = self.root / "Applications"
        self.applications.mkdir()

    def assert_refused_before_anything(self, work, message):
        untouched = AssertionError("it went on")
        with mock.patch.object(mac, "owners_folders", return_value=(self.applications,)), \
                mock.patch.object(update_cycle, "package_of", side_effect=untouched), \
                mock.patch.object(update_cycle, "release_file", side_effect=untouched), \
                mock.patch.object(update_cycle.shutil, "rmtree", side_effect=untouched), \
                self.assertRaisesRegex(SystemExit, message):
            update_cycle.main(["prepare", "--from", TAG, "--rom", __file__, "--work", str(work),
                               "--flavors", MAC])
        self.assertEqual(list(self.applications.iterdir()), [])

    def test_a_work_folder_in_an_applications_folder_is_refused(self):
        self.assert_refused_before_anything(self.applications / "x", "lies in")

    def test_a_work_folder_reached_through_a_link_is_refused(self):
        (self.root / "link").symlink_to(self.applications)
        self.assert_refused_before_anything(self.root / "link/x", "lies in")

    def test_a_link_for_the_cases_folder_is_refused(self):
        (self.root / "work").mkdir()
        (self.root / "work/cases").symlink_to(self.applications)
        self.assert_refused_before_anything(self.root / "work", "lies in")

    def test_a_work_folder_inside_an_app_is_refused(self):
        self.assert_refused_before_anything(self.root / "Some.App/Contents/x", "lies inside an app")

    @unittest.skipUnless(os.path.isdir("/System/Volumes/Data/Applications"), "no second name for /Applications")
    def test_the_data_volumes_name_for_applications_is_refused(self):
        self.assertIsNotNone(mac.folder_refusal("/System/Volumes/Data/Applications/x"))

    def test_an_ordinary_work_folder_goes_on_to_the_download(self):
        with mock.patch.object(mac, "owners_folders", return_value=(self.applications,)), \
                mock.patch.object(update_cycle, "package_of", side_effect=SystemExit("downloading")), \
                self.assertRaisesRegex(SystemExit, "downloading"):
            update_cycle.main(["prepare", "--from", TAG, "--rom", __file__, "--work", str(self.root / "work"),
                               "--flavors", MAC])


if __name__ == "__main__":
    unittest.main()
