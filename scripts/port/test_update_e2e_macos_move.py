"""Tests for the pure parts of the move's end-to-end cases (update_e2e_macos_move.py, UPD-007 Task 8).

They sign, attach and start nothing, so CI's tests job runs them on Linux too. For each case there is a
piece of evidence that passes, and for each of its checks one that fails it: a check no evidence fails is
itself a failure here.
"""
import contextlib
from dataclasses import replace
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos  # noqa: E402  (beside this file)
import package_macos_archive as archive  # noqa: E402
import package_macos_checks as package  # noqa: E402
import update_e2e_macos as tool  # noqa: E402
import update_e2e_macos_checks as checks  # noqa: E402
import update_e2e_macos_move as cases  # noqa: E402
import update_e2e_macos_move_checks as verdicts  # noqa: E402

BUILD = checks.ROOT / "build"
LAYOUT = verdicts.MoveLayout(BUILD / "mac/update-e2e")
FIRST, SECOND = LAYOUT.destinations
OLD = {"Contents/MacOS/IronSights": (b"game", True)}
NEW = {**OLD, checks.NEW_FILE: (b"new", False)}
FOREIGN = {**NEW, "Contents/_CodeSignature/CodeResources": (b"another signer", False)}
NOTHING_THERE = ({}, {})
CHECKED = (f"/releases/latest/download/{package_macos.BUILD_INFO_NAME}",
           f"/releases/download/{checks.TAG}/{package.SUMS_NAME}")
FETCHED = (*CHECKED, f"/releases/download/{checks.TAG}/{archive.ARCHIVE_NAME}")
SIGNATURE = "signature check: 10 ms"
FOUND = (verdicts.CANNOT_REPLACE, verdicts.CHECKING, verdicts.AVAILABLE)
CONFIRMED = f"{checks.CONFIRMED}; the previous build's files are removed"
IDLE = ("lock", "log.txt", "state.txt")
LEFT = f"{verdicts.LEFT_ALONE}{FIRST} (status -67050)"


def lines(*texts: str) -> list:
    """The updater's log lines, one a second."""
    return [(float(at), f"1798326544 build 1243: {text}") for at, text in enumerate(texts)]


def texts_of(moved: verdicts.Moved) -> list:
    return [line.split(": ", 1)[1] for _, line in moved.run.lines]


def unasked(app: Path) -> tuple:
    return *FOUND, f"moving to {app} without asking", checks.LOOKING


def told(app: Path) -> str:
    return f"told the player of the move to {app}"


def placed(app: Path) -> tuple:
    return SIGNATURE, f"installed (placed build 200 at {app})", f"starting {app}", checks.FIRST_START, CONFIRMED, \
        told(app)


def state(app: Path, result: str, *more: str) -> str:
    return "\n".join(("last_check=5", "outcome=4", verdicts.state_result(result), f"moved_to={app}",
                      f"moved_from={LAYOUT.app}", f"move_told={app}", *more)) + "\n"


def edited(moved: verdicts.Moved, **run) -> verdicts.Moved:
    """MOVED with its run's own evidence changed."""
    return replace(moved, run=replace(moved.run, **run))


def without(moved: verdicts.Moved, text: str) -> verdicts.Moved:
    return edited(moved, lines=lines(*(line for line in texts_of(moved) if not line.startswith(text))))


def adding(moved: verdicts.Moved, *texts: str) -> verdicts.Moved:
    return edited(moved, lines=lines(*texts_of(moved), *texts))


def losing(moved: verdicts.Moved, row: str) -> verdicts.Moved:
    kept = [line for line in moved.run.state.splitlines() if not line.startswith(row)]
    return edited(moved, state="\n".join(kept) + "\n")


MOVED = verdicts.Moved(
    layout=LAYOUT, apps=(NEW, {}), places=("first", f"first/{archive.BUNDLE_NAME}"), verified=(True, False),
    run=checks.Evidence(old=OLD, new=NEW, app=OLD, beside=(archive.BUNDLE_NAME,), updates=IDLE, requests=FETCHED,
                        lines=lines(*unasked(FIRST), *placed(FIRST)),
                        state=state(FIRST, f"placed build 200 at {FIRST}"), frame_limit=True, verifies=True,
                        maybe_player=checks.PLAYER_BYTES, maybe_running=str(FIRST / checks.PROGRAM)))
STAYED = replace(edited(MOVED, requests=CHECKED, maybe_running=None), apps=NOTHING_THERE, places=("first",),
                 verified=(False, False))
NOTIFIED = edited(STAYED, lines=[(at * 6, line) for at, line in lines(*FOUND[1:])], state="last_check=5\n")
PRESSED_MOVE = edited(MOVED, lines=lines(*FOUND[1:], verdicts.PRESS_MOVE, verdicts.FROM_MENU, *placed(FIRST)))
# The kept app and the journal, each there or not, as the polls after the first start found them.
BOTH, KEPT_ALONE, JOURNAL_ALONE, NEITHER = (True, True), (True, False), (False, True), (False, False)
REPLACED = replace(MOVED, maybe_kept_at_start=OLD, kept_polls=(BOTH, NEITHER))
THERE = f"build 200 is already at {FIRST}"
STARTED = edited(MOVED, requests=CHECKED, state=state(FIRST, THERE), lines=lines(
    *unasked(FIRST), SIGNATURE, f"installed ({THERE})", f"starting {FIRST}", told(FIRST)))
TOLD_BEFORE = edited(MOVED, lines=[], requests=())
BESIDE = replace(
    edited(MOVED, maybe_running=str(SECOND / checks.PROGRAM), state=state(SECOND, f"placed build 200 at {SECOND}"),
           lines=lines(LEFT, *unasked(SECOND), *placed(SECOND))),
    apps=(FOREIGN, NEW), verified=(True, True),
    places=("first", f"first/{archive.BUNDLE_NAME}", "second", f"second/{archive.BUNDLE_NAME}"))
KILLED = edited(MOVED, status=-9, updates=(*IDLE, "journal.txt"), lines=MOVED.run.lines[:-3],
                journal=f"tag=x\nbuild=200\napp={FIRST}\nstaged=/s\nprevious=/p\nold_id=0\nnew_id=7\nplanned\n"
                        f"move-new /s\ninstalled\n")
START_2 = edited(KILLED, status=0, lines=lines("start 2 of build 200 after its install"))
ROLLED_BACK = edited(STAYED, status=1, state="bad_build=200\n", lines=lines(
    f"the app in {FIRST.parent} did not start and was removed; open your other copy"))
AGAIN = edited(STAYED, lines=lines(*FOUND[:2], verdicts.SKIPPED_BAD))
PROGRAM = checks.Layout(LAYOUT.work).app / checks.PROGRAM
PRESSED = edited(MOVED, app=NEW, maybe_running=str(PROGRAM), state=f"outcome=4\nresult=installed: {checks.TAG}\n",
                 lines=lines(*FOUND[1:], verdicts.PRESS_INSTALL, verdicts.FROM_MENU, SIGNATURE,
                             f"installed (installed: {checks.TAG})", checks.RESTARTING, checks.FIRST_START, CONFIRMED))

UNTOUCHED = (lambda m: edited(m, app=NEW), "the image's app")
FETCHES = (lambda m: edited(m, requests=FETCHED), "never asked for the archive")
TOLD_NOTHING = (lambda m: adding(m, told(FIRST)), "told of no move")
STAYS = (  # a run that must place and start nothing
    UNTOUCHED, FETCHES, TOLD_NOTHING,
    (lambda m: replace(m, apps=(NEW, {})), "nothing was placed"),
    (lambda m: replace(m, places=("first", "second")), "nothing was placed"),
    (lambda m: edited(m, maybe_running=str(FIRST / checks.PROGRAM)), "no other app was started"),
    (lambda m: adding(m, f"starting {FIRST}"), "no other app was started"),
    (lambda m: edited(m, updates=(*IDLE, checks.TAG)), "nothing of the release is left"),
    (lambda m: edited(m, updates=(*IDLE, "journal.txt")), "nothing of the release is left"),
)
NOT_BY_ITSELF = ((lambda m: adding(m, f"moving to {FIRST} without asking"), "began a move by itself"),)
BECAME = (  # a run that ended as the moved app
    UNTOUCHED,
    (lambda m: adding(m, f"starting {FIRST}"), "it started one app, once"),
    (lambda m: edited(m, maybe_running=str(LAYOUT.app / checks.PROGRAM)), "the process first started"),
    (lambda m: edited(m, maybe_running=None), "the process first started"),
    (lambda m: replace(m, verified=(False, False)), "passes codesign"),
    (lambda m: losing(m, "moved_to="), "the state names both places"),
    (lambda m: losing(m, "moved_from="), "the state names both places"),
    (lambda m: losing(m, "outcome="), "the state names both places"),
    (lambda m: losing(m, "result="), "the state names both places"),
    (lambda m: edited(m, updates=(*IDLE, checks.TAG)), "Data/Updates holds no release folder"),
    (lambda m: edited(m, updates=(*IDLE, "journal.txt")), "Data/Updates holds no release folder"),
    (lambda m: replace(m, kept=OLD), "Data/Updates holds no release folder"),
    (lambda m: without(m, verdicts.TOLD), "told of the move once"),
    (lambda m: adding(m, *(line for line in texts_of(m) if line.startswith(verdicts.TOLD))), "told of the move once"),
    (lambda m: adding(without(m, verdicts.TOLD), told(LAYOUT.app)), "told of the move once"),
    (lambda m: losing(m, "move_told="), "names the place the player was told of"),
)
PLACES = (  # by a download
    *BECAME,
    (lambda m: without(m, verdicts.AVAILABLE), "the lines up to the download"),
    (lambda m: without(m, checks.CONFIRMED), "then the signature check"),
    (lambda m: without(m, checks.FIRST_START), "then the signature check"),
    (lambda m: adding(without(m, checks.CONFIRMED), CONFIRMED), "then the signature check"),
    (lambda m: edited(m, requests=CHECKED), "downloaded once"),
    (lambda m: edited(m, requests=(*FETCHED, FETCHED[-1])), "downloaded once"),
    (lambda m: replace(m, places=(*m.places, "third")), "no other folder or app"),
)
BY_ITSELF = (  # a launch that moved the app without asking
    (lambda m: without(m, verdicts.MOVING), "it said once"),
    (lambda m: adding(m, f"moving to {FIRST} without asking"), "it said once"),
    (lambda m: edited(m, lines=lines(*(line.replace(" without asking", "") for line in texts_of(m)))), "it said once"),
)
IN_ORDER = (lambda m: without(m, checks.LOOKING), "the lines up to the download")
OLD_IN_FIRST = (lambda m: replace(m, apps=(OLD, {})), "is byte for byte the new one")
CASES = {
    "move": (verdicts.move_results, MOVED, (
        *PLACES, *BY_ITSELF, IN_ORDER, OLD_IN_FIRST,
        (lambda m: adding(m, SIGNATURE), "the signature was checked once"))),
    "move, again": (verdicts.told_before_results, TOLD_BEFORE, (
        (lambda m: adding(m, told(FIRST)), "did not come again"),
        (lambda m: losing(m, "move_told="), "still names the move"),
        (lambda m: losing(m, "moved_to="), "still names the move"))),
    "notify, launch 1": (lambda m: verdicts.notified_results(m, 3), NOTIFIED, (
        *STAYS, *NOT_BY_ITSELF,
        (lambda m: edited(m, lines=[(at / 6, line) for at, line in m.run.lines]), "slow enough"),
        (lambda m: adding(m, verdicts.SKIPPED_HOLD), "was not held"),
        (lambda m: edited(m, lines=[(at, line.replace(": 200)", ": 300)")) for at, line in m.run.lines]),
         "found build 200", "slow enough"),
        (lambda m: edited(m, state=""), "names no move"),
        (lambda m: edited(m, state=f"{m.run.state}moved_to={FIRST}\n"), "names no move"))),
    "notify, launch 2": (verdicts.pressed_results, PRESSED_MOVE, (
        *PLACES, *NOT_BY_ITSELF, OLD_IN_FIRST,
        (lambda m: without(m, verdicts.PRESS_MOVE), "the lines up to the download", "pressed once"),
        (lambda m: adding(m, verdicts.PRESS_INSTALL), "pressed once"))),
    "replace": (verdicts.replace_results, REPLACED, (
        *PLACES, *BY_ITSELF, IN_ORDER, OLD_IN_FIRST,
        (lambda m: replace(m, maybe_kept_at_start={}), "was kept whole"),
        (lambda m: replace(m, maybe_kept_at_start=None), "was kept whole"),
        (lambda m: replace(m, kept_polls=(BOTH, JOURNAL_ALONE, NEITHER)), "as long as the journal"),
        (lambda m: adding(m, LEFT), "not left alone"))),
    "start": (verdicts.start_results, STARTED, (
        *BECAME, *BY_ITSELF, FETCHES, OLD_IN_FIRST,
        (lambda m: without(m, f"installed ({THERE})"), "came in order"),
        (lambda m: adding(m, f"installed (placed build 200 at {FIRST})"), "nothing was placed"),
        (lambda m: adding(m, checks.FIRST_START, CONFIRMED), "nothing was placed"),
        (lambda m: replace(m, places=(*m.places, "second")), "no other folder or app"))),
    "foreign": (lambda m: verdicts.foreign_results(m, FOREIGN), BESIDE, (
        *PLACES, *BY_ITSELF, IN_ORDER,
        (lambda m: replace(m, apps=(FOREIGN, OLD)), "is byte for byte the new one"),
        (lambda m: without(m, LEFT), "left alone, and the log says why"),
        (lambda m: replace(m, apps=(NEW, NEW)), "as it was"))),
    "killed": (verdicts.killed_results, KILLED, (
        UNTOUCHED, TOLD_NOTHING, *BY_ITSELF,
        (lambda m: without(m, f"starting {FIRST}"), "the move ran"),
        (lambda m: edited(m, status=0), "was killed before"),
        (lambda m: adding(m, checks.FIRST_START), "was killed before"),
        (lambda m: replace(m, apps=NOTHING_THERE), "unconfirmed"),
        (lambda m: edited(m, updates=IDLE), "unconfirmed"),
        (lambda m: edited(m, journal=m.run.journal.replace("old_id=0", "old_id=5")), "nothing was there"),
        (lambda m: edited(m, journal=m.run.journal.replace("move-new", "exchange")), "nothing was there"),
        (lambda m: replace(m, kept=OLD), "no app was kept"))),
    "start 2": (lambda m: verdicts.failed_start_results(m, 2), START_2, (
        UNTOUCHED, TOLD_NOTHING,
        (lambda m: edited(m, lines=lines(checks.FIRST_START)), "counted as start 2"),
        (lambda m: adding(m, CONFIRMED), "did not reach"),
        (lambda m: replace(m, apps=NOTHING_THERE), "still there"),
        (lambda m: edited(m, updates=IDLE), "still there"))),
    "start 3": (verdicts.rolled_back_results, ROLLED_BACK, (
        UNTOUCHED, TOLD_NOTHING,
        (lambda m: edited(m, lines=lines("start 3 of build 200 after its install")), "said once"),
        (lambda m: adding(m, *texts_of(m)), "said once"),
        (lambda m: adding(m, checks.RESTARTING), "said once"),
        (lambda m: edited(m, status=0), "status 1"),
        (lambda m: replace(m, apps=(NEW, {}), places=MOVED.places), "the folder is empty"),
        (lambda m: replace(m, places=()), "the folder is empty"),
        (lambda m: edited(m, state="bad_build=0\n"), "build 200 as bad"),
        (lambda m: edited(m, state=f"{m.run.state}moved_to={FIRST}\n"), "names no move any more"),
        (lambda m: edited(m, state=f"{m.run.state}moved_from={LAYOUT.app}\n"), "names no move any more"),
        (lambda m: edited(m, updates=(*IDLE, "journal.txt")), "the journal are gone"),
        (lambda m: edited(m, maybe_player=None), "player data"))),
    "image again": (verdicts.old_again_results, AGAIN, (
        *STAYS, *NOT_BY_ITSELF,
        (lambda m: without(m, verdicts.SKIPPED_BAD), "build 200 is skipped"))),
    "press": (lambda m: verdicts.press_install_results(m.run, PROGRAM), PRESSED, (
        (lambda m: without(m, verdicts.FROM_MENU), "the button and the run"),
        (lambda m: adding(m, verdicts.PRESS_INSTALL), "pressed once"),
        (lambda m: adding(m, f"moving to {FIRST} without asking"), "began a move by itself"),
        (lambda m: edited(m, state=f"{m.run.state}moved_to={FIRST}\n"), "names no move"),
        (lambda m: adding(m, SIGNATURE), "was timed, once"),
        (lambda m: without(m, checks.CONFIRMED), "in that order"),
        (lambda m: adding(m, checks.RESTARTING), "restarted once"),
        (lambda m: edited(m, maybe_running=None), "the process first started"),
        (lambda m: edited(m, app=OLD), "marker file", "byte for byte the new one"),
        (lambda m: edited(m, updates=(*IDLE, checks.TAG)), "are gone"),
        (lambda m: edited(m, state="outcome=3\n"), "records the install"))),
}


def failures(results: dict) -> list:
    return [name for name, passed in results.items() if not passed]


class Verdicts(unittest.TestCase):
    def test_each_case_passes_when_it_went_right(self):
        for case, (results, right, _) in CASES.items():
            with self.subTest(case):
                self.assertEqual(failures(results(right)), [])

    def test_each_wrong_piece_of_evidence_fails_the_checks_it_should(self):
        for case, (results, right, wrongs) in CASES.items():
            for number, (change, *names) in enumerate(wrongs):
                failed = failures(results(change(right)))
                with self.subTest(case, number=number, names=names, failed=failed):
                    for name in names:
                        self.assertTrue(any(name in found for found in failed))

    def test_every_check_of_every_case_is_failed_by_some_evidence(self):
        for case, (results, right, wrongs) in CASES.items():
            failed = {name for change, *_ in wrongs for name in failures(results(change(right)))}
            with self.subTest(case):
                self.assertEqual(set(results(right)) - failed, set())

    def test_a_run_that_left_nothing_passes_no_case(self):
        nothing = verdicts.Moved(LAYOUT, checks.Evidence(old={}, new={}, status=None))
        for case, (results, _, _) in CASES.items():
            with self.subTest(case):
                self.assertIn(False, results(nothing).values())

    def test_an_app_placed_in_the_wrong_folder_fails(self):
        self.assertTrue(failures(verdicts.move_results(replace(BESIDE, apps=({}, NEW)))))
        self.assertTrue(failures(verdicts.foreign_results(MOVED, FOREIGN)))

    def test_a_kept_app_gone_one_poll_after_the_first_start_fails(self):
        gone = replace(REPLACED, kept_polls=(BOTH, JOURNAL_ALONE, NEITHER))
        self.assertEqual(len(failures(verdicts.replace_results(gone))), 1)

    def test_a_kept_app_there_until_the_confirmation_passes(self):
        for polls in ((BOTH, NEITHER), (BOTH, KEPT_ALONE, NEITHER)):  # the journal goes first, seen or not
            with self.subTest(polls):
                self.assertEqual(failures(verdicts.replace_results(replace(REPLACED, kept_polls=polls))), [])

    def test_a_kept_app_never_removed_or_never_looked_at_fails(self):
        for polls in ((BOTH,), (BOTH, KEPT_ALONE), ()):
            with self.subTest(polls):
                self.assertTrue(failures(verdicts.replace_results(replace(REPLACED, kept_polls=polls))))
        self.assertTrue(failures(verdicts.replace_results(replace(REPLACED, kept=OLD))))

    def test_a_long_result_is_compared_as_the_state_cuts_it(self):
        row = verdicts.state_result("x" * 300)
        self.assertEqual(row, "result=" + "x" * 159)


class Places(unittest.TestCase):
    def test_an_applications_folder_is_refused_in_any_letter_case(self):
        for name in ("Applications", "applications", "APPLICATIONS", "aPPlications"):
            for work in (Path("/") / name / "x", BUILD / name / "x", BUILD / "mac" / name):
                with self.subTest(work):
                    self.assertIn("Applications folder", checks.work_problem(work))

    def test_the_folders_of_a_move_are_the_runs_own(self):
        folders = verdicts.move_variables(LAYOUT)["GE_UPDATE_TEST_APPS"].split(":")
        self.assertEqual([Path(folder).relative_to(LAYOUT.run).as_posix() for folder in folders],
                         ["places/first", "places/second"])
        self.assertTrue(LAYOUT.app.is_relative_to(LAYOUT.run))
        self.assertFalse([part for folder in folders for part in Path(folder).parts
                          if part.lower() == "applications"])

    def test_by_hand_a_launch_loses_its_switches_and_names_the_persons_part(self):
        kept = {"GE_STAGE": "dam"}
        for switches, word in ((cases.PRESS, "first button"), ({"GE_AUTOBTN": cases.TAP_B}, "press nothing")):
            rest, todo = verdicts.by_hand({**kept, **switches})
            self.assertEqual(rest, kept)
            self.assertIn(word, todo)
        self.assertEqual(verdicts.by_hand(None), ({}, None))
        self.assertEqual(verdicts.by_hand(kept), (kept, None))

    def test_only_a_run_by_hand_leaves_the_switches_out(self):
        run = mock.Mock(by_hand=False)
        self.assertIs(cases.for_person(run, cases.PRESS), cases.PRESS)
        run.by_hand = True
        with contextlib.redirect_stdout(None):
            self.assertEqual(cases.for_person(run, cases.PRESS), {})

    def test_the_next_launchs_check_is_made_due(self):
        self.assertEqual(verdicts.made_due("last_check=17\nnewest=200\n"), "last_check=0\nnewest=200\n")
        self.assertRaises(ValueError, verdicts.made_due, "newest=200\n")


class Cases(unittest.TestCase):
    def test_the_tool_offers_every_case(self):
        self.assertEqual(list(tool.CASES)[7:14], ["move", "notify-move", "move-replace", "move-start", "move-foreign",
                                                  "move-rollback", "press-install"])

    def test_each_app_gets_its_build_before_it_is_signed(self):
        # Arrange
        run, steps = tool.Run(mock.Mock(), Path("/work"), None), []

        def make_bundle(_build, folder):
            app = mock.MagicMock()
            app.name = folder.name
            return app

        # Act: a verification that fails ends make_apps once both are signed
        with mock.patch.object(tool, "errors_to", return_value=contextlib.nullcontext()), \
                mock.patch.object(package_macos, "make_bundle", side_effect=make_bundle), \
                mock.patch.object(tool, "set_build", side_effect=lambda app, build: steps.append((app.name, build))), \
                mock.patch.object(tool, "sign_app", side_effect=lambda app, _: steps.append((app.name, "signed"))), \
                mock.patch.object(tool, "verifies", side_effect=[True, False]), self.assertRaises(tool.Stop):
            run.make_apps()

        # Assert
        for name, build in (("app a", 100), ("app b", 200)):
            self.assertEqual([step for app, step in steps if app == name], [build, "signed"])

    def test_a_build_is_written_beside_the_rest_of_the_plist(self):
        with tempfile.TemporaryDirectory() as temporary:
            # Arrange
            plist = Path(temporary) / "Contents/Info.plist"
            plist.parent.mkdir()
            plist.write_bytes(tool.plistlib.dumps({"CFBundleVersion": "1266", "CFBundleName": "x"}))

            # Act
            tool.set_build(Path(temporary), 200)

            # Assert
            self.assertEqual(tool.plistlib.loads(plist.read_bytes()), {"CFBundleVersion": "200", "CFBundleName": "x"})

    def attach(self, body) -> list:
        """The hdiutil commands of a case whose image is attached and whose work is BODY."""
        with tempfile.TemporaryDirectory() as temporary:
            asked, mounted = [], []

            def output(*args):
                asked.append([str(arg) for arg in args])
                mounted[:] = [True] if args[1] == "attach" else []
                return mock.Mock(returncode=0)

            run = tool.Run(None, Path(temporary), None)
            (run.work / "build 100.dmg").write_bytes(b"")
            before = run.layout
            with mock.patch.object(package, "output", side_effect=output), \
                    mock.patch.object(Path, "is_mount", lambda _: bool(mounted)):
                try:
                    with cases.on_an_image(run):
                        body()
                finally:
                    self.assertIs(run.layout, before)
                    self.asked = asked
            return asked

    def test_the_image_is_attached_read_only_and_unlisted_inside_the_work_folder(self):
        attach, detach = self.attach(lambda: None)
        self.assertTrue({"-nobrowse", "-readonly"} <= set(attach))
        self.assertTrue(attach[attach.index("-mountpoint") + 1].endswith("/run dir/image"))
        self.assertEqual(detach[1], "detach")

    def test_the_image_is_detached_when_a_case_fails(self):
        with self.assertRaises(ZeroDivisionError):
            self.attach(lambda: 1 // 0)
        self.assertEqual(self.asked[-1][1], "detach")


class RollbackBox(unittest.TestCase):
    """move-rollback's launches, with the game stood in for: each is run to its end by follow, which here only
    notes how long it would have waited."""

    def launches(self, by_hand: bool, answered: bool = True, box_seconds: float = 5, status: int = 1) -> tuple:
        """The environment and the seconds of each of the case's launches, and the tool's failed checks. The
        third start ends with STATUS after BOX_SECONDS, or, not ANSWERED, only when it is killed."""
        environments, seconds, printed = [], [], io.StringIO()

        def start(command, env, **_):
            environments.append(env)
            game = mock.Mock(pid=1, returncode=status if len(environments) == 4 else 1)
            game.poll.return_value = None if not answered and len(environments) == 4 else 1
            game.kill.side_effect = lambda: setattr(game, "returncode", -9)
            return game

        now = [1000.0]

        def follow(_game, _program, _tail, deadline, *_):
            seconds.append(deadline - now[0])
            now[0] += box_seconds if len(environments) == 4 else 1

        with tempfile.TemporaryDirectory() as temporary:
            run = tool.Run(mock.Mock(shots=0, visible=by_hand, rom=Path("/roms/a.z64")), Path(temporary), None)
            run.by_hand, run.old, run.new = by_hand, {}, {}
            layout = verdicts.MoveLayout(run.work)
            layout.app.parent.mkdir(parents=True)
            run.layout = layout
            with mock.patch.object(cases, "on_an_image", lambda _: contextlib.nullcontext(layout)), \
                    mock.patch.object(cases, "make_due"), \
                    mock.patch.object(tool.subprocess, "Popen", side_effect=start), \
                    mock.patch.object(tool.Run, "sample"), mock.patch.object(tool.Run, "end_children"), \
                    mock.patch.object(tool, "verifies", return_value=False), \
                    mock.patch.object(tool.Run, "follow", side_effect=follow), \
                    mock.patch.object(tool.time, "monotonic", side_effect=lambda: now[0]), \
                    contextlib.redirect_stdout(printed):
                cases.move_rollback(run, "http://127.0.0.1:1/releases")
        self.printed = printed.getvalue()
        return environments, seconds, [name for _, name, passed in run.results if not passed]

    def test_a_hidden_runs_starts_all_have_a_frame_limit_and_no_box(self):
        environments, seconds, _ = self.launches(by_hand=False)

        self.assertEqual([env.get("GE_FRAMES") for env in environments], [str(tool.FRAMES), "1", "1", "1",
                                                                          str(tool.FRAMES)])
        self.assertEqual({env.get("GE_NOMSGBOX") for env in environments}, {"1"})
        self.assertAlmostEqual(seconds[3], seconds[2], delta=1)

    def test_by_hand_only_the_start_that_rolls_back_may_show_its_box(self):
        environments, seconds, _ = self.launches(by_hand=True)

        self.assertEqual([env.get("GE_FRAMES") for env in environments], [str(tool.FRAMES), "1", "1", None,
                                                                          str(tool.FRAMES)])
        self.assertEqual([env.get("GE_NOMSGBOX") for env in environments], ["1", "1", "1", None, "1"])
        self.assertAlmostEqual(seconds[3], 120, delta=1)
        self.assertIn("click its button", self.printed)

    def test_a_box_nobody_answers_is_ended_and_fails_the_case(self):
        *_, failed = self.launches(by_hand=True, answered=False)

        self.assertIn("the start ended by itself within 120 s", failed)
        self.assertIn("the box was not answered", self.printed)

    def test_a_box_that_is_answered_passes_its_check(self):
        *_, failed = self.launches(by_hand=True)

        self.assertNotIn("the start ended by itself within 120 s", failed)
        self.assertIn("PASS move-rollback, start 3: the start ended by itself within 120 s", self.printed)
        self.assertNotIn("the box was not answered", self.printed)

    def test_a_start_that_ends_at_once_showed_no_box(self):
        for box_seconds, wanted in ((0.1, True), (1.9, True), (2, False), (30, False)):
            with self.subTest(box_seconds):
                *_, failed = self.launches(by_hand=True, box_seconds=box_seconds)

                self.assertEqual(verdicts.BOX_WAS_UP in failed, wanted)

    def test_a_start_that_crashes_is_reported_with_its_status(self):
        *_, failed = self.launches(by_hand=True, box_seconds=0.4, status=-6)

        self.assertIn(verdicts.BOX_WAS_UP, failed)
        self.assertIn("it ended with status 1", failed)
        self.assertIn("start 3 ended with status -6 after 0.4 s", self.printed)

    def test_a_box_that_could_not_be_shown_fails_its_check(self):
        for said, shown in (("the message box could not be shown: no window", False), ("removed", True)):
            with self.subTest(said):
                evidence = checks.Evidence(old=OLD, new=NEW, lines=[(1.0, f"1 build 200: {said}")], status=1, seconds=5)

                results = verdicts.box_results(verdicts.Moved(LAYOUT, evidence), 120)

                self.assertIs(results["the game did not say that its box could not be shown"], shown)

    def test_status_1_after_the_box_is_the_expected_end(self):
        *_, failed = self.launches(by_hand=True)

        self.assertNotIn("it ended with status 1", failed)

    def test_the_boxs_text_is_printed_before_the_start(self):
        self.launches(by_hand=True)

        text = ("The update could not start, so Iron Sights was removed from first. Open your other copy of the game "
                "to keep playing.")
        self.assertLess(0, self.printed.find(text))
        self.assertLess(self.printed.find(text), self.printed.find("start 3 ended with"))

    def test_a_hidden_run_has_no_check_of_the_box(self):
        self.launches(by_hand=False, box_seconds=0.1)

        self.assertNotIn("the box", self.printed)


if __name__ == "__main__":
    unittest.main()
