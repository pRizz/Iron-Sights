"""Tests for the update probe's installed-app cases (UPD-005 Task 3, UPD-007 Task 1): what clean may
take from an Applications folder, the leave a case needs, the move into one, the quarantined image, the
owner's steps and the reading of the system's log. Temporary folders stand in for the Applications folders, so nothing here looks
into the real ones.

They start nothing and need no Mac, so CI's tests job runs them on Linux.
"""
import contextlib
import io
from pathlib import Path
import plistlib
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos_checks as checks  # noqa: E402  (beside this file)
import update_probe as probe  # noqa: E402
import update_probe_core as core  # noqa: E402
import update_probe_installed as installed  # noqa: E402
from update_probe_reading import Seen  # noqa: E402


class Fixture(unittest.TestCase):
    """Two temporary folders stand in for /Applications and ~/Applications."""

    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        self.enterContext(mock.patch.object(core, "SUPPORT", root / "support"))
        self.roots = (root / "Applications", root / "home/Applications")
        for folder in self.roots:
            folder.mkdir(parents=True)
        self.folders = core.Folders(root / "build", root / "build/work", self.roots)

    def bundle(self, name: str, identifier: str, root: int = 0) -> Path:
        app = self.roots[root] / name
        (app / "Contents/MacOS").mkdir(parents=True)
        (app / "Contents/MacOS" / core.EXECUTABLE).touch()
        (app / "Contents/Info.plist").write_bytes(plistlib.dumps({"CFBundleIdentifier": identifier}))
        return app

    def clean_status(self, check: bool = False) -> tuple[int, str]:
        said = io.StringIO()
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(said):
            return probe.clean_main(self.folders, check=check, builds=False), said.getvalue()


class CleaningApplications(Fixture):
    def test_clean_removes_the_probe_from_both_folders(self):
        # Arrange
        copies = [self.bundle(core.BUNDLE_NAME, core.IDENTIFIER, root) for root in (0, 1)]

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertEqual([copy.exists() for copy in copies], [False, False])

    def test_clean_removes_a_renamed_copy_of_the_probe(self):
        # Arrange
        copy = self.bundle(f"{core.NAME} 2.app", core.IDENTIFIER)

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertFalse(copy.exists())

    def test_the_check_counts_an_installed_copy(self):
        # Arrange
        self.bundle(core.BUNDLE_NAME, core.IDENTIFIER, root=1)

        # Act and assert
        self.assertEqual(self.clean_status(check=True)[0], 1)

    def test_a_look_alike_with_another_identifier_survives(self):
        # Arrange
        other = self.bundle(core.BUNDLE_NAME, "org.example.other")

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertTrue((other / "Contents/MacOS" / core.EXECUTABLE).is_file())

    def test_a_look_alike_is_reported_as_a_problem(self):
        # Arrange
        other = self.bundle(core.BUNDLE_NAME, "org.example.other")

        # Act
        status, said = self.clean_status()

        # Assert
        self.assertEqual((status, str(other) in said), (1, True))

    def test_a_bundle_whose_identifier_cannot_be_read_survives(self):
        # Arrange
        other = self.bundle(core.BUNDLE_NAME, core.IDENTIFIER)
        (other / "Contents/Info.plist").write_text("not a property list")

        # Act
        status, _ = self.clean_status()

        # Assert
        self.assertEqual((status, other.is_dir()), (1, True))

    def test_the_game_survives_even_with_the_probes_identifier(self):
        # Arrange
        game = self.bundle(checks.BUNDLE_NAME, core.IDENTIFIER)

        # Act
        status, _ = self.clean_status()

        # Assert
        self.assertEqual((status, game.is_dir()), (0, True))

    def test_the_games_property_list_is_never_read(self):
        # Arrange
        self.bundle(checks.BUNDLE_NAME, checks.IDENTIFIER)

        # Act
        with mock.patch.object(installed, "identifier") as read:
            self.clean_status()

        # Assert
        read.assert_not_called()

    def test_a_probe_deeper_in_another_app_survives(self):
        # Arrange
        nested = self.bundle(f"Other.app/{core.BUNDLE_NAME}", core.IDENTIFIER)

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertTrue(nested.is_dir())

    def test_a_link_with_the_probes_name_is_not_followed(self):
        # Arrange
        target = self.bundle("Other.app", core.IDENTIFIER)
        (self.roots[1] / core.BUNDLE_NAME).symlink_to(target)

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertTrue(target.is_dir())

    def test_a_link_to_applications_in_the_work_folder_is_not_followed(self):
        # Arrange
        other = self.bundle(core.BUNDLE_NAME, "org.example.other")
        self.folders.work.mkdir(parents=True)
        (self.folders.work / "Applications").symlink_to(self.roots[0])

        # Act
        probe.clean(self.folders)

        # Assert
        self.assertTrue(other.is_dir())

    def test_a_copy_the_system_will_not_give_up_is_a_failure(self):
        # Arrange
        self.bundle(core.BUNDLE_NAME, core.IDENTIFIER)

        # Act and assert
        with mock.patch.object(installed.os, "rename", side_effect=PermissionError(1, "refused")):
            with self.assertRaisesRegex(core.ProbeFailed, "still there"):
                probe.clean(self.folders)

    def test_a_work_folder_in_applications_is_refused(self):
        # Act and assert
        for work in (self.roots[0], self.roots[0] / "work", self.roots[0].parent):
            with self.assertRaises(core.ProbeFailed):
                installed.refuse_overlap(self.folders._replace(work=work))


class Leave(Fixture):
    def test_applications_is_refused_without_the_owners_leave(self):
        # Act and assert
        with self.assertRaisesRegex(core.ProbeFailed, "--applications"):
            probe.run_case("applications", self.folders, applications=False)

    def test_the_image_writes_to_no_applications_folder_and_needs_none(self):
        # Act and assert
        self.assertFalse(probe.CASES["quarantine-image"].applications)

    def test_a_case_does_not_replace_what_is_already_installed(self):
        # Arrange
        there = self.bundle(core.BUNDLE_NAME, core.IDENTIFIER)

        # Act
        with self.assertRaisesRegex(core.ProbeFailed, "already"):
            installed.applications(self.folders)

        # Assert
        self.assertTrue(there.is_dir())

    def test_a_refusal_in_the_first_folder_ends_the_case(self):
        # Arrange
        refusal = core.Row("swap-bundle", "errno:1:EPERM, 0 ms", "-", "ok", False)

        # Act
        with mock.patch.object(installed, "swap_installed", return_value=[refusal]) as swapped:
            with contextlib.redirect_stdout(io.StringIO()):
                installed.applications(self.folders)

        # Assert
        swapped.assert_called_once()


class MoveIn(Fixture):
    """The case's order and refusals; nothing is started and nothing is copied."""

    def moved(self, problem: bool = False) -> mock.Mock:
        """Run the case with the move itself replaced by a row; return what stood in for it."""
        row = core.Row("the move", "-", "-", "-", not problem)
        with mock.patch.object(installed, "move_into", return_value=[row]) as moved:
            with contextlib.redirect_stdout(io.StringIO()):
                installed.move_in(self.folders)
        return moved

    def test_it_needs_the_owners_leave(self):
        # Act and assert
        self.assertTrue(probe.CASES["move-in"].applications)

    def test_v1_is_told_to_show_itself_then_place_then_start(self):
        # Arrange
        app = self.roots[0] / core.BUNDLE_NAME
        self.enterContext(mock.patch.object(core, "copy_build"))
        self.enterContext(mock.patch.object(core, "system_verdict", return_value=core.SOUND))
        self.enterContext(mock.patch.object(installed.screen, "watching"))
        self.enterContext(mock.patch.object(installed.screen, "samples_of", return_value=[]))
        self.enterContext(mock.patch.object(installed, "system_account",
                                            return_value=(installed.Account(0, []), installed.Account(0, []))))

        # Act
        with mock.patch.object(core, "start_watched", return_value=([], [])) as started:
            with contextlib.redirect_stderr(io.StringIO()):
                installed.move_into(self.roots[0], self.folders)

        # Assert
        started.assert_called_once_with(self.folders.work / "move-in" / core.BUNDLE_NAME, [
            ("dock", 3), ("place", core.SUPPORT / "staged" / core.BUNDLE_NAME, app), ("start", "exec", app),
            ("dock", 8)])

    def test_a_probe_in_either_folder_refuses_the_case(self):
        for root in (0, 1):
            with self.subTest(root=root):
                # Arrange
                there = self.bundle(core.BUNDLE_NAME, core.IDENTIFIER, root)

                # Act
                with mock.patch.object(installed, "move_into") as moved:
                    with self.assertRaisesRegex(core.ProbeFailed, "already"):
                        installed.move_in(self.folders)

                # Assert
                moved.assert_not_called()
                installed.remove_copy(there, self.folders)

    def test_applications_is_first_and_the_players_own_second(self):
        # Act and assert
        self.assertEqual([call.args[0] for call in self.moved().call_args_list], list(self.roots))

    def test_the_first_folder_against_expectation_ends_the_case(self):
        # Act and assert
        self.assertEqual([call.args[0] for call in self.moved(problem=True).call_args_list], [self.roots[0]])


class MovedRow(unittest.TestCase):
    """What passes as a move: the probe's lines and Launch Services' records."""
    OLD, NEW = Path("/work/move-in/P.app"), Path("/Applications/P.app")
    BEFORE = Seen("7", str(OLD), "Foreground", "1")
    HIDDEN = Seen("7", str(NEW), "UIElement", "2")
    SHOWN = Seen("7", str(NEW), "Foreground", "2")

    def agrees(self, seen: list[Seen], place: str = "ok", start: str = "ok", answered: Path | None = NEW) -> bool:
        said = [("1", self.OLD, "dock", "ok"), ("1", self.OLD, "place", place), ("1", self.OLD, "start", start)]
        said += [("2", answered, "dock", "ok")] if answered is not None else []
        lines = [dict(version=version, pid="7", self=str(path), verb=verb, result=result, ms="0")
                 for version, path, verb, result in said]
        folders = core.Folders(Path("/build"), Path("/work"))
        return installed.moved_row(self.OLD, self.NEW, lines, seen, folders).agrees

    def test_version_2_shown_at_the_new_place_agrees(self):
        # Act and assert
        self.assertIs(self.agrees([self.BEFORE, self.HIDDEN, self.SHOWN]), True)

    def test_a_refused_place_or_start_is_a_failure(self):
        # Act and assert
        for refusal in ({"place": "errno:1:EPERM"}, {"start": "errno:13:EACCES"}):
            self.assertIs(self.agrees([self.BEFORE, self.SHOWN], **refusal), False)

    def test_silence_from_version_2_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees([self.BEFORE, self.SHOWN], answered=None), False)

    def test_version_2_answering_from_the_old_place_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees([self.BEFORE, self.SHOWN], answered=self.OLD), False)

    def test_version_2_known_by_the_old_place_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees([self.BEFORE, Seen("7", str(self.OLD), "Foreground", "2"), self.SHOWN]), False)

    def test_version_1_known_by_the_new_place_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees([self.BEFORE, Seen("7", str(self.NEW), "Foreground", "1"), self.SHOWN]), False)

    def test_a_dock_record_that_stays_or_ends_at_the_old_place_is_a_failure(self):
        # Act and assert
        for seen in ([self.BEFORE], [self.BEFORE, self.SHOWN, self.BEFORE]):
            self.assertIs(self.agrees(seen), False)

    def test_a_dock_record_that_returns_to_the_old_place_is_a_failure(self):
        for name, seen in (("and stays", [self.BEFORE, self.SHOWN, self.BEFORE]),
                           ("and leaves again", [self.BEFORE, self.SHOWN, self.BEFORE, self.SHOWN])):
            with self.subTest(name):
                # Act and assert
                self.assertIs(self.agrees(seen), False)

    def test_version_2_that_never_shows_in_the_dock_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees([self.BEFORE, self.HIDDEN]), False)

    def test_a_version_1_never_seen_in_the_dock_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees([self.HIDDEN, self.SHOWN]), False)

    def test_no_record_at_all_is_a_failure(self):
        # Act and assert
        self.assertIs(self.agrees([]), False)


class Image(unittest.TestCase):
    def test_the_quarantine_value_is_a_browser_download(self):
        # Act and assert
        self.assertEqual(installed.quarantine_value(0x65000000), "0083;65000000;Safari;")

    def test_the_image_is_marked_with_the_quarantine_value(self):
        # Act and assert
        self.assertEqual(installed.quarantine_args(Path("/i.dmg"), 0x65000000),
                         ["xattr", "-w", "com.apple.quarantine", "0083;65000000;Safari;", Path("/i.dmg")])

    def test_the_images_volume_is_not_named_as_the_games(self):
        # Act
        args = installed.image_args(Path("/folder"), Path("/i.dmg"))

        # Assert
        self.assertEqual(args[args.index("-volname") + 1], core.NAME)

    def test_the_steps_name_the_image(self):
        # Act and assert
        self.assertIn("/b/i.dmg", installed.owner_steps(Path("/b/i.dmg")))

    def test_the_steps_say_that_nothing_appears(self):
        # Act and assert
        self.assertIn("no window and no Dock icon", installed.owner_steps(Path("/i.dmg")))

    def test_the_steps_are_the_four_and_a_second_opening(self):
        # Act
        steps = [line for line in installed.owner_steps(Path("/i.dmg")).splitlines() if line[:1].isdigit()]

        # Assert
        self.assertEqual([step[:2] for step in steps], ["1.", "2.", "3.", "4.", "5."])


HEAD = "Timestamp                       Thread     Type        Activity             PID    TTL  \n"


def entry(second: int, message: str) -> str:
    return (f"2026-12-26 10:00:{second:02}.000000-0600 0x1 Default 0x2 9 0 tccd: [com.apple.TCC:access] "
            f"{message}\n")


class Account(unittest.TestCase):
    ABOUT = entry(5, f"AUTHREQ_ATTRIBUTION: msgID=7.1, attribution={{identifier={core.IDENTIFIER}}}")
    OTHER = entry(5, "AUTHREQ_ATTRIBUTION: msgID=8.1, attribution={identifier=org.example.other}")

    def test_only_entries_about_the_probe_are_kept(self):
        # Act
        account = installed.account_of(HEAD + self.OTHER + self.ABOUT)

        # Assert
        self.assertEqual(account, installed.Account(2, [self.ABOUT.rstrip("\n")]))

    def test_the_result_of_the_probes_request_is_kept_by_its_message(self):
        # Arrange
        result = entry(6, "AUTHREQ_RESULT: msgID=7.1, authValue=0, authReason=5")
        others = entry(6, "AUTHREQ_RESULT: msgID=7.12, authValue=0, authReason=5")

        # Act
        account = installed.account_of(self.ABOUT + result + others)

        # Assert
        self.assertEqual(account.about, [self.ABOUT.rstrip("\n"), result.rstrip("\n")])

    def test_a_further_line_belongs_to_its_entry(self):
        # Act
        account = installed.account_of(entry(5, "one") + f"  path=/Applications/{core.BUNDLE_NAME}\n")

        # Assert
        self.assertEqual((account.total, len(account.about)), (1, 1))

    def test_entries_from_before_the_case_are_left_out(self):
        # Act and assert
        self.assertEqual(installed.account_of(self.ABOUT, since="2026-12-26 10:00:06").total, 0)

    def test_an_empty_log_is_not_a_pass(self):
        # Act and assert
        self.assertIs(installed.tcc_row(installed.account_of(HEAD)).agrees, False)

    def test_a_log_with_nothing_about_the_probe_is_not_a_pass(self):
        # Act and assert
        self.assertIs(installed.tcc_row(installed.Account(70, [])).agrees, False)

    def test_a_refusal_or_a_question_is_not_a_pass(self):
        # Act and assert
        for value in ("authValue=0", "authValue=1", "AUTHREQ_PROMPTING"):
            row = installed.tcc_row(installed.Account(4, [value]))
            self.assertIs(row.agrees, False)

    def test_a_log_with_no_refusal_agrees(self):
        # Act and assert
        self.assertIs(installed.tcc_row(installed.Account(4, ["authValue=2"])).agrees, True)

    def test_the_launch_query_is_not_a_refusal(self):
        # Arrange
        query = "AUTHREQ_CTX: msgID=9.1, service=kTCCServiceDeveloperTool, preflight=yes, query=1"

        # Act
        row = installed.tcc_row(installed.Account(4, [query, "AUTHREQ_RESULT: msgID=9.1, authValue=0"]))

        # Assert
        self.assertIs(row.agrees, True)

    def test_a_refusal_beside_a_launch_query_still_counts(self):
        # Arrange
        query = "AUTHREQ_CTX: msgID=9.1, service=kTCCServiceDeveloperTool, preflight=yes, query=1"
        guard = "AUTHREQ_CTX: msgID=9.2, service=kTCCServiceSystemPolicyAppBundles, preflight=no, query=1"

        # Act
        row = installed.tcc_row(installed.Account(4, [query, guard, "AUTHREQ_RESULT: msgID=9.2, authValue=0"]))

        # Assert
        self.assertIs(row.agrees, False)

    def test_the_kernels_denial_or_silence_is_not_a_pass(self):
        # Act and assert
        for about in (["Sandbox: UpdateProbe(9) deny(1) file-write-unlink"], []):
            self.assertIs(installed.sandbox_row(installed.Account(len(about), about)).agrees, False)

    def test_a_denial_to_another_process_is_not_the_probes(self):
        # Arrange
        entry_text = f"Sandbox: managedcorespotlightd(9) deny(1) file-read-metadata /Volumes/{core.NAME}"

        # Act and assert
        self.assertIs(installed.sandbox_row(installed.Account(1, [entry_text])).agrees, True)

    def test_the_kernels_exception_agrees(self):
        # Act and assert
        self.assertIs(installed.sandbox_row(installed.Account(1, ["registered exception"])).agrees, True)

    def test_the_docks_turned_down_request_is_counted_and_is_not_the_probes(self):
        # Arrange
        rejected = ("(Sandbox) sandboxd rejected approval request from Dock for kTCCServiceSystemPolicyAppBundles"
                    f" (/w/{core.BUNDLE_NAME}): would require prompt")

        # Act
        row = installed.sandbox_row(installed.Account(1, [rejected]))

        # Assert
        self.assertEqual((row.agrees, "1 requests by the Dock turned down without a prompt" in row.system),
                         (True, True))

    def test_the_probes_own_turned_down_request_is_a_denial(self):
        # Arrange
        rejected = (f"sandboxd rejected approval request from {core.EXECUTABLE} for"
                    " kTCCServiceSystemPolicyAppBundles (/w/x.app): would require prompt")

        # Act and assert
        self.assertIs(installed.sandbox_row(installed.Account(1, [rejected])).agrees, False)

    def test_a_log_that_hangs_says_what_was_waited_for(self):
        # Arrange
        hung = subprocess.TimeoutExpired("log", 120)

        # Act and assert
        with mock.patch.object(installed.subprocess, "run", side_effect=hung):
            with self.assertRaisesRegex(core.ProbeFailed, "log show"):
                installed.system_account("3m")


def listen(result: str = "authValue=1", preflight: str = "yes", service: str = "ListenEvent",
           message: str = "77.1") -> str:
    """A query as an app in the Dock leaves it, and its answer."""
    return (entry(5, f"REQUEST: sender_pid=77, function=TCCAccessRequest, msgID={message}")
            + entry(5, f"AUTHREQ_CTX: msgID={message}, service=kTCCService{service}, preflight={preflight}, query=1")
            + entry(5, f"AUTHREQ_ATTRIBUTION: msgID={message}, requesting={{identifier={core.IDENTIFIER}, pid=77,}}")
            + entry(5, f"AUTHREQ_RESULT: msgID={message}, {result}, authReason=5"))


def disclosure(sender: int = 77, identifier: str = core.IDENTIFIER, activity: str = "0x9") -> str:
    """The request an app makes as it shows itself, with its check and the replies."""
    return "".join(entry(6, message).replace(" 0x2 9 ", f" {activity} 9 ") for message in (
        f"REQUEST: sender_pid={sender}, function=TCCAccessLaunchDisclosurePromptIfNeeded, msgID={sender}.2",
        f"#ManagedTCCDefaults showing the prompt for {identifier}",
        "REQUEST: sender_pid=9, function=TCCAccessCheckIfDisclosurePromptIsNeeded, msgID=(null)",
        "REPLY: (0) function=TCCAccessCheckIfDisclosurePromptIsNeeded, msgID=(null)",
        f"REPLY: (501) function=TCCAccessLaunchDisclosurePromptIfNeeded, msgID={sender}.2"))


class DockEntries(unittest.TestCase):
    """What an app leaves in the privacy system's log by showing in the Dock (ruling R10)."""

    def row(self, text: str, watched: bool = True) -> core.Row:
        return installed.tcc_row(installed.account_of(text), watched)

    def test_the_two_counted_kinds_agree(self):
        # Act and assert
        self.assertIs(self.row(listen() + disclosure()).agrees, True)

    def test_they_are_counted_apart(self):
        # Act
        said = self.row(listen() + listen() + disclosure()).system

        # Assert
        self.assertIn("2 Dock queries (ListenEvent, preflight, answered unknown), 1 disclosure requests"
                      " (1 checks, 1 notes of managed defaults); 0 refusals or questions besides", said)

    def test_a_listen_event_request_that_is_no_preflight_is_a_failure(self):
        # Act and assert
        self.assertIs(self.row(listen(preflight="no")).agrees, False)

    def test_a_listen_event_query_answered_otherwise_is_a_failure(self):
        # Act and assert
        for result in ("authValue=0", "authValue=2", "error=(null)"):
            with self.subTest(result=result):
                self.assertIs(self.row(listen(result)).agrees, False)

    def test_another_service_is_a_failure_whatever_its_answer(self):
        # Act and assert
        for result in ("authValue=1", "authValue=2"):
            with self.subTest(result=result):
                self.assertIs(self.row(listen(result, service="ScreenCapture")).agrees, False)

    def test_a_message_number_used_again_hides_nothing(self):
        # Act and assert
        self.assertIs(self.row(listen(preflight="no") + listen()).agrees, False)

    def test_another_function_of_the_probes_is_a_failure(self):
        # Arrange
        other = entry(6, "REQUEST: sender_pid=77, function=TCCAccessSetInternal, msgID=77.3")

        # Act and assert
        self.assertIs(self.row(listen() + other).agrees, False)

    def test_another_line_about_a_prompt_in_the_same_activity_is_a_failure(self):
        # Arrange
        other = entry(6, "displaying prompt").replace(" 0x2 9 ", " 0x9 9 ")

        # Act and assert
        self.assertIs(self.row(listen() + disclosure() + other).agrees, False)

    def test_a_disclosure_with_no_window_watch_is_a_failure(self):
        # Act and assert
        self.assertIs(self.row(listen() + disclosure(), watched=False).agrees, False)

    def test_another_apps_disclosure_is_not_the_probes(self):
        # Arrange
        others = disclosure(88, "org.example.other", "0x8")

        # Act
        account = installed.account_of(listen() + others)

        # Assert
        self.assertEqual(len(account.about), 4)


if __name__ == "__main__":
    unittest.main()
