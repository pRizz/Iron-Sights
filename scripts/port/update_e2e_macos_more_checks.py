"""The pure parts of the Mac updater's further end-to-end cases (update_e2e_macos_more.py, FORK-095, UPD-008
Task 5): what each case must show. Nothing here signs, starts or attaches anything;
test_update_e2e_macos_more.py tests it on any host.
"""
from pathlib import Path

import update_e2e_macos_checks as checks
import update_e2e_macos_move_checks as moves
from package_macos_archive import ARCHIVE_NAME
from update_e2e_macos_move_checks import Moved, count, has_state, names_of, says

PAGE = "test: the page says "  # GE_UPDATE_TEST_PAGE: the status line, the one under it and the first button
OFFERS_THE_MOVE = f"{PAGE}Build 200 is out (read-only). [Move and Update]"
OTHER_FIRST = f"{PAGE}Start your other copy first."
DROPPED = f"{PAGE}Not moved: a mission began. Try again after the mission. [Open Release Page]"
ASK_HELD = "test: GE_UPDATE_TEST_ASK_MS="
UNDONE_LATE = "the swap did not finish in time"
MISSION_LEFT = "ge: snd: stage unload"  # the game's own line as a level is left
SWAP_WAIT_SECONDS = 10  # SWAP_WAIT_MS of port_update_ui.c
UP_TO_DATE = "up to date (up to date, the latest release is build: 100)"


def after_the_mission(app: Path) -> str:
    return f"{app} starts after the mission"


def there(app: Path) -> str:
    """The outcome of a move that found build 200 at APP."""
    return f"build 200 is already at {app}"


def placed(app: Path) -> str:
    return f"placed build 200 at {app}"


def unmoved(moved: Moved) -> dict:
    """What every run shows that ended as the image's app, whatever it placed."""
    return {
        "no other app runs in its place": moved.run.maybe_running is None,
        **moves.image_untouched(moved), **moves.told_nothing(moved.run),
    }


def is_new(moved: Moved, index: int = 0) -> bool:
    return bool(moved.run.new) and moved.apps[index] == moved.run.new


# ---- move-again -----------------------------------------------------------------------------------

def moved_first_results(moved: Moved) -> dict:
    """The move a case starts from; the case `move` looks at it whole."""
    app = moved.layout.destinations[0]
    return {
        "the app was moved, confirmed and said so": is_new(moved) and not checks.leftovers(moved.run.updates)
            and checks.in_order(moved.run.log, f"starting {app}\n", checks.CONFIRMED, f"{moves.TOLD}{app}"),
    }


def again_results(moved: Moved) -> dict:
    """The image's app opened again after that, its check due."""
    run, app = moved.run, moved.layout.destinations[0]
    return {
        "the move, the app found there and its start came in order":
            says(run, *moves.unasked(moved, 0), f"installed ({there(app)})", f"starting {app}"),
        "it started one app, once": count(run, "starting ") == 1,
        "the process first started, by the same number, runs the moved app's program":
            run.maybe_running == str(app / checks.PROGRAM),
        "nothing was placed, and no start was counted":
            bool(run.lines) and "placed build" not in run.log and "after its install" not in run.log,
        "the moved app is byte for byte as it was, and still verifies": is_new(moved) and moved.verified[0],
        "no other folder or app was made": moved.places == names_of(0),
        "the pop-up did not come again": bool(run.lines) and count(run, moves.TOLD) == 0,
        "the state names both places, the outcome and the place the player was told of":
            has_state(run, f"moved_to={app}", f"moved_from={moved.layout.app}", "outcome=4",
                      moves.state_result(there(app)), f"move_told={app}"),
        "nothing of a release is left in Data/Updates":
            "state.txt" in run.updates and not checks.leftovers(run.updates),
        **moves.nothing_fetched(moved), **moves.image_untouched(moved),
    }


# ---- blocked --------------------------------------------------------------------------------------

def other_killed_results(moved: Moved, other: Path, files: dict) -> dict:
    """The other copy, at OTHER with FILES, installed build 200 in place and was killed as it restarted."""
    run = moved.run
    return {
        "the other copy installed build 200 and was killed before it counted a start":
            f"installed (installed: {checks.TAG})" in run.log and checks.RESTARTING in run.log and run.status == -9
            and "after its install" not in run.log and bool(run.new) and files == run.new,
        "the journal names the other copy, unconfirmed":
            checks.in_order(run.journal, f"\napp={other}\n", "\ninstalled"),
        **moves.image_untouched(moved),
    }


def blocked_results(moved: Moved, other: Path, files: dict, journal: str) -> dict:
    """The image's app while the other copy's install waits; JOURNAL is what that install left."""
    run = moved.run
    blocked = f"build 200 is not confirmed yet: {other}"
    return {
        "the move was blocked by the other copy's install":
            says(run, *moves.unasked(moved, 0), f"blocked ({blocked})"),
        "then the page asked for the other copy to be started first":
            says(run, f"blocked ({blocked})", f"{OTHER_FIRST} [Move and Update]"),
        "it asked for that only once it was blocked": count(run, OTHER_FIRST) == 1,
        "the state has the outcome": has_state(run, "outcome=7", moves.state_result(blocked)),
        "nothing was placed and no folder was made": moved.places == names_of() and moved.apps == ({}, {}),
        "no other app was started": bool(run.lines) and count(run, "starting ") == 0,
        "the other copy, its kept app and its journal are as they were":
            bool(run.new) and files == run.new and bool(run.old) and moved.kept == run.old
            and bool(journal) and run.journal == journal,
        **moves.nothing_fetched(moved), **unmoved(moved),
    }


def other_started_results(moved: Moved, files: dict) -> dict:
    """The other copy, started as the page asks."""
    run = moved.run
    return {
        "the other copy counted its start and confirmed the install":
            says(run, checks.FIRST_START) and checks.in_order(run.log, checks.FIRST_START, checks.CONFIRMED),
        "its own page never asked for another copy":
            count(run, PAGE) > 0 and count(run, OTHER_FIRST) == 0,
        "the journal and the kept app are gone":
            "state.txt" in run.updates and not checks.leftovers(run.updates) and not moved.kept,
        "the other copy is byte for byte the new one": bool(run.new) and files == run.new,
        **moves.image_untouched(moved),
    }


def unblocked_results(moved: Moved) -> dict:
    """The image's app after that, with no check due."""
    return {
        "the page offers the move, and asks for no other copy":
            says(moved.run, OFFERS_THE_MOVE) and count(moved.run, OTHER_FIRST) == 0,
        "no check ran, so the state still says blocked: the ended journal cleared the page's line":
            moved.run.requests == () and count(moved.run, moves.CHECKING) == 0 and has_state(moved.run, "outcome=7"),
        **unmoved(moved),
    }


# ---- move-mission ---------------------------------------------------------------------------------

PRESSED = (moves.CHECKING, moves.AVAILABLE, moves.PRESS_MOVE, moves.FROM_MENU)


def dropped_results(moved: Moved, output: str) -> dict:
    """Dam had loaded when the page's move asked whether it may place the app. OUTPUT is the game's."""
    run = moved.run
    dropped = f"available ({checks.WAITS})"
    return {
        "the page's button began the move": says(run, *PRESSED),
        "the new app was ready when Dam had loaded, and the move was dropped":
            checks.in_order(output, moves.PRESS_MOVE, checks.DAM_LOADED, dropped)
            and checks.in_order(run.log, "signature check:", ASK_HELD, dropped),
        "then the page said that a mission began, and when to try again": says(run, dropped, DROPPED),
        "it said so once, and not before": count(run, DROPPED) == 1,
        "the archive had been downloaded": ARCHIVE_NAME in run.fetched,
        "nothing was placed and no folder was made": moved.places == names_of() and moved.apps == ({}, {}),
        "no other app was started, then or later":
            bool(run.lines) and count(run, "starting ") == 0 and "starts after the mission" not in run.log,
        "nothing of the release is left in Data/Updates":
            "state.txt" in run.updates and not checks.leftovers(run.updates),
        "the state names no move": bool(run.state) and "moved_to=/" not in run.state,
        **moves.not_by_itself(run), **unmoved(moved),
    }


def in_hand_results(moved: Moved, output: str) -> dict:
    """Dam's load found the page's move with its place granted: it waits, and the moved app starts instead."""
    run, app = moved.run, moved.layout.destinations[0]
    return {
        **moves.placed_results(moved, 0, PRESSED),
        "the mission's load found the place in hand and waited for it":
            checks.in_order(run.log, checks.SWAP_HELD, checks.MISSION_WAITS, f"installed ({placed(app)})",
                            f"starting {app}"),
        "the place ended within the wait": bool(run.lines) and UNDONE_LATE not in run.log
                                           and "starts after the mission" not in run.log,
        "Dam was not loaded before the moved app started": f"starting {app}" in output
                                                           and checks.DAM_LOADED not in output.split("starting /")[0],
        **moves.not_by_itself(run),
    }


def after_mission_results(moved: Moved, output: str) -> dict:
    """The page's move found build 200 at the folder while Dam was played: it is started once Dam ended."""
    run, app = moved.run, moved.layout.destinations[0]
    waits = after_the_mission(app)
    return {
        "the button, the app found, the wait and the start came in order":
            says(run, *PRESSED, f"installed ({there(app)})", waits, f"starting {app}"),
        "Dam had loaded when the move ended, and the title came back before the app was started":
            checks.in_order(output, moves.PRESS_MOVE, checks.DAM_LOADED, waits, MISSION_LEFT, f"starting {app}"),
        "nothing was placed, and no start was counted":
            bool(run.lines) and "placed build" not in run.log and "after its install" not in run.log,
        "no other folder or app was made": moved.places == names_of(0),
        **moves.became_results(moved, 0, there(app)), **moves.nothing_fetched(moved), **moves.not_by_itself(run),
    }


# ---- move-no-start --------------------------------------------------------------------------------

def no_start_results(moved: Moved, unstartable: dict) -> dict:
    """The folder held UNSTARTABLE, build 200 whose program may not be run."""
    run, app = moved.run, moved.layout.destinations[0]
    fails = f"cannot start {app}; this copy keeps running"
    return {
        "the move, the app found, its start and the failure came in order":
            says(run, *moves.unasked(moved, 0), f"installed ({there(app)})", f"starting {app}", fails),
        "it was tried once": count(run, "starting ") == 1 and count(run, "cannot start ") == 1,
        "then the page offered the move again": says(run, fails, OFFERS_THE_MOVE),
        "nothing says that a build waits": bool(run.lines) and "starts next time" not in run.log
                                           and "starts after the mission" not in run.log,
        "the app in the folder is as it was, and no other was made":
            bool(unstartable) and moved.apps == (unstartable, {}) and moved.places == names_of(0),
        "nothing of a release is left in Data/Updates":
            "state.txt" in run.updates and not checks.leftovers(run.updates),
        **moves.nothing_fetched(moved), **unmoved(moved),
    }


# ---- update-now -----------------------------------------------------------------------------------

def update_now_results(moved: Moved) -> dict:
    """--update-now moves the app whatever the mode, and is passed on to the moved app. By then the server's
    newest build is the one the moved app takes itself for, as a release's is."""
    run, app = moved.run, moved.layout.destinations[0]
    results = {**moves.placed_results(moved, 0, moves.unasked(moved, 0)), **moves.moved_by_itself(moved, 0)}
    # The moved app's own check is the last run, so the outcome is that one's.
    del results["the state names both places and the outcome"]
    return {
        **results,
        "the moved app made its own check, which found nothing newer":
            says(run, f"starting {app}", checks.FIRST_START, checks.LOOKING, UP_TO_DATE),
        "that check left both places in the state, and its own outcome":
            has_state(run, f"moved_to={app}", f"moved_from={moved.layout.app}", "outcome=2", "newest=100"),
    }


# ---- move-rollback-older --------------------------------------------------------------------------

def older_killed_results(moved: Moved) -> dict:
    """The move over build 100, whose moved app was killed as it began."""
    run, app = moved.run, moved.layout.destinations[0]
    return {
        "the move ran and started the app":
            says(run, *moves.unasked(moved, 0), f"installed ({placed(app)})", f"starting {app}"),
        "the new process was killed before it counted a start": run.status == -9
                                                                and "after its install" not in run.log,
        "the new app is in the folder, unconfirmed": is_new(moved) and "journal.txt" in run.updates,
        "the two apps were exchanged in one step":
            checks.in_order(run.journal, f"\napp={app}\n", "\nexchange ", "\nkeep ", "\ninstalled")
            and "\nold_id=0\n" not in run.journal and "\nmove-old " not in run.journal,
        "the older app is kept whole": bool(run.old) and moved.kept == run.old,
        "the state names the move": has_state(run, f"moved_to={app}", f"moved_from={moved.layout.app}"),
        **moves.image_untouched(moved), **moves.told_nothing(run),
    }


def older_failed_start_results(moved: Moved, number: int) -> dict:
    """Start NUMBER of the placed app, 1 or 2, which ends before the legal screen."""
    return {
        **moves.failed_start_results(moved, number),
        "the older app is still kept whole": bool(moved.run.old) and moved.kept == moved.run.old,
    }


def older_back_results(moved: Moved) -> dict:
    """The third start: the older app is put back, and the game restarts into it."""
    run = moved.run
    return {
        "it rolled back and restarted, once":
            says(run, "rolled back build 200: it never reached the legal screen; restarting", checks.RESTARTING)
            and count(run, "rolled back ") == 1 and count(run, checks.RESTARTING) == 1,
        "it did not say that the app was removed": bool(run.lines) and "was removed" not in run.log,
        "the older app is back byte for byte, and verifies":
            bool(run.old) and moved.apps == (run.old, {}) and moved.verified[0],
        "no other folder or app was made": moved.places == names_of(0),
        "the state names build 200 as bad": has_state(run, "bad_build=200"),
        "the state names no move any more": bool(run.state) and "moved_to=/" not in run.state
                                            and "moved_from=/" not in run.state,
        "the new app, the kept app and the journal are gone":
            "state.txt" in run.updates and not checks.leftovers(run.updates) and not moved.kept,
        **moves.image_untouched(moved), **moves.told_nothing(run),
    }


# ---- move-deadline --------------------------------------------------------------------------------

def overrun_results(moved: Moved, output: str) -> dict:
    """The launch's move, whose granted place is held for longer than Dam's load waits."""
    run, app = moved.run, moved.layout.destinations[0]
    waited = checks.seconds_between(run.lines, checks.MISSION_WAITS, UNDONE_LATE)
    return {
        "the place was held, the load waited and gave up, and then the install finished in the mission":
            checks.in_order(run.log + "\n", checks.SWAP_HELD, checks.MISSION_WAITS, f"{UNDONE_LATE}\n",
                            f"installed ({placed(app)})\n", f"{after_the_mission(app)}\n"),
        f"the load gave up after {SWAP_WAIT_SECONDS} seconds":
            waited is not None and SWAP_WAIT_SECONDS - 0.5 <= waited < SWAP_WAIT_SECONDS + 1.5,
        "Dam loaded after that, before the install finished":
            checks.DAM_LOADED not in output.split(UNDONE_LATE)[0]
            and checks.in_order(output, UNDONE_LATE, checks.DAM_LOADED, "installed ("),
        "it started no other app in the mission": bool(run.lines) and count(run, "starting ") == 0,
        # Weak evidence: the game confirms at its first legal screen alone, which this process drew before there
        # was a journal. That the next start is counted as the first (next_start_results) is the proof.
        "this process counted and confirmed nothing": bool(run.lines) and "after its install" not in run.log
                                                      and "reached the legal screen" not in run.log,
        "the new app is in the folder, unconfirmed": is_new(moved) and "journal.txt" in run.updates
                                                     and "\ninstalled" in run.journal,
        **moves.moved_by_itself(moved, 0), **unmoved(moved),
    }


def late_start_results(moved: Moved, output: str) -> dict:
    """The page's move, placed later than Dam's load waits: the game itself starts the app once Dam has ended.
    The first start, the confirmation and the pop-up are the started app's, the same process by then."""
    run, app = moved.run, moved.layout.destinations[0]
    waits = after_the_mission(app)
    return {
        **moves.placed_results(moved, 0, PRESSED),
        "the load gave up, the install, the wait, the start, its count, the confirmation and the pop-up came in order":
            checks.in_order(run.log + "\n", checks.SWAP_HELD, checks.MISSION_WAITS, f"{UNDONE_LATE}\n",
                            f"installed ({placed(app)})\n", f"{waits}\n", f"starting {app}\n", checks.FIRST_START,
                            checks.CONFIRMED, f"{moves.TOLD}{app}\n"),
        "Dam was played when the install finished, and was left before the app was started":
            checks.in_order(output, UNDONE_LATE, checks.DAM_LOADED, f"installed ({placed(app)})", waits, MISSION_LEFT,
                            f"starting {app}"),
        "one start was counted": count(run, "start ") == 1,
        **moves.not_by_itself(run),
    }


def next_start_results(moved: Moved) -> dict:
    """The app it placed, started next."""
    run, app = moved.run, moved.layout.destinations[0]
    return {
        "the next start was counted as the first, and confirmed":
            checks.in_order(run.log, checks.FIRST_START, checks.CONFIRMED) and count(run, "start ") == 1,
        "the player was told of the move": says(run, f"{moves.TOLD}{app}") and has_state(run, f"move_told={app}"),
        "the state names both places": has_state(run, f"moved_to={app}", f"moved_from={moved.layout.app}"),
        "the app in the folder is byte for byte the new one, and verifies": is_new(moved) and moved.verified[0],
        "the journal and the release's folder are gone":
            "state.txt" in run.updates and not checks.leftovers(run.updates),
        **moves.image_untouched(moved),
    }
