"""The pure parts of the end-to-end cases of the Mac updater's move (update_e2e_macos_move.py, FORK-095,
UPD-007 Task 8): where the image and the two folders are, and what each case must show. Nothing here
signs, starts or attaches anything; test_update_e2e_macos_move.py tests it on any host.
"""
from dataclasses import dataclass, field
from pathlib import Path
import re

import update_e2e_macos_checks as checks
from package_macos_archive import ARCHIVE_NAME, BUNDLE_NAME
from update_e2e import TAG

CHECKING = "checking for a newer build at launch"
AVAILABLE = "available (a newer build is available: 200)"
CANNOT_REPLACE = "this copy cannot replace itself: its folder cannot be written"
ASKED = "asked to move to "
YES, LATER, NEVER = (f"the player answered {answer}" for answer in ("yes", "later", "don't ask again"))
FROM_MENU = "looking for a build to install from the menu"
PRESS_MOVE = "test: GE_UPDATE_TEST_PRESS presses Move and Update"
PRESS_INSTALL = "test: GE_UPDATE_TEST_PRESS presses Install Build 200"
SKIPPED_BAD = "up to date (skipping the rolled-back build: 200)"
SKIPPED_HOLD = "the player skipped the launch's update"
LEFT_ALONE = "left alone: "
RESULT_SIZE = 160  # struct PortUpdateState's result
# The state's time of the last check: 0 makes the next launch's due.
LAST_CHECK = re.compile(r"^last_check=\d+$", re.MULTILINE)


@dataclass(frozen=True)
class MoveLayout(checks.Layout):
    """A case's folders when the app is run from an image: `first` and `second` stand for /Applications and
    ~/Applications, under names the game cannot take for either."""

    @property
    def mount(self) -> Path:
        return self.run / "image"

    @property
    def app(self) -> Path:
        return self.mount / BUNDLE_NAME

    @property
    def places(self) -> Path:
        return self.run / "places"

    @property
    def destinations(self) -> tuple:
        return tuple(self.places / name / BUNDLE_NAME for name in ("first", "second"))


def move_variables(layout: MoveLayout, extra: dict | None = None) -> dict:
    """The folders a run's move may use, with EXTRA."""
    return {"GE_UPDATE_TEST_APPS": ":".join(str(app.parent) for app in layout.destinations), **(extra or {})}


CHOICES = {"yes": "Move and Update", "later": "Later", "never": "Don't Ask Again"}  # by the switch's value
STAND_INS = ("GE_UPDATE_TEST_ANSWER", "GE_UPDATE_TEST_PRESS", "GE_AUTOBTN")  # what a run gives in a person's place


def by_hand(extra: dict | None) -> tuple:
    """EXTRA without the answer, the press and the taps a run gives in a person's place, and what the
    person at the Mac is to do in that launch instead; None when the launch asked nothing of the switches.
    Taps are there to show that no question comes, whatever answer stands ready beside them."""
    rest = {name: value for name, value in (extra or {}).items() if name not in STAND_INS}
    answer, press, taps = ((extra or {}).get(name) for name in STAND_INS)
    if taps is not None:
        return rest, "press nothing: no question should come, and the game goes on by itself"
    if press is not None:
        return rest, "open Iron Sights > System > Updates and press the page's first button"
    if answer is not None:
        return rest, f"choose {CHOICES[answer]} when the game asks"
    return rest, None


def made_due(state: str) -> str:
    """The text of state.txt after which the next launch checks, as it would 12 hours later."""
    text, count = LAST_CHECK.subn("last_check=0", state)
    if count != 1:
        raise ValueError(f"state.txt has {count} last_check lines, not one")
    return text


@dataclass(frozen=True)
class Moved:
    """What a run of the image's app, or of the app it placed, left: the RUN's own evidence, whose app is
    the image's, and what is at the two folders."""
    layout: MoveLayout
    run: checks.Evidence
    apps: tuple = ({}, {})  # the files of the app in each folder
    places: tuple = ()  # every name in the folders' own folder and in each of them
    verified: tuple = (False, False)  # codesign's word on each
    kept: dict = field(default_factory=dict)  # the app at `previous`, when the run had ended
    maybe_kept_at_start: dict | None = None  # and as the new build had counted its first start
    # From then on, each change of (the kept app is there, the journal is there), as polled in that order.
    kept_polls: tuple = ()


def says(evidence: checks.Evidence, *texts: str) -> bool:
    """Whether the log has a line that is each of TEXTS whole, in that order."""
    found = iter(re.sub(r"^\d+ build -?\d+: ", "", line) for _, line in evidence.lines)
    return all(any(line == text for line in found) for text in texts)


def count(evidence: checks.Evidence, start: str) -> int:
    """How many of the updater's lines begin with START."""
    return len(re.findall(rf"^\d+ build -?\d+: {re.escape(start)}", evidence.log, re.MULTILINE))


def has_state(evidence: checks.Evidence, *rows: str) -> bool:
    return set(rows) <= set(evidence.state.splitlines())


def state_result(text: str) -> str:
    """The state's row for the outcome TEXT, which holds RESULT_SIZE - 1 bytes: a long path is cut."""
    return "result=" + text.encode()[:RESULT_SIZE - 1].decode(errors="ignore")


def names_of(*taken: int) -> tuple:
    """The names in the folders' own folder when the apps of the numbers TAKEN are there; `first` always is."""
    names = {"first"}
    for index in taken:
        folder = ("first", "second")[index]
        names |= {folder, f"{folder}/{BUNDLE_NAME}"}
    return tuple(sorted(names))


# ---- what every case shows ------------------------------------------------------------------------

def image_untouched(moved: Moved) -> dict:
    return {"the image's app is byte for byte the old one":
            bool(moved.run.old) and moved.run.app == moved.run.old}


def nothing_fetched(moved: Moved) -> dict:
    return {"the server was never asked for the archive": bool(moved.run.requests)
            and ARCHIVE_NAME not in moved.run.fetched}


def question(moved: Moved, index: int) -> tuple:
    """The lines up to the question of a launch that asks to move to the folder INDEX."""
    return CANNOT_REPLACE, CHECKING, AVAILABLE, f"{ASKED}{moved.layout.destinations[index]}"


def not_asked(moved: Moved) -> dict:
    return {"it asked nothing": count(moved.run, ASKED) == 0 and count(moved.run, "the player answered") == 0}


def nothing_moved(moved: Moved) -> dict:
    """What a run that must place and start nothing shows."""
    return {
        "nothing was placed and no folder was made": moved.places == names_of() and moved.apps == ({}, {}),
        "no other app was started": count(moved.run, "starting ") == 0 and moved.run.maybe_running is None,
        "nothing of the release is left in Data/Updates": not checks.leftovers(moved.run.updates),
        **nothing_fetched(moved), **image_untouched(moved),
    }


def became_results(moved: Moved, index: int, installed: str) -> dict:
    """What a run shows that ended as the app in the folder INDEX, by a move whose outcome is INSTALLED."""
    run, app = moved.run, moved.layout.destinations[index]
    return {
        "it started one app, once": count(run, "starting ") == 1 and says(run, f"starting {app}"),
        "the process first started, by the same number, runs the program in that folder":
            run.maybe_running == str(app / checks.PROGRAM),
        "the app in that folder is byte for byte the new one": bool(run.new) and moved.apps[index] == run.new,
        "the app in that folder passes codesign --verify --deep --strict": moved.verified[index],
        "the state names both places and the outcome":
            has_state(run, f"moved_to={app}", f"moved_from={moved.layout.app}", "outcome=4", state_result(installed)),
        "Data/Updates holds no release folder, no kept app and no journal":
            "state.txt" in run.updates and not checks.leftovers(run.updates) and not moved.kept,
        **image_untouched(moved),
    }


def placed_results(moved: Moved, index: int, prelude: tuple, also_there: tuple = ()) -> dict:
    """What a move shows that downloads the build and puts it in the folder INDEX, after the lines PRELUDE.
    ALSO_THERE: the numbers of the folders that hold an app besides."""
    run, app = moved.run, moved.layout.destinations[index]
    placed = f"placed build 200 at {app}"
    before, _, after = run.log.partition(prelude[-1])
    return {
        "the lines up to the download came in order": says(run, *prelude),
        "then the signature check, the placing, the start, the first start and the confirmation":
            bool(before) and checks.in_order(after + "\n", "signature check:", f"installed ({placed})\n",
                                             f"starting {app}\n", checks.FIRST_START, checks.CONFIRMED),
        "the archive was downloaded once":
            sum(path.endswith("/" + ARCHIVE_NAME) for path in run.requests) == 1,
        "no other folder or app was made": moved.places == names_of(index, *also_there),
        **became_results(moved, index, placed),
    }


# ---- the cases ------------------------------------------------------------------------------------

def asked_yes(moved: Moved, index: int) -> tuple:
    return *question(moved, index), YES, checks.LOOKING


def move_results(moved: Moved) -> dict:
    return {
        **placed_results(moved, 0, asked_yes(moved, 0)),
        "it asked once, and the moved copy asked nothing": count(moved.run, ASKED) == 1,
        "the signature was checked once": len(checks.SIGNATURE_TIME.findall(moved.run.log)) == 1,
    }


def answered_once(moved: Moved) -> dict:
    """What a launch shows that asked and was not told to move."""
    return {
        "it asked once, and took one answer":
            count(moved.run, ASKED) == 1 and count(moved.run, "the player answered") == 1,
        "the state names no move": "moved_to=/" not in moved.run.state,
        **nothing_moved(moved),
    }


def later_results(moved: Moved) -> dict:
    return {
        "it asked, and the answer was Later": says(moved.run, *question(moved, 0), LATER),
        "the state keeps no answer":
            "last_check=" in moved.run.state and not has_state(moved.run, "move_declined=1"),
        **answered_once(moved),
    }


def never_results(moved: Moved) -> dict:
    """The launch after Later, its check due: it asks again."""
    return {
        "it asked, and the answer was Don't Ask Again": says(moved.run, *question(moved, 0), NEVER),
        "the state keeps the answer": has_state(moved.run, "move_declined=1"),
        **answered_once(moved),
    }


def quiet_launch_results(moved: Moved, answer_seconds: float) -> dict:
    """The launch after Don't Ask Again, its check due and answered after ANSWER_SECONDS, while B was pressed:
    a check that held the legal screen would have been skipped by the press."""
    waited = checks.seconds_between(moved.run.lines, CHECKING, AVAILABLE)
    return {
        "it checked and found build 200": says(moved.run, CHECKING, AVAILABLE),
        "the check was slow enough for the presses to come during it":
            waited is not None and waited >= answer_seconds,
        "the legal screen was not held: no press skipped the check": count(moved.run, SKIPPED_HOLD) == 0,
        "the state still keeps the answer": has_state(moved.run, "move_declined=1"),
        **not_asked(moved), **nothing_moved(moved),
    }


def pressed_results(moved: Moved) -> dict:
    """The launch after that, whose page's button is pressed."""
    return {
        **placed_results(moved, 0, (CANNOT_REPLACE, CHECKING, AVAILABLE, PRESS_MOVE, FROM_MENU)),
        "the button was pressed once": count(moved.run, "test: GE_UPDATE_TEST_PRESS ") == 1,
        **not_asked(moved),
    }


def kept_until_confirmed(polls: tuple) -> bool:
    """Whether the kept app stayed until the confirmation, from Moved.kept_polls. The confirmation ends the
    journal first and then removes the kept app (portUpdateBundleConfirm), and says so in the log only after
    both; so the kept app missing while the journal stands was removed too early, whatever the clock says.
    A poll looks at the kept app before the journal, so the right order can never look like the wrong one."""
    return polls[:1] == ((True, True),) and (False, True) not in polls and polls[-1] == (False, False)


def replace_results(moved: Moved) -> dict:
    """`first` held build 100."""
    return {
        **placed_results(moved, 0, asked_yes(moved, 0)),
        "the replaced app was kept whole at the first start":
            bool(moved.run.old) and moved.maybe_kept_at_start == moved.run.old,
        "it was there as long as the journal, which the confirmation ends first, and then gone":
            kept_until_confirmed(moved.kept_polls),
        "it was not left alone": count(moved.run, LEFT_ALONE) == 0,
    }


def start_results(moved: Moved) -> dict:
    """`first` held build 200."""
    run, app = moved.run, moved.layout.destinations[0]
    there = f"build 200 is already at {app}"
    return {
        "the question, the answer, the app found and its start came in order":
            says(run, *asked_yes(moved, 0), f"installed ({there})", f"starting {app}"),
        "nothing was placed, and no start was counted, as a journal would have had it":
            "placed build" not in run.log and "after its install" not in run.log
            and "reached the legal screen" not in run.log,
        "no other folder or app was made": moved.places == names_of(0),
        **became_results(moved, 0, there), **nothing_fetched(moved),
    }


def foreign_results(moved: Moved, foreign: dict) -> dict:
    """`first` held FOREIGN, an app of that name by another signer."""
    other = moved.layout.destinations[0]
    return {
        **placed_results(moved, 1, asked_yes(moved, 1), also_there=(0,)),
        "the other signer's app was left alone, and the log says why":
            says(moved.run, f"{LEFT_ALONE}{other} (status {checks.OTHER_SIGNER})"),
        "the other signer's app is byte for byte as it was": bool(foreign) and moved.apps[0] == foreign,
    }


def killed_results(moved: Moved) -> dict:
    """The rollback case's move, whose moved app was killed as it began."""
    run, app = moved.run, moved.layout.destinations[0]
    return {
        "the move ran and started the app": says(run, *asked_yes(moved, 0), f"installed (placed build 200 at {app})",
                                                 f"starting {app}"),
        "the new process was killed before it counted a start": run.status == -9
                                                                and "after its install" not in run.log,
        "the new app is in the folder, unconfirmed": bool(run.new) and moved.apps[0] == run.new
                                                     and "journal.txt" in run.updates,
        "the journal says that nothing was there, and one move":
            checks.in_order(run.journal, f"\napp={app}\n", "old_id=0\n", "\nmove-new ", "\ninstalled")
            and "\nexchange " not in run.journal and "\nmove-old " not in run.journal,
        "no app was kept": not moved.kept,
        **image_untouched(moved),
    }


def failed_start_results(moved: Moved, number: int) -> dict:
    """The rollback case's start NUMBER of the placed app, 1 or 2, which ends before the legal screen."""
    return {
        f"it is counted as start {number}": says(moved.run, f"start {number} of build 200 after its install"),
        "it did not reach the legal screen": "reached the legal screen" not in moved.run.log,
        "the new app and its journal are still there":
            bool(moved.run.new) and moved.apps[0] == moved.run.new and "journal.txt" in moved.run.updates,
        **image_untouched(moved),
    }


def rolled_back_results(moved: Moved) -> dict:
    """The rollback case's third start: there is no older app to restart into, so the game ends."""
    run, program = moved.run, moved.layout.destinations[0] / checks.PROGRAM
    return {
        "it rolled back, and said that the game has to be opened again":
            says(run, "rolled back build 200: it never reached the legal screen; restarting", checks.RESTARTING,
                 f"cannot restart {program}; open Iron Sights again"),
        "it ended with status 1": run.status == 1,
        "the folder is empty, and still there": moved.places == names_of() and moved.apps == ({}, {}),
        "the state names build 200 as bad": has_state(run, "bad_build=200"),
        "the new app and the journal are gone": "state.txt" in run.updates and not checks.leftovers(run.updates),
        "player data is untouched": run.maybe_player == checks.PLAYER_BYTES,
        **image_untouched(moved),
    }


def old_again_results(moved: Moved) -> dict:
    """The image's app started after the rollback, its check due."""
    return {
        "it checked, and build 200 is skipped": says(moved.run, CHECKING, SKIPPED_BAD),
        **not_asked(moved), **nothing_moved(moved),
    }


def press_install_results(evidence: checks.Evidence, program: Path) -> dict:
    """The page's Install in a folder that can be written, in Notify."""
    return {
        "the check, the button and the run came in order":
            says(evidence, CHECKING, AVAILABLE, PRESS_INSTALL, FROM_MENU),
        "the button was pressed once": count(evidence, "test: GE_UPDATE_TEST_PRESS ") == 1,
        "it asked nothing": count(evidence, ASKED) == 0,
        "the state names no move": "moved_to=/" not in evidence.state,
        **checks.installed_results(evidence, program),
    }
