"""End-to-end check of the in-game updater in a real Mac game (FORK-095, UPD-006 Task 6).

    python3 scripts/port/macos_build.py --work build/mac/deps --output build/mac/update-test \\
        --define GE_MAC_UPDATER=ON --define GE_UPDATE_TEST=ON
    python3 scripts/port/update_e2e_macos.py --build build/mac/update-test --rom "$GE_ROM"
        [--work build/mac/update-e2e] [--case NAME] [--identity WANTED] [--shots N] [--visible] [--keep]
        [--frames N] [--by-hand]

It makes two apps from the test build with the packager's own functions, A and B, which has one more
resource, and signs both with the login keychain's Apple Development identity. B's archive is served on
127.0.0.1 as build 200, and A is run as build 100 from WORK/run dir/apps, with a HOME and a data root of
its own beside it. The cases (update_e2e_macos_checks.py has what each must show):

    automatic   A installs B, restarts into it, and B confirms at the legal screen
    notify      A finds build 200 and moves nothing
    rollback    B is installed and never reaches the legal screen: the third start puts A back
    refused     B signed ad hoc: refused, A untouched
    changed     B with a resource altered after signing: refused, A untouched
    read-only   A in a folder that takes no writes: it only checks
    mission     a mission loaded before the swap keeps A; one started during it waits, then B starts

and those of the move to another folder, which update_e2e_macos_move.py (UPD-007) and
update_e2e_macos_more.py (UPD-008) list.

Runs are hidden, silent and limited in time; only processes this tool started are ever killed, by number.
--visible shows the window, for a person to watch. With it, --by-hand leaves out the presses the
test build's switches give in a person's place, prints what the person at the Mac is to do in each
launch, and judges the run as before; --frames gives them the time (each launch runs N frames, and so
does the app a launch restarts into or moves to).
Nothing is sent to Apple: the signatures carry no timestamp, and nothing is notarized. macOS may ask
whether codesign may use the key: that is for the person at the Mac to answer. It is in no workflow, since
it needs the identity and the ROM. WORK is deleted on success unless --keep; it holds ROM-derived files
and is never committed.
"""
import argparse
import contextlib
import json
import os
from pathlib import Path
import plistlib
import select
import shutil
import signal
import subprocess
import sys
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)
import macos_platform  # noqa: E402
import macos_platform_cases  # noqa: E402
import package_macos  # noqa: E402
import package_macos_archive as archive  # noqa: E402
import package_macos_checks as package  # noqa: E402
import update_e2e  # noqa: E402
import update_e2e_macos_checks as checks  # noqa: E402
import update_e2e_macos_more as more  # noqa: E402
import update_e2e_macos_move as move  # noqa: E402

CODESIGN_SECONDS = 120
POLL_SECONDS, WATCH_SECONDS, ORPHAN_SECONDS = 0.01, 0.25, 15
FRAMES = 900  # 15 s, before a restart and again after it
WATCHED_FRAMES = 60  # a shorter run may end between two samples of the Dock's list
INFO_NAME = package_macos.BUILD_INFO_NAME


class Stop(Exception):
    """The run cannot go on; its message says why."""


# ---- the two apps -----------------------------------------------------------------------------

@contextlib.contextmanager
def errors_to(log: Path):
    """What this process and the tools it runs write to stderr goes to LOG: the packager's codesign and
    strip say on every run that they replace a signature."""
    sys.stderr.flush()
    kept = os.dup(2)
    try:
        with log.open("ab") as sink:
            os.dup2(sink.fileno(), 2)
            yield
    finally:
        sys.stderr.flush()
        os.dup2(kept, 2)
        os.close(kept)


def codesign(path: Path, identity: package_macos.Identity | None, maybe_identifier: str | None = None,
             timestamp: bool = False) -> None:
    """The packager's signature of PATH, without the timestamp a server would have to give unless TIMESTAMP
    asks for it (an app that is to be notarized: update_translocated_macos.py)."""
    arguments = ["--timestamp=none" if argument == "--timestamp" and not timestamp else str(argument)
                 for argument in package_macos.codesign_args(path, identity, maybe_identifier)]
    try:
        done = subprocess.run(arguments, capture_output=True, text=True, timeout=CODESIGN_SECONDS)
    except subprocess.TimeoutExpired:
        raise Stop(f"codesign did not end in {CODESIGN_SECONDS} s on {path.name}: a keychain prompt is probably"
                   " waiting for the person at this Mac") from None
    if done.returncode != 0:  # its words can name the certificate, so they are not repeated
        raise Stop(f"codesign failed on {path.name} with status {done.returncode}")


def sign_app(app: Path, identity: package_macos.Identity | None, timestamp: bool = False) -> None:
    """Sign APP as make_bundle does: the inner code, the reporter's record of it, then the bundle."""
    contents = app / "Contents"
    for relative in package.SIGNED_INNER:
        codesign(contents / relative, identity, timestamp=timestamp)
    record = contents / "Resources/sentry-build.json"
    reporter = (contents / "Frameworks" / package.SENTRY_LIBRARY, contents / "MacOS" / package.HELPER)
    info = dict(json.loads(record.read_text()), sha256={path.name: package_macos.sha256(path) for path in reporter})
    record.write_text(json.dumps(info, indent=2) + "\n")
    codesign(app, identity, package.IDENTIFIER, timestamp=timestamp)


def set_build(app: Path, build: int) -> None:
    """Make APP, not signed yet, BUILD to whoever reads its Info.plist: a move asks a copy it finds."""
    plist = app / "Contents/Info.plist"
    plist.write_bytes(plistlib.dumps(dict(plistlib.loads(plist.read_bytes()), CFBundleVersion=str(build))))


def verifies(app: Path) -> bool:
    return package.output("codesign", "--verify", "--deep", "--strict", app).returncode == 0


def write_release(folder: Path, files: dict) -> Path:
    """A release of the app FILES in FOLDER: the archive and its sums (serve adds the build info)."""
    folder.mkdir(parents=True)
    packed = folder / archive.ARCHIVE_NAME
    packed.write_bytes(archive.update_archive_bytes(files))
    (folder / package.SUMS_NAME).write_text(package_macos.sums_text([packed]))
    return folder


# ---- one run of the game --------------------------------------------------------------------------

def processes(folder: Path) -> dict:
    listing = subprocess.run(["ps", "-axww", "-o", "pid=,comm="], capture_output=True, text=True, check=True,
                             timeout=10).stdout
    return checks.processes_under(folder, listing)


def program_of(number: int) -> str:
    """The path of the program process NUMBER runs now, or "" when there is none."""
    return subprocess.run(["ps", "-ww", "-o", "comm=", "-p", str(number)], capture_output=True, text=True,
                          timeout=10).stdout.strip()


class LogTail:
    """The updater's lines as they are added to its log, each with the time it was first seen."""

    def __init__(self, path: Path):
        self.path, self.lines, self.partial = path, [], b""
        self.at = path.stat().st_size if path.is_file() else 0

    def read(self) -> None:
        if not self.path.is_file():
            return
        with self.path.open("rb") as log:
            log.seek(self.at)
            added = log.read()
        self.at += len(added)
        *whole, self.partial = (self.partial + added).split(b"\n")
        self.lines += [(time.monotonic(), line.decode("utf-8", "replace")) for line in whole]


class Run:
    """The apps, the releases, the work folder and the checks so far."""

    def __init__(self, args, work: Path, identity: package_macos.Identity):
        self.args, self.work, self.identity = args, work, identity
        self.layout = checks.Layout(work)
        self.results, self.output, self.count, self.requests = [], "", 0, []
        self.answer_seconds = 0  # how long the server waits before each answer
        self.before_answer = lambda: time.sleep(self.answer_seconds)
        self.frames, self.by_hand = FRAMES, False  # --frames and --by-hand

    def make_apps(self, timestamp: bool = False) -> None:
        apps, signing = {}, {"timestamp": True} if timestamp else {}
        with errors_to(self.work / "packager.log"):
            for name in ("a", "b"):
                apps[name] = package_macos.make_bundle(self.args.build, self.work / f"app {name}")
        (apps["b"] / checks.NEW_FILE).write_bytes(b"from build 200\n")
        for name, build in (("a", checks.OLD_BUILD), ("b", checks.NEW_BUILD)):
            set_build(apps[name], build)
        for app in apps.values():
            sign_app(app, self.identity, **signing)
            if not verifies(app):
                raise Stop(f"{app} does not verify as it was signed")
        self.old, self.new = archive.bundle_files(apps["a"]), archive.bundle_files(apps["b"])
        self.app, self.new_app = apps["a"], apps["b"]
        ad_hoc = self.work / "app b ad hoc" / archive.BUNDLE_NAME
        archive.write_bundle(self.new, ad_hoc)
        sign_app(ad_hoc, None)
        if not verifies(ad_hoc):
            raise Stop("the app signed ad hoc does not verify, so its refusal would show nothing")
        self.foreign_app = ad_hoc
        notice = "Contents/Resources/LICENSE.txt"
        changed = dict(self.new)
        changed[notice] = (changed[notice][0] + b"altered after signing\n", False)
        self.releases = {name: write_release(self.work / "releases" / name, files) for name, files in
                         (("good", self.new), ("ad hoc", archive.bundle_files(ad_hoc)), ("changed", changed))}

    def lay_out(self, mode: str) -> None:
        """A as it is installed, with new_run's folders."""
        self.new_run(mode)
        self.layout.app.parent.mkdir()
        package_macos.run("ditto", self.app, self.layout.app)

    def new_run(self, mode: str) -> None:
        """An emptied run folder, with a data root that asks for MODE and holds a player's file."""
        layout = self.layout
        if layout.run.exists():
            shutil.rmtree(layout.run)
        for folder in (layout.home, layout.data, layout.run / "icon cache"):
            folder.mkdir(parents=True)
        (layout.data / "midas.ini").write_text(f"{lp64_play_run.WINDOWED_INI}[updates]\nmode={mode}\n")
        player = layout.data / checks.PLAYER_FILE
        player.parent.mkdir(parents=True)
        player.write_bytes(checks.PLAYER_BYTES)

    def play(self, downloads: str, *arguments: str, frames: int | None = None, kill_at_restart: bool = False,
             extra: dict | None = None, maybe_app: Path | None = None, maybe_each_poll=None,
             maybe_box_seconds: int | None = None) -> checks.Evidence:
        """Run the installed app, or MAYBE_APP, to its end and return what it left. The restart is an exec,
        so it is the same process; KILL_AT_RESTART ends it as that exec happens. MAYBE_EACH_POLL is
        called at every poll of the log once the new build has counted its first start. MAYBE_BOX_SECONDS: the
        run is to show a message box, and is ended when nobody has answered it in that time."""
        layout, frames = self.layout, self.frames if frames is None else frames
        if self.args.shots:
            extra = {"GE_SHOT": str(self.args.shots), **(extra or {})}
        env = checks.environment(dict(os.environ), layout, self.args.rom, downloads, frames, self.args.visible, extra,
                                 self.by_hand, box=maybe_box_seconds is not None)
        command = checks.command(layout, *arguments, maybe_app=maybe_app)
        program = Path(command[0])
        self.count += 1
        self.requests.clear()
        output = self.work / f"output-{self.count:02}.log"
        tail = LogTail(layout.updates / "log.txt")
        watches = [macos_platform_cases.Watch(path, not self.args.visible) for path in
                   (program, *(app / checks.PROGRAM for app in layout.destinations if app != maybe_app))]
        deadline = time.monotonic() + (maybe_box_seconds or 2 * lp64_play_run.timeout_seconds(frames))
        began = time.monotonic()
        with output.open("wb") as sink:
            game = subprocess.Popen(command, cwd=layout.run, env=env, stdin=subprocess.DEVNULL, stdout=sink,
                                    stderr=subprocess.STDOUT)
        ended = threading.Event()
        watcher = threading.Thread(target=self.sample, args=(watches, ended), daemon=True)
        watcher.start()
        maybe_running = None
        try:
            maybe_running = self.follow(game, command[0], tail, deadline, kill_at_restart, maybe_each_poll)
        finally:
            if game.poll() is None:
                print(f"killing the game this tool started (process {game.pid}): it did not end in time")
                game.kill()
            game.wait()
            seconds = time.monotonic() - began
            ended.set()
            watcher.join(30)
            self.end_children()
        tail.read()
        self.keep_pictures("at the end")
        self.output = output.read_text(encoding="utf-8", errors="replace")
        for _, line in tail.lines:
            print(f"    {line}")
        return self.evidence(
            lines=tail.lines, status=game.returncode, seconds=seconds,
            frame_limit=macos_platform.FRAME_LIMIT_LINE in self.output,
            maybe_dock_problems=self.dock_problems(watches, frames, kill_at_restart, maybe_running),
            maybe_running=maybe_running, requests=tuple(self.requests))

    def dock_problems(self, watches: list, frames: int, killed: bool, maybe_running: str | None) -> tuple | None:
        """What the watches say, the started app's first; None, and a line that says so, for a run they cannot
        speak for: one shown on purpose, or over so soon that it may never have been listed. A listing in the
        Dock always counts, and MAYBE_RUNNING, an app the run became by a move, must have been listed too."""
        if not self.args.visible:
            seen_long_enough = frames >= WATCHED_FRAMES and not killed
            problems = (*watches[0].problems(seen_long_enough),
                        *(problem for watch in watches[1:] for problem in
                          watch.problems(seen_long_enough and str(watch.program) == maybe_running)))
            if problems or seen_long_enough:
                return problems
        print(f"SKIP the Dock is not checked: the run was {'shown' if self.args.visible else 'too short to sample'}")
        return None

    @staticmethod
    def sample(watches: list, ended: threading.Event) -> None:
        while not ended.wait(WATCH_SECONDS):
            for watch in watches:
                watch.sample()

    def keep_pictures(self, which: str) -> None:
        """Move the pictures written so far to a folder of this run's own: the restarted game numbers its
        own from the start again, over them."""
        for picture in self.layout.run.glob("shot_*.bmp"):
            folder = self.work / "pictures" / f"{self.count:02} {which}"
            folder.mkdir(parents=True, exist_ok=True)
            picture.rename(folder / picture.name)

    def follow(self, game, program: str, tail: LogTail, deadline: float, kill_at_restart: bool,
               maybe_each_poll=None) -> str | None:
        """Read the log until GAME, started as PROGRAM, ends or the DEADLINE passes; with KILL_AT_RESTART,
        kill the game as the kernel says it has replaced its program. Returns the program GAME's process ran
        when the new build had counted its first start, or the other one it became by a move; or None."""
        maybe_queue = maybe_running = None
        counted = False
        if kill_at_restart:
            maybe_queue = select.kqueue()
            maybe_queue.control([select.kevent(game.pid, select.KQ_FILTER_PROC, select.KQ_EV_ADD,
                                               select.KQ_NOTE_EXEC)], 0)
        while game.poll() is None and time.monotonic() < deadline:
            if maybe_queue is None:
                time.sleep(POLL_SECONDS)
            elif maybe_queue.control(None, 1, POLL_SECONDS):
                game.kill()
                game.wait()
            tail.read()
            was_counted, counted = counted, any(checks.FIRST_START in line for _, line in tail.lines)
            if counted and not was_counted:
                self.keep_pictures("before the restart")
            if counted and maybe_each_poll is not None:
                maybe_each_poll()
            if maybe_running is None and counted:
                maybe_running = program_of(game.pid)
            elif maybe_running is None and any(checks.STARTING in line for _, line in tail.lines):
                now = program_of(game.pid)
                maybe_running = now if now.startswith("/") and now != program else None
        if maybe_queue is not None:
            maybe_queue.close()
        return maybe_running

    def end_children(self) -> None:
        """Wait for what the game started (its icon worker), and kill what stays."""
        deadline = time.monotonic() + ORPHAN_SECONDS
        while (left := processes(self.layout.run)) and time.monotonic() < deadline:
            time.sleep(0.2)
        for number in left:
            print(f"killing a process the game left (process {number})")
            os.kill(number, 9)

    def evidence(self, **run) -> checks.Evidence:
        """What is on disk now, with what play saw of the RUN."""
        layout = self.layout
        state, journal = layout.updates / "state.txt", layout.updates / "journal.txt"
        player = layout.data / checks.PLAYER_FILE
        return checks.Evidence(
            old=self.old, new=self.new, **run,
            app=archive.bundle_files(layout.app) if layout.app.is_dir() else {},
            beside=tuple(sorted(path.name for path in layout.app.parent.iterdir())),
            updates=tuple(sorted(path.name for path in layout.updates.iterdir())) if layout.updates.is_dir() else (),
            state=state.read_text(encoding="utf-8") if state.is_file() else "",
            journal=journal.read_text(encoding="utf-8") if journal.is_file() else "",
            maybe_player=player.read_bytes() if player.is_file() else None,
            home_used=(layout.home / macos_platform_cases.PLAYER_FOLDER).exists(), verifies=verifies(layout.app))

    def kept(self) -> dict:
        previous = self.layout.updates / checks.TAG / "previous"
        return archive.bundle_files(previous) if previous.is_dir() else {}

    # ---- the cases ------------------------------------------------------------------------------

    def judge(self, part: str, results: dict) -> None:
        for name, passed in results.items():
            print(f"{'PASS' if passed else 'FAIL'} {part}: {name}", flush=True)
            self.results.append((part, name, passed))

    def times(self, part: str, evidence: checks.Evidence, since: str = checks.RESTARTING) -> None:
        for match in checks.SIGNATURE_TIME.finditer(evidence.log):
            print(f"time {part}: signature check {match[1]} ms")
        for name, text in (("its first line", checks.FIRST_START), ("the legal screen", checks.CONFIRMED)):
            seconds = checks.seconds_between(evidence.lines, since, text)
            if seconds is not None:
                print(f"time {part}: from the restart to {name} {seconds:.2f} s")

    def one_run(self, case: str, downloads: str, mode: str, results) -> None:
        self.lay_out(mode)
        evidence = self.play(downloads)
        self.judge(case, {**results(evidence), **checks.clean_ends(evidence)})
        self.times(case, evidence)

    def automatic(self, downloads: str) -> None:
        self.one_run("automatic", downloads, "automatic",
                     lambda evidence: checks.automatic_results(evidence, self.layout.app / checks.PROGRAM))

    def notify(self, downloads: str) -> None:
        self.one_run("notify", downloads, "notify", checks.notify_results)

    def refused(self, downloads: str) -> None:
        self.one_run("refused", downloads, "automatic",
                     lambda evidence: checks.refused_results(evidence, checks.OTHER_SIGNER))

    def changed(self, downloads: str) -> None:
        self.one_run("changed", downloads, "automatic",
                     lambda evidence: checks.refused_results(evidence, checks.ALTERED))

    def read_only(self, downloads: str) -> None:
        self.lay_out("automatic")
        self.layout.app.parent.chmod(0o555)
        try:
            evidence = self.play(downloads)
        finally:
            self.layout.app.parent.chmod(0o755)
        self.judge("read-only", {**checks.read_only_results(evidence), **checks.clean_ends(evidence)})

    def rollback(self, downloads: str) -> None:
        self.lay_out("automatic")
        evidence = self.play(downloads, kill_at_restart=True)
        self.judge("rollback, the install", checks.killed_results(evidence, self.kept()))
        self.times("rollback, the install", evidence)
        for number in (1, 2):
            evidence = self.play(downloads, frames=1)
            self.judge(f"rollback, start {number}", {**checks.failed_start_results(evidence, number, self.kept()),
                                                     **checks.clean_ends(evidence)})
        evidence = self.play(downloads, frames=1)
        self.judge("rollback, start 3", {**checks.rolled_back_results(evidence), **checks.clean_ends(evidence)})
        evidence = self.play(downloads, "--update-now")
        self.judge("rollback, start 4", {**checks.skipped_results(evidence), **checks.clean_ends(evidence)})

    def mission(self, downloads: str) -> None:
        """GE_STAGE leaves the title for Dam after GE_STAGE_AFTER ticks, as the mission smoke does. The
        worker, ready in about a second, is held before its question, or after the answer."""
        self.lay_out("automatic")
        evidence = self.play(downloads, frames=1200, extra={"GE_STAGE": "dam", "GE_UPDATE_TEST_ASK_MS": "9000"})
        part = "mission, before the swap"
        self.judge(part, {**checks.away_results(evidence, self.output), **checks.clean_ends(evidence)})
        self.lay_out("automatic")
        evidence = self.play(downloads, frames=1200, extra={
            "GE_STAGE": "dam", "GE_STAGE_AFTER": "240", "GE_UPDATE_TEST_SWAP_MS": "8000",
            "GE_UPDATE_TEST_LEAVE_MS": "0"})
        part = "mission, during the swap"
        self.judge(part, {**checks.held_results(evidence, self.output, self.layout.app / checks.PROGRAM),
                          **checks.clean_ends(evidence)})
        self.times(part, evidence)
        seconds = checks.seconds_between(evidence.lines, checks.MISSION_WAITS, checks.RESTARTING)
        if seconds is not None:
            print(f"time {part}: the mission's load waited {seconds:.2f} s")


CASES = {"automatic": ("good", Run.automatic), "notify": ("good", Run.notify), "rollback": ("good", Run.rollback),
         "refused": ("ad hoc", Run.refused), "changed": ("changed", Run.changed),
         "read-only": ("good", Run.read_only), "mission": ("good", Run.mission),
         **{name: ("good", case) for name, case in (move.CASES | more.CASES).items()}}


def run_case(run: Run, name: str) -> None:
    release, case = CASES[name]
    folder, began = run.releases[release], time.monotonic()
    print(f"--- {name}", flush=True)
    server, downloads = update_e2e.serve(folder, 0, run.requests, lambda: run.before_answer())
    try:
        shutil.copyfile(folder / "build-info.json", folder / INFO_NAME)
        case(run, downloads)
    finally:
        server.shutdown()
        server.server_close()
    print(f"time {name}: {time.monotonic() - began:.0f} s in all", flush=True)


def find_identity(wanted: str) -> package_macos.Identity:
    """The Apple Development identity WANTED names. The packager's own refusals can hold a certificate's
    hash or what was asked for, so they are not repeated."""
    listing = package.output("security", "find-identity", "-v", "-p", "codesigning").stdout
    try:
        identity = package_macos.resolve_identity(wanted, listing, development=True)
    except ValueError:
        raise Stop("--identity does not name exactly one Apple Development identity in the keychain") from None
    if identity.kind != "development":
        raise Stop("this run signs with an Apple Development identity only")
    return identity


def prepare(args) -> Run:
    """The checks before anything is written, the emptied work folder, and the two apps."""
    work = args.work.resolve()
    problem = checks.work_problem(work) or checks.inputs_problem(work, args.rom, args.build)
    if problem is not None:
        raise Stop(problem)
    others = {number: program for number, program in processes(checks.ROOT / "build").items()
              if Path(program).name == package.EXECUTABLE}
    if others:
        raise Stop(f"a game runs from this checkout's build folders: {others}")
    if os.path.ismount(move.mount_point(work)):
        raise Stop(f"an image of an earlier run is still attached: hdiutil detach '{move.mount_point(work)}'")
    identity = find_identity(args.identity)
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    (work / checks.MARKER).write_text("update_e2e_macos.py made this folder and empties it at its next run.\n")
    run = Run(args, work, identity)
    run.frames, run.by_hand = args.frames, args.by_hand
    run.make_apps()
    return run


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--rom", type=Path, required=True)
    parser.add_argument("--work", type=Path, default=checks.ROOT / "build/mac/update-e2e")
    parser.add_argument("--case", choices=tuple(CASES), action="append", help="one case (repeatable; default: all)")
    parser.add_argument("--identity", default="Apple Development:", help="the identity, by name or SHA-1")
    parser.add_argument("--shots", type=int, default=0, metavar="N",
                        help="a picture of every Nth frame, in WORK/pictures (keep them with --keep)")
    parser.add_argument("--visible", action="store_true", help="show the game's window and its Dock icon")
    parser.add_argument("--keep", action="store_true", help="keep WORK on success")
    parser.add_argument("--frames", type=int, default=FRAMES, metavar="N",
                        help=f"the frames of each launch, 60 a second (default {FRAMES})")
    parser.add_argument("--by-hand", action="store_true",
                        help="with --visible: the person at the Mac presses, not the test switches")
    args = parser.parse_args(argv)
    if args.by_hand and not args.visible:
        parser.error("--by-hand needs --visible: a hidden window takes no press")
    if args.frames < 1:
        parser.error("--frames is at least 1")
    if sys.platform != "darwin":
        parser.error("the Mac's updater is run on a Mac")
    args.build, args.rom = args.build.resolve(strict=True), args.rom.resolve(strict=True)
    # A deadline's SIGTERM must still kill the game and detach the image, as every finally here does.
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(128 + signal.SIGTERM))
    began = time.monotonic()
    try:
        run = prepare(args)
        print(f"time apps: made, signed and packed in {time.monotonic() - began:.0f} s", flush=True)
        for name in args.case or CASES:
            run_case(run, name)
    except subprocess.SubprocessError as problem:  # its own words hold the whole command line
        tool = Path(str(problem.cmd[0])).name
        how = "did not end in time" if isinstance(problem, subprocess.TimeoutExpired) else \
            f"failed with status {problem.returncode}"
        print(f"update_e2e_macos: {tool} {how}", file=sys.stderr)
        return 1
    except (Stop, ValueError, OSError) as problem:
        print(f"update_e2e_macos: {problem}", file=sys.stderr)
        return 1
    failed = [f"{part}: {name}" for part, name, passed in run.results if not passed]
    print(f"{len(run.results) - len(failed)} of {len(run.results)} checks passed in {time.monotonic() - began:.0f} s")
    if failed or args.keep:
        print(f"kept {run.work}")
    else:
        shutil.rmtree(run.work)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
