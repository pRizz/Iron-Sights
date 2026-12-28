"""The pure parts of the Mac updater's end-to-end run (update_e2e_macos.py, FORK-095, UPD-006 Task 6):
where a run's files are, the environment the game gets, and what each case must show. Nothing here
signs, starts or deletes anything; test_update_e2e_macos.py tests it on any host.
"""
from dataclasses import dataclass, field
from pathlib import Path
import re

import lp64_play_run
import macos_platform
from package_macos import BUILD_INFO_NAME
from package_macos_archive import ARCHIVE_NAME, BUNDLE_NAME
from package_macos_checks import SUMS_NAME
from update_e2e import TAG

ROOT = Path(__file__).resolve().parents[2]
PROGRAM = "Contents/MacOS/IronSights"
NEW_FILE = "Contents/Resources/new-only.txt"
PLAYER_FILE, PLAYER_BYTES = "Data/Saves/updater-check.txt", b"player data"
# Beside every work folder's files: a folder with anything else in it is never emptied.
MARKER = "made-by-update_e2e_macos.txt"
SIGNATURE_TIME = re.compile(r"signature check: (\d+) ms")
OLD_BUILD, NEW_BUILD = 100, 200
# Why the system refuses an app: a sound one of another signer does not meet the requirement
# (errSecCSReqFailed), and one altered after signing is not what was sealed (errSecCSBadResource).
OTHER_SIGNER, ALTERED = -67050, -67054

LOOKING = "looking for a build to install at launch"
CHECKING = "checking for a newer build at launch"
RESTARTING = "restarting into the installed build"
STARTING = ": starting /"  # the app a move placed or found, by its path
FIRST_START = "start 1 of build 200 after its install"
CONFIRMED = "build 200 reached the legal screen"
REFUSED = "the new app's signature was refused:"
WAITS = "build 200 waits for the next launch"
MISSION_WAITS = "test: GE_UPDATE_TEST_LEAVE_MS=0"
SWAP_HELD = "test: GE_UPDATE_TEST_SWAP_MS="
# The game's own lines as the title loads the legal screen's model, and the logo's that follows it.
LEGAL_PAGE, AFTER_LEGAL = "ge: romdata: model PlegalpageZ", "ge: romdata: model PnintendologoZ"
DAM_LOADED = "bg tables bg/bg_dam_all_p.seg"  # the game's own line as Dam's rooms are read


@dataclass(frozen=True)
class Layout:
    """The folders of one case's runs, all under WORK's `run dir`: the space is part of the test."""
    work: Path

    @property
    def run(self) -> Path:
        return self.work / "run dir"

    @property
    def app(self) -> Path:
        return self.run / "apps" / BUNDLE_NAME

    @property
    def home(self) -> Path:
        return self.run / "home"

    @property
    def data(self) -> Path:
        return self.run / "data root/Iron Sights"

    @property
    def updates(self) -> Path:
        return self.data / "Data/Updates"

    @property
    def destinations(self) -> tuple:
        """The apps a run may become by a move (update_e2e_macos_move_checks.py)."""
        return ()


def work_problem(work: Path, marker: str = MARKER) -> str | None:
    """Why WORK, a resolved path, may not be this tool's folder, or None: it is emptied, and an app
    is replaced in it, so it is below this checkout's build/ and in no Applications folder. MARKER is the
    file a tool leaves in the folder it may empty."""
    if any(part.lower() == "applications" for part in work.parts):
        return f"{work} is in an Applications folder"
    if ROOT / "build" not in work.parents:
        return f"{work} is not below {ROOT / 'build'}"
    if work.exists() and (not work.is_dir() or (any(work.iterdir()) and not (work / marker).is_file())):
        return f"{work} holds files this tool did not make"
    return None


def inputs_problem(work: Path, rom: Path, build: Path) -> str | None:
    """Why ROM or BUILD, resolved like WORK, may not be used, or None: WORK is emptied first."""
    for option, path in (("--rom", rom), ("--build", build)):
        if path.is_relative_to(work):
            return f"{option} is inside {work}, which this tool empties"
    return None


def environment(inherited: dict, layout: Layout, rom: Path, downloads: str, frames: int, visible: bool = False,
                extra: dict | None = None, by_hand: bool = False, box: bool = False) -> dict:
    """A run's environment: INHERITED without its game variables, a hidden window unless VISIBLE, folders
    of its own, no crash report, and the updater's test variables for a build 100 whose releases are at
    DOWNLOADS. EXTRA adds a case's own. BY_HAND, the game reads the keyboard, the mouse and a controller,
    which every other run has it ignore (GE_NOINPUT). BOX, it may show a message box, which either of
    GE_FRAMES and GE_NOMSGBOX has it leave out: nothing then ends it but the person and its deadline."""
    fixed = {"HOME": str(layout.home), "GE_DATA_ROOT": str(layout.data),
             "GE_ICON_CACHE_DIR": str(layout.run / "icon cache"), "GE_ROM": str(rom), "GE_FRAMES": str(frames),
             "GE_SEED": "1", "GE_NOINISAVE": "1", "GE_CRASH_REPORTING": "0", "GE_UPDATE_TEST_DOWNLOADS": downloads,
             "GE_UPDATE_TEST_BUILD": str(OLD_BUILD), "GE_UPDATE_TEST_CI": "1", **(extra or {})}
    env = macos_platform.run_environment(inherited, lp64_play_run.host_video_variables("darwin"), fixed)
    if visible:
        for name in lp64_play_run.HIDDEN_VARIABLES:
            env.pop(name)
    if by_hand:
        env.pop("GE_NOINPUT")
    if box:
        for name in ("GE_FRAMES", "GE_NOMSGBOX"):
            env.pop(name)
    return env


def command(layout: Layout, *arguments: str, maybe_app: Path | None = None) -> list:
    """The game's command line: its executable in the app, or in MAYBE_APP, never `open`."""
    return [str((maybe_app or layout.app) / PROGRAM), *arguments]


def processes_under(folder: Path, listing: str) -> dict:
    """The processes whose program is under FOLDER, by number, from `ps -axo pid=,comm=`'s LISTING."""
    rows = (line.split(None, 1) for line in listing.splitlines())
    return {int(row[0]): row[1] for row in rows if len(row) == 2 and Path(row[1]).is_relative_to(folder)}


@dataclass(frozen=True)
class Evidence:
    """What a case's runs left: the updater's own LINES of the last run with the seconds each came at,
    how the run ended, and the files. OLD and NEW are the two apps' files as they were made."""
    old: dict
    new: dict
    lines: list = field(default_factory=list)
    status: int | None = 0
    seconds: float = 0.0  # from the game's start to its end
    frame_limit: bool = False  # the game's own last words: it reached GE_FRAMES
    maybe_dock_problems: tuple | None = ()  # None: too short to be sampled, or shown on purpose
    maybe_running: str | None = None  # the program of the process first started, after its restart
    requests: tuple = ()  # the paths the local server was asked for
    app: dict = field(default_factory=dict)
    beside: tuple = ()
    updates: tuple = ()
    state: str = ""
    journal: str = ""
    maybe_player: bytes | None = None
    home_used: bool = False
    verifies: bool = False

    @property
    def log(self) -> str:
        return "\n".join(text for _, text in self.lines)

    @property
    def fetched(self) -> set:
        """The names of the release's files the game asked for."""
        return {path.rsplit("/", 1)[-1] for path in self.requests}


def in_order(log: str, *texts: str) -> bool:
    """Whether LOG holds each of TEXTS, each after the one before it."""
    at = 0
    for text in texts:
        found = log.find(text, at)
        if found < 0:
            return False
        at = found + len(text)
    return True


def seconds_between(lines: list, first: str, second: str) -> float | None:
    """The time from the line holding FIRST to the next one holding SECOND, or None."""
    starts = [(index, at) for index, (at, text) in enumerate(lines) if first in text]
    if not starts:
        return None
    index, start = starts[0]
    return next((at - start for at, text in lines[index:] if second in text), None)


def clean_ends(evidence: Evidence) -> dict:
    """What every run that ends by itself must show, whatever the case. The Dock is left out of a run
    that could not be sampled."""
    dock = evidence.maybe_dock_problems
    return {
        "the game said it reached its frame limit, and ended well": evidence.frame_limit and evidence.status == 0,
        **({} if dock is None else {"the run stayed out of the Dock": not dock}),
        "the app's folder holds the app alone": evidence.beside == (BUNDLE_NAME,),
        "player data is untouched": evidence.maybe_player == PLAYER_BYTES,
        "nothing was made in the home's own data folder": not evidence.home_used,
        "the app at its path passes codesign --verify --deep --strict": evidence.verifies,
    }


def nothing_installed(evidence: Evidence) -> dict:
    """What a run that must not replace the app shows."""
    return {
        "the app at its path is byte for byte the old one": bool(evidence.old) and evidence.app == evidence.old,
        "nothing of the release is left in Data/Updates": not leftovers(evidence.updates),
        "the game did not restart": "restarting" not in evidence.log,
    }


def leftovers(updates: tuple) -> list:
    """The names in Data/Updates that an ended update must not leave."""
    return [name for name in updates
            if name.startswith(("build-", "discard-")) or name in ("journal.txt", "cleanup.txt")]


def only_checked(evidence: Evidence) -> dict:
    """What the server saw of a run that looks for a build and must not download it."""
    return {
        "the server was asked for the build info and the sums at most, never the archive":
            BUILD_INFO_NAME in evidence.fetched and evidence.fetched <= {BUILD_INFO_NAME, SUMS_NAME},
    }


def installed_results(evidence: Evidence, program: Path) -> dict:
    """What a swap, the restart and the confirmation leave, however the run came to them."""
    log = evidence.log
    return {
        "the signature check was timed, once": len(SIGNATURE_TIME.findall(log)) == 1,
        "the check, the restart, the first start and the confirmation came in that order":
            in_order(log, "signature check:", f"installed (installed: {TAG})", RESTARTING, FIRST_START, CONFIRMED),
        "it restarted once": log.count(RESTARTING) == 1,
        "after the restart the process first started, by the same number, runs the program in the app at its path":
            evidence.maybe_running == str(program),
        "the new build's marker file is in the app": NEW_FILE in evidence.app,
        "the app at its path is byte for byte the new one": bool(evidence.new) and evidence.app == evidence.new,
        "the kept app, the staged app and the journal are gone": not leftovers(evidence.updates),
        "the state records the install": f"installed: {TAG}" in evidence.state and "outcome=4" in evidence.state,
    }


def automatic_results(evidence: Evidence, program: Path) -> dict:
    return {"the launch's run started on the first frame": LOOKING in evidence.log,
            **installed_results(evidence, program)}


def notify_results(evidence: Evidence) -> dict:
    return {
        "the launch's check started on the first frame": "checking for a newer build at launch" in evidence.log,
        "the check found build 200": "available (a newer build is available: 200)" in evidence.log,
        "the state names the new build and its tag":
            all(text in evidence.state for text in ("newest=200\n", f"newest_tag={TAG}\n", "outcome=5\n")),
        "no new app was checked": "signature check:" not in evidence.log,
        **only_checked(evidence),
        **nothing_installed(evidence),
    }


def refused_results(evidence: Evidence, status: int) -> dict:
    """A new app refused with STATUS and no other: OTHER_SIGNER or ALTERED."""
    return {
        "the archive was downloaded": ARCHIVE_NAME in evidence.fetched,
        "the signature check was timed, once": len(SIGNATURE_TIME.findall(evidence.log)) == 1,
        f"the new app's signature was refused with status {status}":
            in_order(evidence.log, "signature check:", f"failed ({REFUSED} status {status})"),
        "the copy is not marked as one the system will not swap": "no_swap=/" not in evidence.state,
        **nothing_installed(evidence),
    }


def read_only_results(evidence: Evidence) -> dict:
    return {
        "the log says why it only checks":
            "this copy cannot replace itself: its folder cannot be written" in evidence.log,
        "it checked and found build 200": in_order(evidence.log, "checking for a newer build at launch",
                                                   "available (a newer build is available: 200)"),
        "no install was tried": LOOKING not in evidence.log and "signature check:" not in evidence.log,
        "the state names no no_swap": "no_swap=/" not in evidence.state,
        **only_checked(evidence),
        **nothing_installed(evidence),
    }


def killed_results(evidence: Evidence, kept: dict) -> dict:
    """The rollback case's install, whose restarted process was killed as it began. KEPT is the app
    at `previous`."""
    return {
        "the install ran and restarted": in_order(evidence.log, "signature check:", RESTARTING),
        "the new process was killed before it counted a start": evidence.status == -9
                                                                and FIRST_START not in evidence.log,
        "the new app is at the path, unconfirmed": evidence.app == evidence.new and "journal.txt" in evidence.updates,
        "the two apps were exchanged in one step, not moved by two renames":
            in_order(evidence.journal, "\nexchange ", "\nkeep ", "\ninstalled")
            and "\nmove-old " not in evidence.journal,
        "the old app is kept whole": bool(evidence.old) and kept == evidence.old,
    }


def failed_start_results(evidence: Evidence, number: int, kept: dict) -> dict:
    """The rollback case's start NUMBER, 1 or 2, which ends before the legal screen."""
    return {
        f"it is counted as start {number}": f"start {number} of build 200 after its install" in evidence.log,
        "it did not reach the legal screen": "reached the legal screen" not in evidence.log,
        "both apps are still there": evidence.app == evidence.new and kept == evidence.old,
    }


def rolled_back_results(evidence: Evidence) -> dict:
    """The rollback case's third start."""
    return {
        "it rolled back and restarted":
            in_order(evidence.log, "rolled back build 200: it never reached the legal screen", RESTARTING),
        "the old app is back byte for byte": bool(evidence.old) and evidence.app == evidence.old,
        "the state names build 200 as bad": "bad_build=200" in evidence.state,
        "the new app and the journal are gone": not leftovers(evidence.updates),
    }


def skipped_results(evidence: Evidence) -> dict:
    """The rollback case's fourth start, with --update-now."""
    return {
        "build 200 is skipped": "skipping the rolled-back build: 200" in evidence.log,
        "no new app was checked": "signature check:" not in evidence.log,
        **nothing_installed(evidence),
    }


def away_results(evidence: Evidence, output: str) -> dict:
    """The mission case's first part: the worker asks when a mission has loaded. OUTPUT is the game's."""
    return {
        "Dam had loaded when the worker asked": in_order(output, DAM_LOADED, f"available ({WAITS})"),
        "the new app was ready when the worker asked": in_order(evidence.log, LOOKING, "signature check:",
                                                                "test: GE_UPDATE_TEST_ASK_MS=", f"available ({WAITS})"),
        "the state does not hold the next launch back": "last_check=0\n" in evidence.state,
        **nothing_installed(evidence),
    }


def held_results(evidence: Evidence, output: str, program: Path) -> dict:
    """The mission case's second part: a mission starts while a granted swap is held."""
    return {
        "Dam was not loaded before the restart, and was after it":
            in_order(output, RESTARTING, DAM_LOADED) and DAM_LOADED not in output.split(RESTARTING)[0],
        "the mission's load found the swap in hand and waited, and the game restarted":
            in_order(evidence.log, SWAP_HELD, MISSION_WAITS, f"installed (installed: {TAG})", RESTARTING),
        "the swap ended within the wait": "did not finish in time" not in evidence.log
                                          and "starts next time" not in evidence.log,
        **installed_results(evidence, program),
    }


def past_legal(output: str) -> dict:
    return {"the game drew its legal screen and went on from it": in_order(output, LEGAL_PAGE, AFTER_LEGAL)}


def stopped_results(evidence: Evidence, launch: str, output: str) -> dict:
    """A LAUNCH's check of a release without the Mac's build info, which is how the updates of players' Macs are
    stopped. OUTPUT is the game's."""
    asked = f"/releases/latest/download/{BUILD_INFO_NAME}"
    texts = [text.split(": ", 1)[-1] for _, text in evidence.lines]
    return {
        "the check began and failed, the log says why, and nothing came after it":
            len(texts) == 2 and texts[0] == launch and asked in texts[1]
            and texts[1].startswith("failed (Server error 404: "),
        "the server was asked for the build info alone, once": evidence.requests == (asked,),
        "the state holds the failure and the time of the check":
            re.search(r"^last_check=[1-9]", evidence.state, re.MULTILINE) is not None
            and "outcome=3\n" in evidence.state,
        "the state names no move": bool(evidence.state) and "moved_to=/" not in evidence.state,
        **past_legal(output),
        **nothing_installed(evidence),
    }


def stopped_again_results(evidence: Evidence, state: str, output: str) -> dict:
    """The launch right after that one, which left STATE."""
    return {
        "it asked for nothing, and its log says nothing: the check is not due for twelve hours":
            evidence.requests == () and not evidence.lines,
        "the state is as it was": bool(state) and evidence.state == state,
        **past_legal(output),
        **nothing_installed(evidence),
    }
