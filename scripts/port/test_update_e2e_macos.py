"""Tests for the pure parts of the Mac updater's end-to-end run (update_e2e_macos.py, UPD-006 Task 6).

They sign nothing and start no game, so CI's tests job runs them on Linux too: where the run's files are,
the environment and command line the game gets, and the verdicts on what a run left.
"""
import contextlib
from dataclasses import replace
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import urllib.request

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos  # noqa: E402  (beside this file)
import package_macos_archive as archive  # noqa: E402
import package_macos_checks as package  # noqa: E402
import update_e2e_macos as tool  # noqa: E402
import update_e2e_macos_checks as checks  # noqa: E402

BUILD = checks.ROOT / "build"
LAYOUT = checks.Layout(BUILD / "mac/update-e2e")
IDENTITY = package_macos.Identity("A" * 40, "development")
OLD = {"Contents/MacOS/IronSights": (b"game", True)}
NEW = {**OLD, checks.NEW_FILE: (b"new", False)}


def lines(*texts: str) -> list:
    """The updater's log lines, one a second."""
    return [(float(at), f"1798326544 build 1243: {text}") for at, text in enumerate(texts)]


INSTALL = ("looking for a build to install at launch", "signature check: 10 ms", f"installed (installed: {checks.TAG})",
           "restarting into the installed build", "start 1 of build 200 after its install",
           "build 200 reached the legal screen; the previous build's files are removed")
PROGRAM = LAYOUT.app / checks.PROGRAM
CHECKED = (f"/releases/latest/download/{package_macos.BUILD_INFO_NAME}",
           f"/releases/download/{checks.TAG}/{package.SUMS_NAME}")
FETCHED = (*CHECKED, f"/releases/download/{checks.TAG}/{archive.ARCHIVE_NAME}")
INSTALLED = checks.Evidence(old=OLD, new=NEW, lines=lines(*INSTALL), app=NEW, beside=(archive.BUNDLE_NAME,),
                            updates=("lock", "log.txt", "state.txt"),
                            state=f"outcome=4\nresult=installed: {checks.TAG}\n",
                            maybe_player=checks.PLAYER_BYTES, verifies=True, frame_limit=True,
                            maybe_running=str(PROGRAM), requests=FETCHED)
EXCHANGED = "planned\nexchange /a b\nkeep /c d\ninstalled \n"
REFUSAL = replace(INSTALLED, app=OLD, state="outcome=3\n", lines=lines(
    INSTALL[0], INSTALL[1], "failed (the new app's signature was refused: status -67050)"))
ALTERED = replace(REFUSAL, lines=lines(
    INSTALL[0], INSTALL[1], "failed (the new app's signature was refused: status -67054)"))
READ_ONLY = replace(REFUSAL, requests=CHECKED, lines=lines(
    "this copy cannot replace itself: its folder cannot be written", "checking for a newer build at launch",
    "available (a newer build is available: 200)"))

MISSING_INFO = "Server error 404: http://127.0.0.1:5/releases/latest/download/" + package_macos.BUILD_INFO_NAME
STOPPED = replace(REFUSAL, requests=CHECKED[:1], state=f"last_check=1798326544\noutcome=3\nresult={MISSING_INFO}\n",
                  lines=lines(INSTALL[0], f"failed ({MISSING_INFO})"))
STOPPED_AGAIN = replace(STOPPED, requests=(), lines=[])
TITLE = f"{checks.LEGAL_PAGE}  converted\n{checks.AFTER_LEGAL}  converted\n"


def failures(results: dict) -> list:
    return [name for name, passed in results.items() if not passed]


class Places(unittest.TestCase):
    def test_the_app_and_its_data_are_below_a_folder_with_a_space(self):
        for path in (LAYOUT.app, LAYOUT.home, LAYOUT.data):
            with self.subTest(path):
                self.assertEqual(path.relative_to(LAYOUT.work).parts[0], "run dir")

    def test_the_app_is_in_a_folder_of_its_own(self):
        self.assertEqual(LAYOUT.app.relative_to(LAYOUT.run).as_posix(), "apps/Iron Sights.app")

    def test_a_folder_below_build_is_taken(self):
        self.assertIsNone(checks.work_problem(BUILD / "mac/no such folder"))

    def test_an_applications_folder_is_refused(self):
        for folder in (Path("/Applications/x"), Path.home() / "Applications/x", BUILD / "applications/x"):
            with self.subTest(folder):
                self.assertIn("Applications folder", checks.work_problem(folder))

    def test_a_folder_outside_build_is_refused(self):
        for folder in (checks.ROOT, BUILD, checks.ROOT / "scripts/x", Path("/private/tmp/x")):
            with self.subTest(folder):
                self.assertIn("is not below", checks.work_problem(folder))

    def test_only_a_folder_this_tool_made_is_emptied(self):
        with tempfile.TemporaryDirectory() as temporary, \
                mock.patch.object(checks, "ROOT", Path(temporary).resolve()):
            # Arrange
            work = checks.ROOT / "build/work"
            work.mkdir(parents=True)
            (work / "IronSights").write_bytes(b"a build")

            # Act
            before = checks.work_problem(work)
            (work / checks.MARKER).write_text("")
            after = checks.work_problem(work)

        # Assert
        self.assertIn("did not make", before)
        self.assertIsNone(after)


    def test_a_rom_or_a_build_the_tool_would_delete_is_refused(self):
        work, other = LAYOUT.work, BUILD / "mac/update-test"
        self.assertIn("--rom", checks.inputs_problem(work, work / "run dir/a rom.z64", other))
        self.assertIn("--build", checks.inputs_problem(work, Path("/roms/a rom.z64"), work))
        self.assertIsNone(checks.inputs_problem(work, Path("/roms/a rom.z64"), other))


class Failures(unittest.TestCase):
    def ends(self, failure: Exception) -> str:
        """What main prints when FAILURE stops the preparation; it must return 1."""
        errors = io.StringIO()
        with mock.patch.object(sys, "platform", "darwin"), mock.patch.object(tool, "prepare", side_effect=failure), \
                contextlib.redirect_stderr(errors):
            self.assertEqual(tool.main(["--build", str(checks.ROOT), "--rom", __file__]), 1)
        return errors.getvalue()

    def test_a_failed_or_hung_tool_is_named_without_its_arguments(self):
        for failure, how in ((subprocess.CalledProcessError(3, ["/usr/bin/strip", "secret"]), "failed with status 3"),
                             (subprocess.TimeoutExpired(["strip", "secret"], 120), "did not end in time")):
            with self.subTest(how):
                self.assertEqual(self.ends(failure), f"update_e2e_macos: strip {how}\n")

    def test_an_identity_refused_by_the_packager_is_not_repeated(self):
        # Arrange: one of neither kind, whose refusal names its hash
        listing = subprocess.CompletedProcess([], 0, f'  1) {"B" * 40} "Someone Else"\n', "")

        # Act
        with mock.patch.object(package, "output", return_value=listing), self.assertRaises(tool.Stop) as caught:
            tool.find_identity("Someone Else")

        # Assert
        self.assertNotIn("B" * 40, str(caught.exception))
        self.assertNotIn("Someone", str(caught.exception))

    def test_an_ad_hoc_app_that_does_not_verify_stops_the_run(self):
        # Arrange
        run = tool.Run(None, Path("/work"), IDENTITY)
        run.args = mock.Mock()
        files = mock.patch.multiple(archive, bundle_files=mock.Mock(return_value=NEW), write_bundle=mock.Mock())

        # Act
        with files, mock.patch.object(tool, "errors_to", return_value=contextlib.nullcontext()), \
                mock.patch.object(package_macos, "make_bundle", return_value=mock.MagicMock()), \
                mock.patch.object(tool, "set_build"), mock.patch.object(tool, "sign_app"), mock.patch.object(tool, "write_release") as release, \
                mock.patch.object(tool, "verifies", side_effect=[True, True, False]), \
                self.assertRaises(tool.Stop) as caught:
            run.make_apps()

        # Assert
        self.assertIn("ad hoc does not verify", str(caught.exception))
        release.assert_not_called()


class Server(unittest.TestCase):
    def test_each_request_is_recorded_by_its_path(self):
        with tempfile.TemporaryDirectory() as temporary:
            # Arrange
            requests = []
            server, downloads = tool.update_e2e.serve(Path(temporary), 0, requests)
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

            # Act
            with opener.open(f"{downloads}/latest/download/build-info.json", timeout=10) as answer:
                answer.read()
            server.shutdown()
            server.server_close()

        # Assert
        self.assertEqual(requests, ["/releases/latest/download/build-info.json"])


class Dock(unittest.TestCase):
    def problems(self, frames: int, visible: bool = False, listed: tuple = (), maybe_moved: tuple | None = None):
        """dock_problems for a game LISTED so, which became another app, listed as MAYBE_MOVED, or stayed."""
        run = tool.Run(mock.Mock(visible=visible), Path("/work"), IDENTITY)
        watches = [tool.macos_platform_cases.Watch(Path(path), not visible, types=set(types))
                   for path, types in (("/x", listed), ("/moved", maybe_moved or ()))]
        with contextlib.redirect_stdout(io.StringIO()) as printed:
            problems = run.dock_problems(watches, frames, False, None if maybe_moved is None else "/moved")
        self.assertEqual("SKIP" in printed.getvalue(), problems is None)
        return problems

    def test_a_long_run_never_listed_is_a_problem(self):
        self.assertEqual(len(self.problems(900)), 1)

    def test_a_long_run_listed_in_the_background_is_none(self):
        self.assertEqual(self.problems(900, listed=("UIElement",)), ())

    def test_an_app_the_run_became_is_watched_too(self):
        background, dock = ("UIElement",), (tool.macos_platform_cases.FOREGROUND,)
        self.assertEqual(self.problems(900, listed=background, maybe_moved=background), ())
        self.assertEqual(len(self.problems(900, listed=background, maybe_moved=dock)), 1)
        self.assertEqual(len(self.problems(900, listed=background, maybe_moved=())), 1)

    def test_a_short_or_visible_run_is_skipped(self):
        self.assertIsNone(self.problems(1))
        self.assertIsNone(self.problems(900, visible=True))

    def test_a_short_run_listed_in_the_dock_still_fails(self):
        self.assertEqual(len(self.problems(1, listed=(tool.macos_platform_cases.FOREGROUND,))), 1)


class Starting(unittest.TestCase):
    def environment(self, **options) -> dict:
        inherited = {"PATH": "/usr/bin", "HOME": "/Users/player", "GE_STAGE": "leaked", "GE_NOUPDATE": "1"}
        return checks.environment(inherited, LAYOUT, Path("/roms/a rom.z64"), "http://127.0.0.1:1/releases", 900,
                                  **options)

    def test_a_run_is_hidden_and_silent(self):
        env = self.environment()
        self.assertEqual((env["GE_WINDOW_HIDDEN"], env["SDL_MAC_BACKGROUND_APP"], env["GE_NOMSGBOX"],
                          env["SDL_AUDIODRIVER"]), ("1", "1", "1", "dummy"))

    def test_a_visible_run_shows_its_window(self):
        env = self.environment(visible=True)
        self.assertNotIn("GE_WINDOW_HIDDEN", env)
        self.assertNotIn("SDL_MAC_BACKGROUND_APP", env)

    def test_only_a_run_by_hand_reads_the_persons_input(self):
        self.assertEqual(self.environment(visible=True)["GE_NOINPUT"], "1")
        self.assertNotIn("GE_NOINPUT", self.environment(visible=True, by_hand=True))

    def test_every_folder_the_game_writes_is_the_runs_own(self):
        env = self.environment()
        for name in ("HOME", "GE_DATA_ROOT", "GE_ICON_CACHE_DIR"):
            with self.subTest(name):
                self.assertTrue(Path(env[name]).is_relative_to(LAYOUT.run))

    def test_it_is_a_build_100_that_asks_only_the_local_server(self):
        env = self.environment()
        self.assertEqual((env["GE_UPDATE_TEST_BUILD"], env["GE_UPDATE_TEST_CI"], env["GE_UPDATE_TEST_DOWNLOADS"],
                          env["GE_CRASH_REPORTING"]), ("100", "1", "http://127.0.0.1:1/releases", "0"))

    def test_the_callers_game_variables_are_dropped(self):
        env = self.environment()
        self.assertNotIn("GE_STAGE", env)
        self.assertNotIn("GE_NOUPDATE", env)

    def test_a_case_adds_its_own(self):
        self.assertEqual(self.environment(extra={"GE_STAGE": "dam"})["GE_STAGE"], "dam")

    def test_the_executable_is_started_itself(self):
        self.assertEqual(checks.command(LAYOUT, "--update-now"),
                         [str(LAYOUT.app / "Contents/MacOS/IronSights"), "--update-now"])

    def test_only_processes_below_the_folder_are_found(self):
        listing = (f"  12 {LAYOUT.app}/Contents/MacOS/IronSights\n   7 /Applications/Iron Sights.app/Contents/MacOS/"
                   f"IronSights\n 13 {LAYOUT.run}x/IronSights\n 14\n")
        self.assertEqual(checks.processes_under(LAYOUT.run, listing), {12: f"{LAYOUT.app}/Contents/MacOS/IronSights"})


class Signing(unittest.TestCase):
    def test_no_signature_asks_apple_for_a_timestamp(self):
        for identity in (IDENTITY, None):
            with self.subTest(identity), mock.patch.object(tool.subprocess, "run") as run:
                # Arrange
                run.return_value.returncode = 0

                # Act
                tool.codesign(Path("x.app"), identity)

                # Assert
                arguments = run.call_args.args[0]
                self.assertIn("--timestamp=none", arguments)
                self.assertNotIn("--timestamp", arguments)

    def test_a_timestamp_is_asked_for_only_when_it_is_wanted(self):
        with mock.patch.object(tool.subprocess, "run") as run:
            # Arrange
            run.return_value.returncode = 0

            # Act
            tool.codesign(Path("x.app"), IDENTITY, timestamp=True)

        # Assert
        self.assertIn("--timestamp", run.call_args.args[0])
        self.assertNotIn("--timestamp=none", run.call_args.args[0])

    def test_a_codesign_that_hangs_names_the_keychain_and_not_the_identity(self):
        # Arrange
        hang = tool.subprocess.TimeoutExpired(["codesign", IDENTITY.sha1], tool.CODESIGN_SECONDS)

        # Act
        with mock.patch.object(tool.subprocess, "run", side_effect=hang), self.assertRaises(tool.Stop) as caught:
            tool.codesign(Path("x.app"), IDENTITY)

        # Assert
        self.assertIn("a keychain prompt is probably waiting", str(caught.exception))
        self.assertNotIn(IDENTITY.sha1, str(caught.exception))

    def test_the_inner_code_is_signed_before_its_record_and_the_app_last(self):
        with tempfile.TemporaryDirectory() as temporary:
            # Arrange
            app = Path(temporary) / "x.app"
            for relative in package.SIGNED_INNER:
                (app / "Contents" / relative).parent.mkdir(parents=True, exist_ok=True)
                (app / "Contents" / relative).write_bytes(b"unsigned")
            record = app / "Contents/Resources/sentry-build.json"
            record.parent.mkdir()
            record.write_text('{"sdk_version": "1", "sha256": {}}')
            signed = []

            def sign(path, _identity, _identifier=None, **_):
                signed.append(path)
                if path.is_file():
                    path.write_bytes(b"signed")

            # Act
            with mock.patch.object(tool, "codesign", side_effect=sign):
                tool.sign_app(app, IDENTITY)

            # Assert
            info = json.loads(record.read_text())
            self.assertEqual(signed, [*(app / "Contents" / name for name in package.SIGNED_INNER), app])
            self.assertEqual(info["sdk_version"], "1")
            self.assertEqual(info["sha256"], {name: package_macos.sha256(app / "Contents" / folder / name)
                                              for folder, name in (("Frameworks", package.SENTRY_LIBRARY),
                                                                   ("MacOS", package.HELPER))})


class Release(unittest.TestCase):
    def test_the_archive_reads_back_and_the_sums_name_it(self):
        with tempfile.TemporaryDirectory() as temporary:
            # Act
            folder = tool.write_release(Path(temporary) / "good", NEW)

            # Assert
            packed = folder / archive.ARCHIVE_NAME
            self.assertEqual(archive.read_update_archive(packed.read_bytes()), NEW)
            self.assertEqual((folder / package.SUMS_NAME).read_text(),
                             f"{package_macos.sha256(packed)}  {archive.ARCHIVE_NAME}\n")


class Tail(unittest.TestCase):
    def test_only_whole_lines_added_since_are_read(self):
        with tempfile.TemporaryDirectory() as temporary:
            # Arrange
            path = Path(temporary) / "log.txt"
            path.write_text("an earlier run\n")
            tail = tool.LogTail(path)

            # Act
            for piece in ("one\ntw", "o\n"):
                with path.open("a") as log:
                    log.write(piece)
                tail.read()

            # Assert
            self.assertEqual([text for _, text in tail.lines], ["one", "two"])


class Verdicts(unittest.TestCase):
    def assert_only(self, results: dict, *names: str) -> None:
        """Exactly the checks whose names hold one of NAMES fail."""
        failed = failures(results)
        self.assertEqual(len(failed), len(names), failed)
        for name in names:
            self.assertTrue(any(name in found for found in failed), (name, failed))

    def test_an_install_that_went_right_passes(self):
        self.assert_only({**checks.automatic_results(INSTALLED, PROGRAM), **checks.clean_ends(INSTALLED)})

    def test_a_run_that_left_nothing_passes_no_verdict(self):
        nothing = checks.Evidence(old={}, new={}, status=None)
        for verdict in (lambda left: checks.automatic_results(left, PROGRAM), checks.notify_results,
                        lambda left: checks.refused_results(left, checks.OTHER_SIGNER),
                        checks.read_only_results, checks.rolled_back_results, checks.skipped_results):
            with self.subTest(verdict):
                self.assertIn(False, verdict(nothing).values())

    def test_a_confirmation_missing_from_the_log_fails(self):
        self.assert_only(checks.automatic_results(replace(INSTALLED, lines=INSTALLED.lines[:-1]), PROGRAM),
                         "in that order")

    def test_a_second_restart_fails(self):
        again = lines(*INSTALL, INSTALL[3])
        self.assert_only(checks.automatic_results(replace(INSTALLED, lines=again), PROGRAM), "restarted once")

    def test_what_an_install_leaves_behind_fails(self):
        for name in (checks.TAG, "journal.txt", "discard-1", "cleanup.txt"):
            with self.subTest(name):
                self.assert_only(checks.automatic_results(replace(INSTALLED, updates=("lock", name)), PROGRAM),
                                 "are gone")

    def test_a_file_beside_the_app_fails(self):
        beside = replace(INSTALLED, beside=("Iron Sights.app", "x.old"))
        self.assert_only(checks.clean_ends(beside), "holds the app alone")

    def test_a_changed_player_file_fails(self):
        self.assert_only(checks.clean_ends(replace(INSTALLED, maybe_player=b"")), "player data")

    def test_a_dock_icon_fails(self):
        self.assert_only(checks.clean_ends(replace(INSTALLED, maybe_dock_problems=("listed",))), "out of the Dock")

    def test_a_refusal_passes(self):
        self.assert_only({**checks.refused_results(REFUSAL, checks.OTHER_SIGNER), **checks.clean_ends(REFUSAL)})

    def test_a_refusal_after_which_the_app_differs_fails(self):
        self.assert_only(checks.refused_results(replace(REFUSAL, app=NEW), checks.OTHER_SIGNER),
                         "byte for byte the old one")

    def test_a_copy_marked_by_a_refusal_fails(self):
        marked = replace(REFUSAL, state="no_swap=/x/Iron Sights.app\n")
        self.assert_only(checks.refused_results(marked, checks.OTHER_SIGNER), "not marked")

    def test_a_failure_of_another_kind_is_no_refusal(self):
        other = replace(REFUSAL, lines=lines(INSTALL[0], INSTALL[1], "failed (cannot unpack)"))
        self.assert_only(checks.refused_results(other, checks.OTHER_SIGNER), "was refused")

    def test_each_refusal_needs_its_own_status(self):
        for evidence, status, other in ((REFUSAL, checks.OTHER_SIGNER, checks.ALTERED),
                                        (ALTERED, checks.ALTERED, checks.OTHER_SIGNER)):
            with self.subTest(status):
                self.assert_only(checks.refused_results(evidence, status))
                self.assert_only(checks.refused_results(evidence, other), f"refused with status {other}")

    def test_a_refusal_of_an_archive_never_fetched_fails(self):
        self.assert_only(checks.refused_results(replace(REFUSAL, requests=CHECKED), checks.OTHER_SIGNER),
                         "archive was downloaded")

    def test_a_clean_end_before_the_frame_limit_fails(self):
        self.assert_only(checks.clean_ends(replace(INSTALLED, frame_limit=False)), "frame limit")
        self.assert_only(checks.clean_ends(replace(INSTALLED, status=1)), "frame limit")

    def test_a_run_that_could_not_be_sampled_makes_no_claim_of_the_dock(self):
        results = checks.clean_ends(replace(INSTALLED, maybe_dock_problems=None))
        self.assertFalse([name for name in results if "Dock" in name])

    def test_another_program_or_none_after_the_restart_fails(self):
        for running in (None, "", "/x/previous/Contents/MacOS/IronSights"):
            with self.subTest(running):
                self.assert_only(checks.automatic_results(replace(INSTALLED, maybe_running=running), PROGRAM),
                                 "the process first started")

    def test_a_check_passes_notify_and_an_install_does_not(self):
        state = f"newest=200\nnewest_tag={checks.TAG}\noutcome=5\n"
        found = replace(REFUSAL, requests=CHECKED, state=state, lines=lines(
            "checking for a newer build at launch", "available (a newer build is available: 200)"))
        self.assert_only(checks.notify_results(found))
        self.assert_only(checks.notify_results(replace(found, requests=FETCHED)), "never the archive")
        self.assertIn(False, checks.notify_results(INSTALLED).values())

    def test_a_read_only_copy_that_only_checks_passes(self):
        self.assert_only(checks.read_only_results(READ_ONLY))

    def test_a_read_only_copy_that_fetched_the_archive_or_nothing_fails(self):
        for requests in (FETCHED, ()):
            with self.subTest(requests):
                self.assert_only(checks.read_only_results(replace(READ_ONLY, requests=requests)),
                                 "never the archive")

    def test_a_read_only_copy_the_swap_marked_fails(self):
        marked = replace(READ_ONLY, state="no_swap=/x\n")
        self.assert_only(checks.read_only_results(marked), "no no_swap")

    def test_the_rollbacks_starts_pass(self):
        killed = replace(INSTALLED, status=-9, lines=lines(*INSTALL[:4]), updates=("journal.txt", checks.TAG),
                         journal=EXCHANGED)
        second = replace(killed, status=0, lines=lines("start 2 of build 200 after its install"))
        third = replace(REFUSAL, state="bad_build=200\n", lines=lines(
            "rolled back build 200: it never reached the legal screen; restarting", INSTALL[3]))
        fourth = replace(REFUSAL, lines=lines(INSTALL[0], "up to date (skipping the rolled-back build: 200)"))
        self.assert_only(checks.killed_results(killed, OLD))
        self.assert_only(checks.failed_start_results(second, 2, OLD))
        self.assert_only(checks.rolled_back_results(third))
        self.assert_only(checks.skipped_results(fourth))

    def test_a_start_that_was_counted_before_the_kill_fails(self):
        late = replace(INSTALLED, status=-9, lines=lines(*INSTALL[:5]), updates=("journal.txt",), journal=EXCHANGED)
        self.assert_only(checks.killed_results(late, OLD), "before it counted a start")

    def test_a_swap_by_two_renames_is_told_from_an_exchange(self):
        renamed = replace(INSTALLED, status=-9, lines=lines(*INSTALL[:4]), updates=("journal.txt",),
                          journal="planned\nexchange /a b\nmove-old /a b\nmove-new /c d\ninstalled \n")
        self.assert_only(checks.killed_results(renamed, OLD), "in one step")

    def test_a_mission_that_loaded_first_keeps_the_old_app(self):
        waits = "available (build 200 waits for the next launch)"
        away = replace(REFUSAL, state="last_check=0\n",
                       lines=lines(*INSTALL[:2], "test: GE_UPDATE_TEST_ASK_MS=9000", waits))
        self.assert_only(checks.away_results(away, f"{checks.DAM_LOADED}: 139\n{waits}\n"))
        self.assert_only(checks.away_results(away, f"{waits}\n{checks.DAM_LOADED}: 139\n"), "Dam had loaded")

    def test_a_mission_waits_for_the_swap_in_hand(self):
        held = ("test: GE_UPDATE_TEST_SWAP_MS=8000", "test: GE_UPDATE_TEST_LEAVE_MS=0")
        output = f"{INSTALL[3]}\n{checks.DAM_LOADED}\n"
        waited = replace(INSTALLED, lines=lines(*INSTALL[:2], *held, *INSTALL[2:]))
        self.assert_only(checks.held_results(waited, output, PROGRAM))
        self.assert_only(checks.held_results(waited, checks.DAM_LOADED + output, PROGRAM), "Dam was not loaded")
        self.assert_only(checks.held_results(INSTALLED, output, PROGRAM), "and waited")

    def test_a_release_without_its_build_info_stops_the_check(self):
        notify = replace(STOPPED, lines=lines(checks.CHECKING, f"failed ({MISSING_INFO})"))
        self.assert_only(checks.stopped_results(STOPPED, checks.LOOKING, TITLE))
        self.assert_only(checks.stopped_results(notify, checks.CHECKING, TITLE))
        self.assert_only(checks.stopped_again_results(STOPPED_AGAIN, STOPPED.state, TITLE))

    def test_each_thing_a_stopped_check_must_not_do_fails(self):
        for change, name in (
                ({"lines": lines(INSTALL[0], "failed (Timed out)")}, "the log says why"),
                ({"lines": lines(*[text.split(": ", 1)[1] for _, text in STOPPED.lines], "starting /x")},
                 "the log says why"),
                ({"requests": CHECKED}, "asked for the build info alone"),
                ({"requests": ()}, "asked for the build info alone"),
                ({"state": STOPPED.state.replace("1798326544", "0")}, "the state holds the failure"),
                ({"state": STOPPED.state.replace("outcome=3", "outcome=5")}, "the state holds the failure"),
                ({"state": f"{STOPPED.state}moved_to=/x\n"}, "names no move"),
                ({"app": NEW}, "byte for byte the old one"),
                ({"updates": ("lock", checks.TAG)}, "nothing of the release")):
            with self.subTest(change):
                self.assert_only(checks.stopped_results(replace(STOPPED, **change), checks.LOOKING, TITLE), name)

    def test_a_stopped_check_whose_game_left_no_legal_screen_fails(self):
        for output in ("", f"{checks.LEGAL_PAGE}\n", f"{checks.AFTER_LEGAL}\n{checks.LEGAL_PAGE}\n"):
            with self.subTest(output):
                self.assert_only(checks.stopped_results(STOPPED, checks.LOOKING, output), "legal screen")
                self.assert_only(checks.stopped_again_results(STOPPED_AGAIN, STOPPED.state, output), "legal screen")

    def test_a_next_launch_that_asks_again_fails(self):
        self.assert_only(checks.stopped_again_results(replace(STOPPED_AGAIN, requests=CHECKED[:1]), STOPPED.state,
                                                      TITLE), "asked for nothing")
        self.assert_only(checks.stopped_again_results(replace(STOPPED_AGAIN, lines=STOPPED.lines), STOPPED.state,
                                                      TITLE), "asked for nothing")
        self.assert_only(checks.stopped_again_results(STOPPED_AGAIN, "last_check=1\n", TITLE), "as it was")

    def test_the_time_between_two_lines_is_the_later_ones(self):
        self.assertEqual(checks.seconds_between(INSTALLED.lines, checks.RESTARTING, checks.CONFIRMED), 2.0)
        self.assertIsNone(checks.seconds_between(REFUSAL.lines, checks.RESTARTING, checks.CONFIRMED))


if __name__ == "__main__":
    unittest.main()
