"""ROM-free crash cases for the packaged macOS game (MAC-005 Task 5, verification 11).

    python3 scripts/port/test_sentry_macos.py --image build/mac/dist/Iron-Sights-macos-arm64.dmg \\
        --build build/mac/release --output "build/mac/crash check"

The disk image is attached read-only and unlisted under OUTPUT, as the package check attaches it.
Every run reports to a loopback receiver (test_sentry_windows.Receiver): the check refuses to run
the game without that GE_SENTRY_DSN, so nothing reaches the real project. Each case has its own
HOME and icon cache, in folders with a space, and the hidden-window variables, but not GE_NOINPUT,
which would leave reporting off. The cases are test_sentry_linux.py's without its AppImage and
Steam Deck ones, plus `image`, which runs the app from the attached image; the others run copies
of it. The `enabled` event must name the game's image by the LC_UUID of the tree's dSYM, with a
frame inside it. After each case the bundle's files and signature are as before, any crash
database is under the player's folder, and no sentry-crash from the run is left. OUTPUT keeps
captured-event.json, results.json and a zip of the logs; the copies and the mount are removed.
"""
import argparse
from dataclasses import dataclass
import gzip
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import zipfile
from http.server import ThreadingHTTPServer

sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_sentry_windows import Receiver  # noqa: E402
import macos_platform_cases  # noqa: E402

BUNDLE = "Iron Sights.app"
EXECUTABLE = Path("Contents/MacOS/IronSights")
HELPER = "sentry-crash"
PLAYER_FOLDER = Path("Library/Application Support/Iron Sights")
DSYM_DWARF = Path("symbols/IronSights.dSYM/Contents/Resources/DWARF/IronSights")
# What keeps a run off the screen and out of the Dock, as lp64_play_run's set does on a Mac, less
# its GE_NOINPUT: the adapter leaves reporting off under that variable.
HIDDEN = {"GE_WINDOW_HIDDEN": "1", "SDL_MAC_BACKGROUND_APP": "1", "SDL_AUDIODRIVER": "dummy",
          "GE_NOMSGBOX": "1"}
LOOPBACK_DSN = re.compile(r"^http://public@127\.0\.0\.1:\d+/1$")
UUID_LINE = re.compile(r"^UUID: ([0-9A-Fa-f-]{36}) \(arm64\)", re.MULTILINE)
RUN_SECONDS = 30
UPLOAD_SECONDS = 6
HELPER_GRACE_SECONDS = 2


@dataclass(frozen=True)
class Case:
    name: str
    args: tuple
    uploads: bool = False
    exits_zero: bool = False
    from_image: bool = False
    active: bool | None = None  # what `ge: crash reporting ... active=` must say, when it matters


CRASH = ("--test-crash-reporting",)
CHECK = ("--check-crash-reporting",)
CASES = (
    Case("enabled", CRASH, uploads=True, active=True),
    Case("healthy", CHECK, exits_zero=True, active=True),
    Case("optout", CRASH, active=False),
    Case("toggle-off", ("--test-crash-reporting-optout",)),
    Case("override-off", CRASH, active=False),
    Case("missing-sdk", CHECK, exits_zero=True, active=False),
    Case("symlink-cache", CHECK, exits_zero=True),  # refused before the line: a linked database
    Case("offline-retry", CRASH, uploads=True, active=True),
    Case("image", CRASH, uploads=True, from_image=True, active=True),
)


def dwarf_uuid(text: str) -> str:
    """The arm64 UUID in `dwarfdump --uuid`'s TEXT, in lower case as Sentry writes a debug ID."""
    match = UUID_LINE.search(text)
    if match is None:
        raise ValueError(f"no arm64 UUID in: {text.strip()}")
    return match[1].lower()


def envelope_event(body: bytes) -> dict:
    """The event item of the Sentry envelope BODY, gzipped or not."""
    if body[:2] == b"\x1f\x8b":
        body = gzip.decompress(body)
    lines = body.splitlines()
    for index in range(1, len(lines) - 1):
        try:
            header = json.loads(lines[index])
        except ValueError:
            continue
        if isinstance(header, dict) and header.get("type") == "event":
            return json.loads(lines[index + 1])
    raise ValueError("the envelope holds no event")


def game_image(event: dict, uuid: str) -> dict:
    """The game's image in EVENT. It must carry the debug ID UUID, and a frame of the crash must
    lie inside it, so that the uploaded dSYM symbolicates the report."""
    image = next(image for image in event["debug_meta"]["images"] if image["code_file"].endswith("/IronSights"))
    assert image["debug_id"] == uuid, ("the game's debug ID is not the dSYM's UUID", image["debug_id"], uuid)
    start = int(image["image_addr"], 16)
    end = start + image["image_size"]
    stacks = [value.get("stacktrace", {}) for key in ("exception", "threads")
              for value in event.get(key, {}).get("values", [])]
    addresses = [int(frame["instruction_addr"], 16) for stack in stacks for frame in stack.get("frames", [])]
    assert any(start <= address < end for address in addresses), ("no frame inside the game", image)
    return image


def case_environment(inherited: dict, port: int, home: Path) -> dict:
    """A case's environment: INHERITED without its game variables, the receiver on PORT as the DSN,
    HOME and its icon cache, and HIDDEN."""
    env = {key: value for key, value in inherited.items() if not key.startswith("GE_")}
    env.update(HIDDEN)
    env.update(GE_SENTRY_DSN=f"http://public@127.0.0.1:{port}/1", GE_SENTRY_ENVIRONMENT="macos-ci-smoke",
               GE_SENTRY_DEBUG="1", HOME=str(home), GE_ICON_CACHE_DIR=str(home / "icon cache"))
    return env


def dsn_problems(env: dict) -> list:
    """Why ENV must not run the game: a GE_SENTRY_DSN missing or not the loopback receiver's."""
    dsn = env.get("GE_SENTRY_DSN")
    if dsn is None:
        return ["GE_SENTRY_DSN is not set; the game would report to the DSN it was built with"]
    if not LOOPBACK_DSN.match(dsn):
        return [f"GE_SENTRY_DSN {dsn} is not the loopback receiver"]
    return []


def helper_processes(game: int, listing: str) -> list:
    """The ids in LISTING, `ps -axww -o pid=,ppid=,command=`'s output, of the helper the game with
    the pid GAME started: its child while it runs (shown as `(sentry-crash)` before its arguments
    are readable, measured), or a `sentry-crash GAME ...` left after the game has ended."""
    pids, rest = [], []
    for line in listing.splitlines():
        words = line.split(None, 2)
        if len(words) < 3 or not words[0].isdigit():
            continue
        pid, parent, command = int(words[0]), words[1], words[2]
        if parent == str(game) and Path(command.split()[0].strip("()")).name == HELPER:
            pids.append(pid)
        else:
            rest.append(f"{pid} {command}")
    return pids + macos_platform_cases.helper_processes({game}, "\n".join(rest))


def output(*args, seconds: int = 60) -> subprocess.CompletedProcess:
    return subprocess.run([str(arg) for arg in args], capture_output=True, text=True, timeout=seconds)


def running_helpers(game: int) -> list:
    return helper_processes(game, output("ps", "-axww", "-o", "pid=,ppid=,command=", seconds=10).stdout)


def bundle_state(app: Path) -> tuple:
    """APP's files and `codesign --verify --strict --deep`'s verdict, to compare after a run."""
    files = sorted(str(path.relative_to(app)) for path in app.rglob("*"))
    verify = output("codesign", "--verify", "--strict", "--deep", app)
    return files, verify.returncode, verify.stderr.replace(str(app), "APP")


def misplaced_databases(folder: Path, home: Path) -> list:
    """Every CrashReports folder under FOLDER, a case's, that is not the player's."""
    allowed = home / PLAYER_FOLDER / "Data/CrashReports"
    return [str(path) for path in folder.rglob("CrashReports") if path != allowed]


def prepare(case: Case, root: Path, work: Path) -> dict:
    """Set up CASE's player folder under ROOT (and its outside folder under WORK); its overrides."""
    player = root / PLAYER_FOLDER
    player.mkdir(parents=True)
    if case.name == "optout":
        (player / "midas.ini").write_text("[diagnostics]\ncrash_reporting=0\n[display]\nwidth=800\n")
        queued = player / "Data/CrashReports/queued"
        queued.mkdir(parents=True)
        (queued / "old.envelope").write_text("discard on opt-out")
    if case.name == "symlink-cache":
        outside = work / "outside"
        outside.mkdir()
        (outside / "keep").write_text("never delete")
        (player / "Data").mkdir()
        (player / "Data/CrashReports").symlink_to(outside, target_is_directory=True)
        (player / "midas.ini").write_text("[diagnostics]\ncrash_reporting=0\n")
    return {"GE_CRASH_REPORTING": "0"} if case.name == "override-off" else {}


def run(exe: Path, args: tuple, env: dict, log: Path) -> tuple:
    """Run the game at EXE with ARGS and ENV, its output in LOG; its exit status and the helper
    processes seen while it ran, with the Dock types lsappinfo gave them, and the game's pid."""
    refused = dsn_problems(env)
    if refused:
        raise RuntimeError(f"refusing to run the game: {refused[0]}")
    seen = {}
    with log.open("ab") as stream:
        game = subprocess.Popen([str(exe), *args], env=env, cwd=log.parent, stdout=stream, stderr=stream)
        deadline = time.monotonic() + RUN_SECONDS
        while game.poll() is None and time.monotonic() < deadline:
            for pid in running_helpers(game.pid):
                seen.setdefault(pid, set()).update(macos_platform_cases.listed_types([pid]))
            time.sleep(0.01)
        if game.poll() is None:
            game.kill()
            game.wait(timeout=10)
            raise RuntimeError(f"{exe} {' '.join(args)} ran past {RUN_SECONDS} s (log: {log})")
    return game.returncode, {pid: sorted(types) for pid, types in seen.items()}, game.pid


def wait_uploads(server, count: int) -> None:
    deadline = time.monotonic() + UPLOAD_SECONDS
    while len(server.envelopes) < count and time.monotonic() < deadline:
        time.sleep(0.05)


def wait_helpers_gone(games: list) -> list:
    deadline = time.monotonic() + HELPER_GRACE_SECONDS
    while (left := [pid for game in games for pid in running_helpers(game)]) and time.monotonic() < deadline:
        time.sleep(0.05)
    return left


def run_case(case: Case, mount: Path, work: Path, server) -> dict:
    """Run CASE; its result. Raises AssertionError naming what failed."""
    folder = work / case.name
    home = folder / "home of a player"
    app = mount / BUNDLE
    if not case.from_image:
        app = folder / "a folder" / BUNDLE
        app.parent.mkdir(parents=True)
        subprocess.run(["ditto", str(mount / BUNDLE), str(app)], check=True, timeout=120)
        if case.name == "missing-sdk":
            (app / "Contents/Frameworks/libsentry.dylib").unlink()
    overrides = prepare(case, home, work)
    exe = app / EXECUTABLE
    env = case_environment(os.environ, server.server_port, home) | overrides
    log = folder / "game.log"
    before_state = bundle_state(app)
    before = len(server.envelopes)
    started = time.monotonic()
    code, helpers, game = run(exe, case.args, env, log)
    games = [game]
    if case.name == "offline-retry":
        time.sleep(2)
        assert len(server.envelopes) == before, (case.name, "uploaded while the receiver refused")
        server.reject_uploads = False
        retry, more, again = run(exe, CHECK, env, log)
        assert retry == 0, (case.name, "the retry run's exit", retry)
        helpers |= more
        games.append(again)
    wait_uploads(server, before + int(case.uploads))
    seconds = round(time.monotonic() - started, 2)
    text = log.read_text(encoding="utf-8", errors="replace")
    uploads = len(server.envelopes) - before
    assert uploads == int(case.uploads), (case.name, "uploads", uploads, code, text[-2000:])
    assert (code == 0) == case.exits_zero, (case.name, "exit", code, text[-2000:])
    if case.active is not None:
        line = f"active={int(case.active)}"
        assert "ge: crash reporting preference=" in text and line in text, (case.name, line, text[-2000:])
    player = home / PLAYER_FOLDER
    if case.name == "toggle-off":
        assert "crash_reporting=0" in (player / "midas.ini").read_text().replace(" ", ""), case.name
    if case.name == "optout":
        assert not list((player / "Data/CrashReports").rglob("*.envelope")), (case.name, "a queued envelope survived")
    if case.name == "symlink-cache":
        assert (work / "outside/keep").read_text() == "never delete", (case.name, "the outside file")
    if case.uploads:
        assert (player / "Data/CrashReports/installation_id").is_file(), (case.name, "no queue in the player's folder")
    assert not misplaced_databases(folder, home), (case.name, misplaced_databases(folder, home))
    assert bundle_state(app) == before_state, (case.name, "the bundle changed")
    left = wait_helpers_gone(games)
    assert not left, (case.name, "sentry-crash left running", left)
    docked = {pid: types for pid, types in helpers.items() if "Foreground" in types}
    assert not docked, (case.name, "the helper was a Dock app", docked)
    return dict(case=case.name, exit_code=code, uploads=uploads, seconds=seconds,
                helpers_seen=len(helpers), helper_types=sorted({t for types in helpers.values() for t in types}))


def check(image: Path, build: Path, output_folder: Path) -> dict:
    """Run the nine cases; their results, also written to OUTPUT_FOLDER/results.json."""
    import package_macos_checks as checks  # noqa: E402
    uuid = dwarf_uuid(output("dwarfdump", "--uuid", build / DSYM_DWARF).stdout)
    server = ThreadingHTTPServer(("127.0.0.1", 0), Receiver)
    server.envelopes, server.reject_uploads = [], False
    refused = dsn_problems(case_environment(os.environ, server.server_port, output_folder))
    if refused:
        server.server_close()
        raise RuntimeError(f"refusing to start: {refused[0]}")
    output_folder.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="run ", dir=output_folder)).resolve()
    threading.Thread(target=server.serve_forever, daemon=True).start()
    home = Path.home()
    traces = checks.home_traces(home, output("defaults", "domains").stdout)
    mount = work / "the image attached"
    mount.mkdir()
    attach = output("hdiutil", "attach", "-nobrowse", "-readonly", "-noautoopen", "-mountpoint", mount, image)
    if attach.returncode != 0:
        raise RuntimeError(f"hdiutil attach: {attach.stderr.strip()}")
    results, events = [], []
    try:
        for case in CASES:
            print(f"test_sentry_macos: {case.name}...", flush=True)
            if case.name == "offline-retry":
                server.reject_uploads = True
            before = len(server.envelopes)
            results.append(run_case(case, mount, work, server))
            events += server.envelopes[before:]
        body = events[0]
        event = envelope_event(body)
        (output_folder / "captured-event.json").write_text(json.dumps(event, indent=2) + "\n")
        plain = gzip.decompress(body) if body[:2] == b"\x1f\x8b" else body
        assert b'"type":"attachment"' not in plain.replace(b" ", b""), "the event carries an attachment"
        assert event["level"] == "fatal" and event["release"].startswith("iron-sights@"), event["release"]
        assert "crash test: 20 now, 30 peak of 100 bytes, 1 refused" in event["extra"].pop("pools"), event["extra"]
        assert event["extra"] == dict(stage=-1, menu=-1, frame=0), event["extra"]
        assert event["tags"]["architecture"] == "aarch64", event["tags"]
        image_entry = game_image(event, uuid)
        for later in events[1:]:
            game_image(envelope_event(later), uuid)
    finally:
        detached = checks.detach(mount)
        server.shutdown()
        with zipfile.ZipFile(output_folder / f"logs-{work.name.replace(' ', '-')}.zip", "w",
                             zipfile.ZIP_DEFLATED) as archive:
            for path in work.rglob("*"):
                if path.is_file() and not path.is_symlink() and BUNDLE not in path.parts and \
                        (path.suffix in (".log", ".ini", ".envelope", ".json") or path.name == "last_crash"):
                    archive.write(path, path.relative_to(work))
        if not detached and work.parent == output_folder.resolve():
            shutil.rmtree(work)
    assert not detached, detached
    added = checks.home_problems(traces, checks.home_traces(home, output("defaults", "domains").stdout))
    assert not added, added
    result = dict(cases=results, event_id=event["event_id"], debug_id=image_entry["debug_id"],
                  bytes=len(body), images=len(event["debug_meta"]["images"]))
    (output_folder / "results.json").write_text(json.dumps(result, indent=2) + "\n")
    return result


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--image", type=Path, required=True)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args(argv)
    if sys.platform != "darwin":
        parser.error("the macOS crash cases run on a Mac")
    result = check(args.image.resolve(strict=True), args.build.resolve(strict=True), args.output.resolve())
    print(json.dumps(result, indent=2))
    print(f"test_sentry_macos: OK ({len(result['cases'])} cases)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
