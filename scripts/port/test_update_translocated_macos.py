"""Tests for the plain parts of the translocated-copy measurement (update_translocated_macos.py, FORK-095,
UPD-008 Task 1): the environment and `open` command the game gets, what `start` refuses, and how its log,
its state and the system's log are read into the gate's rows.

They sign nothing, mount nothing, send nothing and start no game, so CI's tests job runs them on Linux.
"""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import update_e2e_macos_checks as checks  # noqa: E402  (beside this file)
import update_translocated_macos as tool  # noqa: E402
import update_translocated_macos_read as reading  # noqa: E402

WORK = checks.ROOT / "build/mac/update-translocated"
LAYOUT = checks.Layout(WORK)
ROM = checks.ROOT / "rom.z64"
DOWNLOADS = "http://127.0.0.1:5000/releases"
TRANSLOCATED = "/private/var/folders/x/T/AppTranslocation/ID/d/Iron Sights.app"
APPS = str(LAYOUT.app.parent)
PLACED = f"{APPS}/Iron Sights.app"
IMAGE_APP = Path("/Volumes/Iron Sights Translocated Test/Iron Sights.app")


def log(*texts: str) -> list:
    """The updater's lines as reading.log_lines gives them, one a second from 1000."""
    return reading.log_lines("".join(f"{1000 + at} build 1300: {text}\n" for at, text in enumerate(texts)))


MOVE = ("this copy cannot replace itself: its folder cannot be written",
        "checking for a newer build at launch",
        f"moving to {PLACED} without asking",
        "signature check: 37 ms",
        f"installed (placed build 200 at {PLACED})",
        f"starting {PLACED}",
        "start 1 of build 200 after its install",
        "build 200 reached the legal screen; the previous build's files are removed",
        f"told the player of the move to {PLACED}")
STATE = f"moved_to={PLACED}\nmoved_from={TRANSLOCATED}\n"
SEEN = [TRANSLOCATED + "/Contents/MacOS/IronSights", PLACED + "/Contents/MacOS/IronSights"]


def rows(lines: list, state: str = STATE, programs: list = SEEN, again_at: float | None = None) -> dict:
    return {row.name: row for row in reading.log_rows(lines, state, programs, APPS, again_at)}


class OpenCommand(unittest.TestCase):
    def test_the_game_gets_the_test_switches_and_folders_of_its_own(self):
        # Act
        env = tool.game_environment(LAYOUT, ROM, DOWNLOADS)

        # Assert
        wanted = {"GE_UPDATE_TEST_DOWNLOADS": DOWNLOADS, "GE_UPDATE_TEST_BUILD": "100", "GE_UPDATE_TEST_CI": "1",
                  "GE_UPDATE_TEST_APPS": APPS, "GE_DATA_ROOT": str(LAYOUT.data), "GE_ROM": str(ROM),
                  "HOME": str(LAYOUT.home)}
        self.assertEqual({name: env.get(name) for name in wanted}, wanted)

    def test_a_run_by_hand_is_shown_reads_input_and_has_no_frame_limit(self):
        env = tool.game_environment(LAYOUT, ROM, DOWNLOADS)

        self.assertFalse({"GE_FRAMES", "GE_NOINPUT", "GE_WINDOW_HIDDEN", "SDL_MAC_BACKGROUND_APP"} & set(env))

    def test_the_one_folder_a_move_may_use_is_under_the_work_folder(self):
        env = tool.game_environment(LAYOUT, ROM, DOWNLOADS)

        self.assertNotIn(":", env["GE_UPDATE_TEST_APPS"])
        self.assertTrue(Path(env["GE_UPDATE_TEST_APPS"]).is_relative_to(WORK))

    def test_open_takes_each_variable_the_two_output_files_and_the_app_last(self):
        # Act
        arguments = tool.open_args({"A": "1", "B": "two words"}, Path("/w/out"), Path("/w/err"), IMAGE_APP)

        # Assert
        self.assertEqual(arguments, ["open", "--env", "A=1", "--env", "B=two words", "--stdout", "/w/out",
                                     "--stderr", "/w/err", str(IMAGE_APP)])


class StartRefuses(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.rom = Path(temporary.name) / "rom.z64"
        self.rom.write_bytes(b"rom")

    def problem(self, **changed) -> str | None:
        given = {"app": IMAGE_APP, "apps": LAYOUT.app.parent, "data": LAYOUT.data, "rom": self.rom, "work": WORK,
                 **changed}
        return tool.start_problem(**given)

    def test_nothing_when_all_is_in_its_place(self):
        self.assertIsNone(self.problem())

    def test_an_app_that_is_not_on_a_mounted_volume(self):
        for app in (LAYOUT.app, Path("/Applications/Iron Sights.app"), Path("/Volumes/../Applications/x.app")):
            with self.subTest(app):
                self.assertIn("/Volumes/", self.problem(app=app))

    def test_a_real_applications_folder_or_one_inside_it(self):
        for apps in ("/Applications", "/Applications/Games", "/Users/someone/Applications",
                     "/users/someone/applications/x", "/System/Volumes/Data/Applications"):
            with self.subTest(apps):
                self.assertIn("Applications folder", self.problem(apps=Path(apps)))

    def test_a_data_root_outside_the_work_folder(self):
        for data in (Path("/Users/someone/data"), WORK / "../elsewhere"):
            with self.subTest(data):
                self.assertIn("data root", self.problem(data=data))

    def test_a_rom_that_is_not_there(self):
        self.assertIn("ROM", self.problem(rom=self.rom.with_name("absent")))

    def test_a_rom_inside_the_folder_that_is_emptied(self):
        work = self.rom.parent

        self.assertIn("--rom is inside", self.problem(work=work, data=work / "run dir/data"))

    def test_a_game_that_is_not_a_test_build(self):
        with tempfile.TemporaryDirectory() as temporary:
            app = Path(temporary) / "Iron Sights.app"
            (app / "Contents/MacOS").mkdir(parents=True)
            (app / checks.PROGRAM).write_bytes(b"a release, with the updater and no test switch")

            self.assertFalse(tool.is_test_game(app))
            (app / checks.PROGRAM).write_bytes(b"..GE_UPDATE_TEST_APPS\0..")
            self.assertTrue(tool.is_test_game(app))


class Processes(unittest.TestCase):
    def test_only_the_measured_games_are_named_never_the_installed_one(self):
        # Arrange
        listing = (f"  11 {TRANSLOCATED}/Contents/MacOS/IronSights\n"
                   "  12 /Applications/Iron Sights.app/Contents/MacOS/IronSights\n"
                   f"  13 {PLACED}/Contents/MacOS/IronSights\n"
                   "  14 /usr/bin/true\n")

        # Act
        found = tool.measured_games(listing, WORK)

        # Assert
        self.assertEqual(sorted(found), [11, 13])


class LogRows(unittest.TestCase):
    def test_a_line_is_its_time_and_the_updaters_words(self):
        self.assertEqual(reading.log_lines("1000 build 1300: a: b\nnot a line\n"), [(1000.0, "a: b")])

    def test_a_whole_move_meets_every_row_the_log_can_answer(self):
        found = rows(log(*MOVE))

        for name in ("own path", "taken for", "move", "pop-up", "moved_from"):
            with self.subTest(name):
                self.assertEqual(found[name].verdict, reading.MET)

    def test_each_row_shows_the_line_that_answers_it(self):
        found = rows(log(*MOVE))

        self.assertIn(f"moving to {PLACED} without asking", found["taken for"].evidence)
        self.assertIn(f"told the player of the move to {PLACED}", found["pop-up"].evidence)

    def test_a_game_that_was_not_translocated_fails_the_path(self):
        plain = "/Volumes/x/Iron Sights.app"

        found = rows(log(*MOVE), state=f"moved_from={plain}\n", programs=[plain + "/Contents/MacOS/IronSights"])

        self.assertEqual(found["own path"].verdict, reading.NOT_MET)
        self.assertEqual(found["moved_from"].verdict, reading.NOT_MET)

    def test_a_move_to_a_folder_that_is_not_the_tests_fails(self):
        texts = [text.replace(PLACED, "/Applications/Iron Sights.app") for text in MOVE]

        self.assertEqual(rows(log(*texts))["taken for"].verdict, reading.NOT_MET)

    def test_a_move_that_was_never_confirmed_fails(self):
        texts = [text for text in MOVE if "legal screen" not in text]

        self.assertEqual(rows(log(*texts))["move"].verdict, reading.NOT_MET)

    def test_a_pop_up_shown_twice_fails(self):
        self.assertEqual(rows(log(*MOVE, MOVE[-1]))["pop-up"].verdict, reading.NOT_MET)

    def test_what_only_a_person_sees_is_left_to_the_owner(self):
        found = rows(log(*MOVE))

        self.assertEqual(found["macOS's questions"].verdict, reading.OWNER)

    def test_the_time_of_the_signature_check_is_read_or_said_to_be_unread(self):
        self.assertIn("37 ms", rows(log(*MOVE))["signature time"].evidence)
        self.assertEqual(rows(log("nothing"))["signature time"].verdict, reading.UNREAD)

    def test_the_second_start_is_unread_until_it_was_made(self):
        self.assertEqual(rows(log(*MOVE))["opened again"].verdict, reading.UNREAD)

    def test_the_second_start_must_start_the_placed_app_with_no_second_pop_up(self):
        again = 1000.0 + len(MOVE)

        found = rows(log(*MOVE, f"starting {PLACED}"), again_at=again)
        told_again = rows(log(*MOVE, f"starting {PLACED}", MOVE[-1]), again_at=again)

        self.assertEqual(found["opened again"].verdict, reading.MET)
        self.assertEqual(told_again["opened again"].verdict, reading.NOT_MET)

    def test_a_second_start_whose_check_was_not_due_shows_nothing_either_way(self):
        again = 1000.0 + len(MOVE)

        found = rows(log(*MOVE, "not due (checked less than 12 hours ago)"), again_at=again)

        self.assertEqual(found["opened again"].verdict, reading.UNREAD)
        self.assertIn("--due", found["opened again"].evidence)


def entry(second: int, text: str) -> str:
    return f"2026-12-27 10:00:{second:02}.000000+0000 0x1 Default 0x0 7 0 tccd: {text}\n"


ASKS = entry(5, "AUTHREQ_CTX: msgID=7.1, function=TCCAccessRequest, service=kTCCServiceListenEvent,")
ABOUT = entry(5, "AUTHREQ_ATTRIBUTION: msgID=7.1, identifier=io.github.prizz.iron-sights, pid=7,")
ALLOWED = entry(6, "AUTHREQ_RESULT: msgID=7.1, authValue=2, authReason=4")
REFUSED = entry(6, "AUTHREQ_RESULT: msgID=7.1, authValue=0, authReason=5")
OTHER = entry(7, "AUTHREQ_CTX: msgID=9.1, service=kTCCServiceCamera, identifier=com.example.other, pid=9,")
SINCE = "2026-12-27 10:00:00"


class SystemLog(unittest.TestCase):
    def row(self, tcc: str, sandbox: str = "", execv: str = SINCE):
        return reading.system_row(tcc, sandbox, SINCE, execv)

    def test_each_service_asked_for_is_named_with_its_answer(self):
        found = self.row(ASKS + ABOUT + ALLOWED + OTHER)

        self.assertEqual(found.verdict, reading.MET)
        self.assertIn("kTCCServiceListenEvent: authValue=2", found.evidence)
        self.assertNotIn("Camera", found.evidence)

    def test_a_refusal_fails(self):
        self.assertEqual(self.row(ASKS + ABOUT + REFUSED).verdict, reading.NOT_MET)

    def test_a_denial_by_the_sandbox_fails(self):
        denial = entry(8, "Sandbox: IronSights(7) deny(1) file-write-create /x")

        self.assertEqual(self.row(ABOUT + ASKS + ALLOWED, denial).verdict, reading.NOT_MET)

    def test_a_log_with_nothing_about_the_game_is_unread_not_a_pass(self):
        self.assertEqual(self.row(OTHER).verdict, reading.UNREAD)

    def test_entries_before_the_start_are_left_out(self):
        early = REFUSED.replace("10:00:06", "09:59:00")

        self.assertEqual(self.row(ASKS + ABOUT + ALLOWED + early).verdict, reading.MET)


class SharedWithTheProbe(unittest.TestCase):
    """How an entry of `log show` is attributed is the probe tool's rule, with the game's names."""

    def test_the_entries_about_the_game_are_the_ones_the_probes_reader_gives(self):
        account = reading.installed.Account(1, ["from the probe's reader"])

        with mock.patch.object(reading.installed, "account_of", return_value=account) as read:
            self.assertEqual(reading.about_game("text", SINCE), account.about)

        read.assert_called_once_with("text", SINCE, identifier=tool.package.IDENTIFIER, names=())

    def test_the_sandbox_is_asked_and_read_as_the_probe_does(self):
        names = (tool.package.EXECUTABLE, "Iron Sights")

        self.assertEqual(reading.SANDBOX_PREDICATE, reading.installed.sandbox_predicate(*names))
        self.assertEqual(reading.DENIED, reading.installed.denied_pattern(*names))


class Cleaning(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.work = Path(temporary.name) / "work"
        for name in ("app a", "app b", "app b ad hoc", "run dir", "release", "dist"):
            (self.work / name).mkdir(parents=True)
        (self.work / tool.MARKER).write_text("made")
        (self.work / tool.IMAGE_NAME).write_bytes(b"image")

    def left(self) -> set:
        return {path.name for path in self.work.iterdir()}

    def test_the_two_prepared_apps_stay(self):
        tool.clean_folder(self.work, everything=False)

        self.assertEqual(self.left(), {"app a", "app b", tool.MARKER})

    def test_all_takes_the_folder(self):
        tool.clean_folder(self.work, everything=True)

        self.assertFalse(self.work.exists())

    def test_a_folder_this_tool_did_not_make_is_left_alone(self):
        (self.work / tool.MARKER).unlink()

        with self.assertRaises(tool.Stop):
            tool.clean_folder(self.work, everything=True)
        self.assertIn("run dir", self.left())


    def test_the_other_tools_folder_is_left_alone(self):
        (self.work / tool.MARKER).unlink()
        (self.work / checks.MARKER).write_text("update_e2e_macos.py's")

        with self.assertRaises(tool.Stop):
            tool.clean_folder(self.work, everything=True)
        self.assertIn("run dir", self.left())


class ImageName(unittest.TestCase):
    def test_the_image_is_written_with_a_volume_of_its_own_and_the_name_is_put_back(self):
        # Arrange
        before = tool.package.VOLUME_NAME

        # Act
        with tool.own_volume_name():
            arguments = tool.package_macos.hdiutil_create_args(Path("f"), Path("i"))

        # Assert
        self.assertEqual(arguments[arguments.index("-volname") + 1], "Iron Sights Translocated Test")
        self.assertEqual(tool.package.VOLUME_NAME, before)


class Sends(unittest.TestCase):
    """Without --notarize nothing may reach Apple."""

    def prepared(self, notarize: bool, only_image: bool = False) -> tuple:
        sent, images = [], []
        identity = tool.package_macos.Identity("A" * 40, "developer-id")

        def made(app, output, maybe_identity=None, maybe_notarize=None):
            images.append((maybe_identity, maybe_notarize is not None))
            if maybe_notarize is not None:
                maybe_notarize(output / "i.dmg", "image")
            return output / "i.dmg"

        def submit(path, kind):
            sent.append(kind)
            return []

        with mock.patch.object(tool.package_macos, "make_image", made):
            tool.send_and_image(Path("a"), Path("b"), Path("dist"), identity, submit if notarize else None,
                                only_image)
        return sent, images, identity

    def test_without_notarize_nothing_is_sent_and_the_image_gets_no_timestamped_signature(self):
        sent, images, _ = self.prepared(notarize=False)

        self.assertEqual((sent, images), ([], [(None, False)]))

    def test_notarize_sends_the_image_and_build_200s_app(self):
        sent, images, identity = self.prepared(notarize=True)

        self.assertEqual((sorted(sent), images), (["app", "image"], [(identity, True)]))

    def test_one_send_is_the_image(self):
        sent, _, _ = self.prepared(notarize=True, only_image=True)

        self.assertEqual(sent, ["image"])


if __name__ == "__main__":
    unittest.main()
