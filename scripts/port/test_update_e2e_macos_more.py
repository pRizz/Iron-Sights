"""Tests for the pure parts of the updater's further end-to-end cases (update_e2e_macos_more.py, UPD-008 Task 5).

They sign, attach and start nothing, so CI's tests job runs them on Linux too. As in
test_update_e2e_macos_move.py, whose evidence this file changes, there is a piece of evidence for each case
that passes, and for each of its checks one that fails it.
"""
from dataclasses import replace
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos  # noqa: E402  (beside this file)
import package_macos_archive as archive  # noqa: E402
import test_update_e2e_macos_move as base  # noqa: E402
import update_e2e_macos as tool  # noqa: E402
import update_e2e_macos_checks as checks  # noqa: E402
import update_e2e_macos_more as cases  # noqa: E402
import update_e2e_macos_more_checks as verdicts  # noqa: E402
import update_e2e_macos_move_checks as moves  # noqa: E402
from test_update_e2e_macos_move import (  # noqa: E402
    FIRST, LAYOUT, NEW, OLD, adding, edited, failures, lines, losing, without)

OTHER = LAYOUT.run / "apps" / archive.BUNDLE_NAME
THERE = f"installed ({verdicts.there(FIRST)})"
STARTS, WAITS = f"starting {FIRST}", verdicts.after_the_mission(FIRST)
ASKED = base.unasked(FIRST)
BLOCKED_BY = f"build 200 is not confirmed yet: {OTHER}"
ASKS_FOR_OTHER = f"{verdicts.OTHER_FIRST} [Move and Update]"
READ_ONLY_PAGE = verdicts.OFFERS_THE_MOVE
JOURNAL = f"tag=x\nbuild=200\napp={OTHER}\nold_id=5\nnew_id=7\nplanned\nexchange /a\nkeep /b\ninstalled\n"
OVER_OLDER = JOURNAL.replace(str(OTHER), str(FIRST))
UNSTARTABLE = {**NEW, checks.PROGRAM: (b"game", False)}
UNCONFIRMED = (*base.IDLE, checks.TAG, "journal.txt")


def ordered(moved: moves.Moved, *texts: str) -> moves.Moved:
    """MOVED with its log made of TEXTS."""
    return edited(moved, lines=lines(*texts))


def output(*texts: str) -> str:
    """The game's own output, which holds the updater's lines among its own."""
    return "\n".join(texts) + "\n"


# ---- what each case leaves when it went right -------------------------------------------------------

AGAIN = edited(base.STARTED, lines=lines(*ASKED, base.SIGNATURE, THERE, STARTS))
OTHER_KILLED = replace(
    edited(base.STAYED, status=-9, updates=UNCONFIRMED, journal=JOURNAL,
           lines=lines(checks.LOOKING, base.SIGNATURE, f"installed (installed: {checks.TAG})", checks.RESTARTING)),
    kept=OLD)
BLOCKED = replace(edited(
    base.STAYED, updates=UNCONFIRMED, journal=JOURNAL,
    state=f"outcome=7\n{moves.state_result(BLOCKED_BY)}\n",
    lines=lines(*ASKED, f"blocked ({BLOCKED_BY})", ASKS_FOR_OTHER)), kept=OLD)
OTHER_STARTED = ordered(base.STAYED, checks.FIRST_START, f"{verdicts.PAGE}Build 200 is available. [Install Build 200]",
                        base.CONFIRMED)
UNBLOCKED = edited(BLOCKED, requests=(), updates=base.IDLE, journal="", lines=lines(READ_ONLY_PAGE))
DROPPED_LINE = f"available ({checks.WAITS})"
DROPPED = edited(base.STAYED, requests=base.FETCHED, state="outcome=5\n", lines=lines(
    *verdicts.PRESSED, base.SIGNATURE, f"{verdicts.ASK_HELD}9000", DROPPED_LINE, verdicts.DROPPED))
DROPPED_OUTPUT = output(moves.PRESS_MOVE, checks.DAM_LOADED, DROPPED_LINE)
HELD, LEAVES = f"{checks.SWAP_HELD}8000", checks.MISSION_WAITS
PLACED = base.placed(FIRST)
IN_HAND = ordered(base.MOVED, *verdicts.PRESSED, PLACED[0], HELD, LEAVES, *PLACED[1:])
IN_HAND_OUTPUT = output(LEAVES, STARTS, checks.DAM_LOADED)
AFTER = edited(base.STARTED, lines=lines(*verdicts.PRESSED, THERE, WAITS, STARTS, base.told(FIRST)))
AFTER_OUTPUT = output(moves.PRESS_MOVE, verdicts.MISSION_LEFT, checks.DAM_LOADED, WAITS, verdicts.MISSION_LEFT, STARTS)
FAILS = f"cannot start {FIRST}; this copy keeps running"
NO_START = replace(ordered(base.STAYED, *ASKED, THERE, STARTS, FAILS, READ_ONLY_PAGE), apps=(UNSTARTABLE, {}),
                   places=base.MOVED.places)
UPDATED_NOW = edited(
    base.MOVED, state=f"outcome=2\nnewest=100\nmoved_to={FIRST}\nmoved_from={LAYOUT.app}\nmove_told={FIRST}\n",
    lines=lines(*ASKED, *PLACED[:4], checks.LOOKING, verdicts.UP_TO_DATE, *PLACED[4:]))
MOVE_ROWS = f"moved_to={FIRST}\nmoved_from={LAYOUT.app}\n"
OLDER_KILLED = replace(edited(
    base.KILLED, journal=OVER_OLDER, state=MOVE_ROWS), kept=OLD)
OLDER_START_2 = replace(edited(OLDER_KILLED, status=0, lines=base.START_2.run.lines), kept=OLD)
OLDER_BACK = replace(edited(base.STAYED, state="bad_build=200\n", lines=lines(
    "rolled back build 200: it never reached the legal screen; restarting", checks.RESTARTING)),
    apps=(OLD, {}), places=base.MOVED.places, verified=(True, False))
OVERRUN = replace(edited(
    base.STAYED, updates=UNCONFIRMED, journal=base.KILLED.run.journal, state=MOVE_ROWS,
    lines=[(at + (9 if at > len(ASKED) + 2 else 0), text) for at, text in lines(
        *ASKED, base.SIGNATURE, HELD, LEAVES, verdicts.UNDONE_LATE, PLACED[1], WAITS)]),
    apps=(NEW, {}), places=base.MOVED.places)
OVERRUN_OUTPUT = output(LEAVES, verdicts.UNDONE_LATE, checks.DAM_LOADED, PLACED[1])
NEXT = ordered(base.MOVED, checks.FIRST_START, base.CONFIRMED, base.told(FIRST))
LATE = ordered(base.MOVED, *verdicts.PRESSED, PLACED[0], HELD, LEAVES, verdicts.UNDONE_LATE, PLACED[1], WAITS,
               *PLACED[2:])
LATE_OUTPUT = output(verdicts.MISSION_LEFT, LEAVES, verdicts.UNDONE_LATE, checks.DAM_LOADED, PLACED[1], WAITS,
                     verdicts.MISSION_LEFT, *PLACED[2:])

# ---- what each check is failed by ------------------------------------------------------------------

UNTOUCHED, FETCHES, TOLD_NOTHING = base.UNTOUCHED, base.FETCHES, base.TOLD_NOTHING
STAYS = (UNTOUCHED, TOLD_NOTHING, (lambda m: edited(m, maybe_running=str(FIRST / checks.PROGRAM)), "no other app runs"))
SWEPT = (lambda m: edited(m, updates=UNCONFIRMED), "")
NOTHING_PLACED = ((lambda m: replace(m, apps=(NEW, {})), "nothing was placed"),
                  (lambda m: replace(m, places=("first", "second")), "nothing was placed"))
NOT_THE_NEW = (lambda m: replace(m, apps=(OLD, {})), "")
CASES = {
    "again, the move": (verdicts.moved_first_results, base.MOVED, (
        (lambda m: without(m, checks.CONFIRMED), "moved, confirmed"), NOT_THE_NEW, SWEPT)),
    "again": (verdicts.again_results, AGAIN, (
        UNTOUCHED, FETCHES, SWEPT, NOT_THE_NEW,
        (lambda m: without(m, "installed ("), "came in order"),
        (lambda m: adding(m, STARTS), "one app, once"),
        (lambda m: edited(m, maybe_running=None), "the process first started"),
        (lambda m: adding(m, checks.FIRST_START), "nothing was placed"),
        (lambda m: adding(m, PLACED[1]), "nothing was placed"),
        (lambda m: replace(m, verified=(False, False)), "still verifies"),
        (lambda m: replace(m, places=(*m.places, "second")), "no other folder"),
        (lambda m: adding(m, base.told(FIRST)), "did not come again"),
        (lambda m: losing(m, "move_told="), "names both places"),
        (lambda m: losing(m, "moved_from="), "names both places"))),
    "blocked, the other's install": (lambda m: verdicts.other_killed_results(m, OTHER, m.run.new), OTHER_KILLED, (
        UNTOUCHED,
        (lambda m: edited(m, status=0), "was killed before"),
        (lambda m: adding(m, checks.FIRST_START), "was killed before"),
        (lambda m: edited(m, journal=OVER_OLDER), "names the other copy"),
        (lambda m: edited(m, journal=JOURNAL.replace("\ninstalled", "")), "names the other copy"))),
    "blocked": (lambda m: verdicts.blocked_results(m, OTHER, NEW, JOURNAL), BLOCKED, (
        *STAYS, FETCHES, *NOTHING_PLACED,
        (lambda m: ordered(m, *ASKED, f"blocked (build 200 is not confirmed yet: {FIRST})", ASKS_FOR_OTHER),
         "was blocked by"),
        (lambda m: without(m, verdicts.PAGE), "then the page asked", "only once"),
        (lambda m: ordered(m, ASKS_FOR_OTHER, *ASKED, f"blocked ({BLOCKED_BY})"), "then the page asked"),
        (lambda m: ordered(m, ASKS_FOR_OTHER, *base.texts_of(m)), "only once"),
        (lambda m: losing(m, "outcome="), "has the outcome"),
        (lambda m: adding(m, STARTS), "no other app was started"),
        (lambda m: replace(m, kept={}), "as they were"),
        (lambda m: edited(m, journal=""), "as they were"))),
    "blocked, the other started": (lambda m: verdicts.other_started_results(m, m.run.new), OTHER_STARTED, (
        UNTOUCHED,
        (lambda m: without(m, checks.CONFIRMED), "confirmed the install"),
        (lambda m: adding(m, ASKS_FOR_OTHER), "never asked"),
        (lambda m: without(m, verdicts.PAGE), "never asked"),
        (lambda m: edited(m, updates=UNCONFIRMED), "are gone"),
        (lambda m: replace(m, kept=OLD), "are gone"),
        (lambda m: edited(m, new={}), "is byte for byte the new one"))),
    "blocked, unblocked": (verdicts.unblocked_results, UNBLOCKED, (
        *STAYS,
        (lambda m: ordered(m, ASKS_FOR_OTHER), "offers the move"),
        (lambda m: adding(m, ASKS_FOR_OTHER), "offers the move"),
        (lambda m: edited(m, requests=base.CHECKED), "no check ran"),
        (lambda m: adding(m, moves.CHECKING), "no check ran"),
        (lambda m: edited(m, state="outcome=5\n"), "no check ran"))),
    "mission, dropped": (lambda m: verdicts.dropped_results(m, DROPPED_OUTPUT), DROPPED, (
        *STAYS, *NOTHING_PLACED, *base.NOT_BY_ITSELF, (SWEPT[0], "nothing of the release"),
        (lambda m: without(m, moves.PRESS_MOVE), "began the move"),
        (lambda m: without(m, "available (build"), "was dropped", "then the page said"),
        (lambda m: without(m, verdicts.PAGE), "then the page said", "said so once"),
        (lambda m: adding(m, verdicts.DROPPED), "said so once"),
        (lambda m: edited(m, requests=base.CHECKED), "had been downloaded"),
        (lambda m: adding(m, WAITS), "then or later"),
        (lambda m: adding(m, STARTS), "then or later"),
        (lambda m: edited(m, state=MOVE_ROWS), "names no move"))),
    "mission, in hand": (lambda m: verdicts.in_hand_results(m, IN_HAND_OUTPUT), IN_HAND, (
        *base.PLACES, *base.NOT_BY_ITSELF, base.OLD_IN_FIRST,
        (lambda m: without(m, LEAVES), "waited for it"),
        (lambda m: adding(m, verdicts.UNDONE_LATE), "ended within the wait"),
        (lambda m: adding(m, WAITS), "ended within the wait"))),
    "mission, found": (lambda m: verdicts.after_mission_results(m, AFTER_OUTPUT), AFTER, (
        *base.BECAME, *base.NOT_BY_ITSELF, FETCHES, base.OLD_IN_FIRST,
        (lambda m: without(m, WAITS), "came in order"),
        (lambda m: adding(m, checks.FIRST_START), "nothing was placed"),
        (lambda m: replace(m, places=(*m.places, "second")), "no other folder"))),
    "no start": (lambda m: verdicts.no_start_results(m, UNSTARTABLE), NO_START, (
        *STAYS, FETCHES, (SWEPT[0], "nothing of a release"),
        (lambda m: without(m, "cannot start"), "came in order", "tried once"),
        (lambda m: adding(m, STARTS, FAILS), "tried once"),
        (lambda m: without(m, verdicts.PAGE), "offered the move again"),
        (lambda m: ordered(m, READ_ONLY_PAGE, *ASKED, THERE, STARTS, FAILS), "offered the move again"),
        (lambda m: adding(m, "build 200 is installed; it starts next time"), "a build waits"),
        (lambda m: replace(m, apps=(NEW, {})), "as it was"),
        (lambda m: replace(m, places=(*m.places, "second")), "as it was"))),
    "update now": (verdicts.update_now_results, UPDATED_NOW, (
        *(wrong for wrong in base.PLACES if "the state names both places" not in wrong), *base.BY_ITSELF, base.IN_ORDER,
        base.OLD_IN_FIRST,
        (lambda m: without(m, "up to date"), "made its own check"),
        (lambda m: losing(m, "moved_to="), "left both places"),
        (lambda m: losing(m, "moved_from="), "left both places"),
        (lambda m: edited(m, state=m.run.state.replace("outcome=2", "outcome=4")), "left both places"))),
    "older, the move": (verdicts.older_killed_results, OLDER_KILLED, (
        UNTOUCHED, TOLD_NOTHING, (NOT_THE_NEW[0], "unconfirmed"),
        (lambda m: without(m, STARTS), "the move ran"),
        (lambda m: edited(m, status=0), "was killed before"),
        (lambda m: edited(m, journal=base.KILLED.run.journal), "exchanged in one step"),
        (lambda m: replace(m, kept={}), "kept whole"),
        (lambda m: losing(m, "moved_to="), "names the move"))),
    "older, start 2": (lambda m: verdicts.older_failed_start_results(m, 2), OLDER_START_2, (
        UNTOUCHED, TOLD_NOTHING, (NOT_THE_NEW[0], "still there"),
        (lambda m: ordered(m, checks.FIRST_START), "counted as start 2"),
        (lambda m: adding(m, base.CONFIRMED), "did not reach"),
        (lambda m: replace(m, kept={}), "still kept whole"))),
    "older, start 3": (verdicts.older_back_results, OLDER_BACK, (
        UNTOUCHED, TOLD_NOTHING,
        (lambda m: without(m, checks.RESTARTING), "rolled back and restarted"),
        (lambda m: adding(m, checks.RESTARTING), "rolled back and restarted"),
        (lambda m: adding(m, base.texts_of(base.ROLLED_BACK)[0]), "did not say"),
        (lambda m: replace(m, apps=(NEW, {})), "is back byte for byte"),
        (lambda m: replace(m, apps=base.NOTHING_THERE), "is back byte for byte"),
        (lambda m: replace(m, verified=(False, False)), "is back byte for byte"),
        (lambda m: replace(m, places=(*m.places, "second")), "no other folder"),
        (lambda m: edited(m, state="bad_build=0\n"), "build 200 as bad"),
        (lambda m: edited(m, state=f"bad_build=200\n{MOVE_ROWS}"), "names no move"),
        (lambda m: edited(m, updates=UNCONFIRMED), "are gone"),
        (lambda m: replace(m, kept=OLD), "are gone"))),
    "deadline, the wait": (lambda m: verdicts.overrun_results(m, OVERRUN_OUTPUT), OVERRUN, (
        *STAYS, *base.BY_ITSELF, (NOT_THE_NEW[0], "unconfirmed"),
        (lambda m: without(m, verdicts.UNDONE_LATE), "gave up", "after 10 seconds"),
        (lambda m: without(m, WAITS), "finished in the mission"),
        (lambda m: edited(m, lines=lines(*base.texts_of(m))), "after 10 seconds"),
        (lambda m: adding(m, STARTS), "started no other app"),
        (lambda m: adding(m, checks.FIRST_START), "counted and confirmed nothing"),
        (lambda m: adding(m, base.CONFIRMED), "counted and confirmed nothing"),
        (lambda m: edited(m, updates=base.IDLE), "unconfirmed"))),
    "deadline, after the mission": (lambda m: verdicts.late_start_results(m, LATE_OUTPUT), LATE, (
        *base.PLACES, *base.NOT_BY_ITSELF, base.OLD_IN_FIRST,
        (lambda m: without(m, verdicts.UNDONE_LATE), "gave up", "came in order"),
        (lambda m: without(m, WAITS), "came in order"),
        (lambda m: ordered(m, *verdicts.PRESSED, PLACED[0], HELD, LEAVES, PLACED[1], WAITS, verdicts.UNDONE_LATE,
                           *PLACED[2:]), "came in order"),
        (lambda m: adding(m, "start 2 of build 200 after its install"), "one start was counted"))),
    "deadline, the next start": (verdicts.next_start_results, NEXT, (
        UNTOUCHED, (NOT_THE_NEW[0], "the new one, and verifies"), (SWEPT[0], "are gone"),
        (lambda m: without(m, checks.CONFIRMED), "counted as the first"),
        (lambda m: ordered(m, "start 2 of build 200 after its install", base.CONFIRMED, base.told(FIRST)),
         "counted as the first"),
        (lambda m: without(m, moves.TOLD), "was told"),
        (lambda m: losing(m, "moved_from="), "names both places"))),
}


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
        by_output = {  # by the game's own output alone, below
            "mission, in hand": {"Dam was not loaded before the moved app started"},
            "mission, found":
                {"Dam had loaded when the move ended, and the title came back before the app was started"},
            "deadline, after the mission":
                {"Dam was played when the install finished, and was left before the app was started"},
            "deadline, the wait": {"Dam loaded after that, before the install finished"}}
        for case, (results, right, wrongs) in CASES.items():
            failed = {name for change, *_ in wrongs for name in failures(results(change(right)))}
            with self.subTest(case):
                self.assertEqual(set(results(right)) - failed, by_output.get(case, set()))

    def test_a_run_that_left_nothing_passes_no_case(self):
        nothing = moves.Moved(LAYOUT, checks.Evidence(old={}, new={}, status=None))
        for case, (results, _, _) in CASES.items():
            with self.subTest(case):
                self.assertIn(False, results(nothing).values())

    def test_a_mission_loaded_at_the_wrong_time_fails(self):
        dam, left = checks.DAM_LOADED, verdicts.MISSION_LEFT
        for results, right, wrong in (
                (verdicts.dropped_results, DROPPED, (moves.PRESS_MOVE, DROPPED_LINE, dam)),
                (verdicts.in_hand_results, IN_HAND, (LEAVES, dam, STARTS)),
                (verdicts.after_mission_results, AFTER, (moves.PRESS_MOVE, left, dam, WAITS, STARTS)),
                (verdicts.after_mission_results, AFTER, (moves.PRESS_MOVE, WAITS, dam, left, STARTS)),
                (verdicts.late_start_results, LATE, (left, verdicts.UNDONE_LATE, dam, PLACED[1], WAITS, STARTS)),
                (verdicts.late_start_results, LATE, (verdicts.UNDONE_LATE, PLACED[1], dam, WAITS, left, STARTS)),
                (verdicts.overrun_results, OVERRUN, (dam, verdicts.UNDONE_LATE, PLACED[1])),
                (verdicts.overrun_results, OVERRUN, (verdicts.UNDONE_LATE, PLACED[1], dam))):
            with self.subTest(results.__name__, wrong=wrong):
                self.assertEqual(len(failures(results(right, output(*wrong)))), 1)

    def test_another_copy_that_was_changed_fails(self):
        self.assertTrue(failures(verdicts.other_killed_results(OTHER_KILLED, OTHER, OLD)))
        self.assertTrue(failures(verdicts.blocked_results(BLOCKED, OTHER, OLD, JOURNAL)))
        self.assertTrue(failures(verdicts.other_started_results(OTHER_STARTED, OLD)))


class Cases(unittest.TestCase):
    def test_the_tool_offers_every_case(self):
        self.assertEqual(list(tool.CASES)[14:], ["move-again", "blocked", "move-mission", "move-no-start", "update-now",
                                                 "move-rollback-older", "move-deadline", "no-build-info"])

    def test_the_place_is_held_past_the_missions_wait(self):
        self.assertGreater(cases.HELD_MS, 1000 * verdicts.SWAP_WAIT_SECONDS)

    def test_the_wait_is_the_games_own(self):
        source = (checks.ROOT / "port/src/port_update_ui.c").read_text(encoding="utf-8")
        self.assertIn(f"#define SWAP_WAIT_MS {1000 * verdicts.SWAP_WAIT_SECONDS}\n", source)

    def test_the_newest_build_is_older_once_the_archive_was_asked_for_and_then_as_before(self):
        with tempfile.TemporaryDirectory() as temporary:
            # Arrange
            info = Path(temporary) / package_macos.BUILD_INFO_NAME
            info.write_text('{"build_number": 200, "ci": true}')
            run = mock.Mock(releases={"good": Path(temporary)}, requests=list(base.CHECKED))
            before = run.before_answer
            seen = []

            # Act
            with cases.newest_once_moved(run):
                for path in (base.FETCHED[-1], base.CHECKED[0]):
                    run.before_answer()
                    seen.append(json.loads(info.read_text())["build_number"])
                    run.requests.append(path)

            # Assert
            self.assertEqual(seen, [200, 100])
            self.assertEqual(json.loads(info.read_text())["build_number"], 200)
            self.assertIs(run.before_answer, before)

    def test_the_build_info_is_gone_for_the_case_alone(self):
        with tempfile.TemporaryDirectory() as temporary:
            # Arrange
            info = Path(temporary) / package_macos.BUILD_INFO_NAME
            info.write_bytes(b"the info")
            run = mock.Mock(releases={"good": Path(temporary)})

            # Act
            with cases.without_build_info(run):
                there = info.exists()

            # Assert
            self.assertFalse(there)
            self.assertEqual(info.read_bytes(), b"the info")


if __name__ == "__main__":
    unittest.main()
