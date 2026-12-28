"""The game's own updater measured from a translocated copy (FORK-095, UPD-008 Task 1): a test build
opened from a disk image that is marked as a browser's download, which the owner sits at.

    python3 scripts/port/update_translocated_macos.py prepare --build build/mac/update-test --rom "$GE_ROM"
        --identity NAME [--notarize --keychain-profile NAME [--only-image]]
    python3 scripts/port/update_translocated_macos.py start --rom "$GE_ROM" [--seconds 600]
    python3 scripts/port/update_translocated_macos.py start --rom "$GE_ROM" --again [--due]
    python3 scripts/port/update_translocated_macos.py read
    python3 scripts/port/update_translocated_macos.py clean [--all]

prepare makes builds 100 and 200 as update_e2e_macos.py does, a disk image of build 100 and the release
build 200's archive is served from, all under build/mac/update-translocated. Without --notarize it sends
nothing to Apple itself: the signatures carry no timestamp. With it, two things are sent, each signed with a
Developer ID and a timestamp: the image holding build 100, and build 200's app (with --only-image, the
image alone). The test builds are never published. When a send fails, `clean --all` comes before the next
prepare, which makes both apps new and so sends build 200's again.

start runs the app on the image, which the owner has opened in Finder, with `open` and the test build's
switches, in a window that takes input, and serves the release on 127.0.0.1 until --seconds have passed.
start is not silent towards Apple, whatever prepare was given: the image is marked as a download, and start
asks Gatekeeper about its app (spctl --assess) and opens it, so macOS itself may ask Apple about the app.
start --again opens the image's copy once more with the same environment while that feed still serves.
The game looks for a build once in 12 hours, and only then finds the app a move placed, so --due first
makes the next check due in the run's own state, as if the copy were opened the next day.
read prints the game's update log, its state, the system's log about the game since start, and the
gate's rows. clean removes the run's data, the image and the release, and with --all the two apps too.
"""
import argparse
import contextlib
import json
import os
from pathlib import Path
import re
import shutil
import signal
import socket
import subprocess
import sys
import time
from types import SimpleNamespace
from urllib.parse import urlsplit

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)
import notarize_macos  # noqa: E402
import package_macos  # noqa: E402
import package_macos_checks as package  # noqa: E402
import update_e2e  # noqa: E402
import update_e2e_macos as e2e  # noqa: E402
import update_e2e_macos_checks as checks  # noqa: E402
import update_probe_core  # noqa: E402
import update_probe_installed as installed  # noqa: E402
import update_translocated_macos_read as reading  # noqa: E402

Stop = e2e.Stop
DEFAULT_WORK = checks.ROOT / "build/mac/update-translocated"
# Not the game's own volume name, so that the image never stands in for a download of the game.
VOLUME = "Iron Sights Translocated Test"
IMAGE_NAME = "Iron-Sights-translocated-test.dmg"
IMAGE_APP = Path("/Volumes") / VOLUME / package.BUNDLE_NAME
APPS = ("app a", "app b")
# Its own, so that neither this tool nor update_e2e_macos.py empties the other's folder.
MARKER = "made-by-update_translocated_macos.txt"
# Words only a test build's game holds. Without them it ignores the switches, and would move a copy
# into the real Applications folders.
TEST_MARK = b"GE_UPDATE_TEST_APPS"
SERVE_SECONDS, OPEN_SECONDS, POLL_SECONDS = 600, 60, 1


def game_environment(layout: checks.Layout, rom: Path, downloads: str) -> dict:
    """What the game gets from `open`: a hidden run's variables, less those that hide its window, stop its
    input and end it, with one folder a move may use."""
    env = checks.environment({}, layout, rom, downloads, 0, visible=True, by_hand=True)
    del env["GE_FRAMES"]
    env["GE_UPDATE_TEST_APPS"] = str(layout.app.parent)
    return env


def open_args(env: dict, stdout: Path, stderr: Path, app: Path) -> list:
    variables = [argument for name, value in env.items() for argument in ("--env", f"{name}={value}")]
    return ["open", *variables, "--stdout", str(stdout), "--stderr", str(stderr), str(app)]


def has_test_mark(game: Path) -> bool:
    try:
        return TEST_MARK in game.read_bytes()
    except OSError:
        return False


def is_test_game(app: Path) -> bool:
    return has_test_mark(app / checks.PROGRAM)


def work_problem(work: Path) -> str | None:
    return checks.work_problem(work, MARKER)


def start_problem(app: Path, apps: Path, data: Path, rom: Path, work: Path) -> str | None:
    """Why the game may not be started, or None. APPS is the folder a move may use, DATA the data root."""
    if Path(os.path.normpath(app)).parts[:2] != ("/", "Volumes"):
        return f"{app} is not under /Volumes/: open the image in Finder first"
    if any(part.lower() == "applications" for part in Path(os.path.normpath(apps)).parts):
        return f"{apps} is a real Applications folder, or inside one"
    if not Path(os.path.normpath(data)).is_relative_to(work):
        return f"the data root {data} is not inside {work}"
    if not rom.is_file():
        return f"there is no ROM at {rom}"
    return checks.inputs_problem(work, rom, app)


def measured_games(listing: str, work: Path) -> dict:
    """The games this sitting is about, by process number, from `ps -axo pid=,comm=`'s LISTING: never one
    installed in an Applications folder."""
    rows = (line.split(None, 1) for line in listing.splitlines())
    volume = f"{IMAGE_APP.parent}/"
    return {int(row[0]): row[1] for row in rows
            if len(row) == 2 and row[1].endswith(f"/{checks.PROGRAM}")
            and (reading.TRANSLOCATION in row[1] or row[1].startswith(volume) or Path(row[1]).is_relative_to(work))}


def running_games(work: Path) -> dict:
    listing = subprocess.run(["ps", "-axww", "-o", "pid=,comm="], capture_output=True, text=True, check=True,
                             timeout=10).stdout
    return measured_games(listing, work)


@contextlib.contextmanager
def own_volume_name():
    """The packager writes its image with the game's volume name; this one has another."""
    before, package.VOLUME_NAME = package.VOLUME_NAME, VOLUME
    try:
        yield
    finally:
        package.VOLUME_NAME = before


def send_and_image(app_a: Path, app_b: Path, dist: Path, identity, maybe_notarize, only_image: bool) -> Path:
    """The image of APP_A in DIST. With MAYBE_NOTARIZE, APP_B (unless ONLY_IMAGE) and the image go to Apple
    and the image is signed with a timestamp; without it nothing is sent, and the image is not signed."""
    if maybe_notarize is not None and not only_image:
        problems = maybe_notarize(app_b, "app")
        if problems:
            raise Stop("; ".join(problems))
    try:
        with own_volume_name():
            return package_macos.make_image(app_a, dist, identity if maybe_notarize is not None else None,
                                            maybe_notarize)
    except package_macos.NotarizationFailed as failure:
        raise Stop("; ".join(failure.args[0])) from None


def find_identity(wanted: str, notarize: bool):
    """The keychain identity WANTED names: a Developer ID to notarize. The packager's refusals can hold a
    certificate's hash or what was asked for, so they are not repeated."""
    listing = package.output("security", "find-identity", "-v", "-p", "codesigning").stdout
    try:
        return package_macos.resolve_identity(wanted, listing, development=not notarize)
    except ValueError:
        kind = "Developer ID Application" if notarize else "signing"
        raise Stop(f"--identity does not name exactly one {kind} identity in the keychain") from None


def prepare(args) -> None:
    work, build, rom = args.work, args.build.resolve(strict=True), args.rom.resolve(strict=True)
    problem = work_problem(work) or checks.inputs_problem(work, rom, build)
    if problem is None and not has_test_mark(build / package.EXECUTABLE):
        problem = f"{build} is not a test build (GE_UPDATE_TEST): its game would ignore the switches"
    if problem is not None:
        raise Stop(problem)
    if any((work / name).exists() for name in APPS):
        raise Stop(f"{work} holds the apps of an earlier prepare, which cannot be used again, also when only a send"
                   " failed: run `update_translocated_macos.py clean --all`, then prepare again. That makes both apps"
                   " new, and with --notarize (without --only-image) asks Apple to notarize build 200's app again")
    if os.path.ismount(IMAGE_APP.parent):
        raise Stop(f"an image of an earlier run is still attached: hdiutil detach '{IMAGE_APP.parent}'")
    maybe_notarize = None
    if args.notarize:
        credentials = notarize_macos.credential_args(args.keychain_profile, os.environ)
        maybe_notarize = package_macos.notarizer(credentials, args.notary_timeout_minutes)
    identity = find_identity(args.identity, args.notarize)
    work.mkdir(parents=True, exist_ok=True)
    (work / MARKER).write_text("update_translocated_macos.py made this folder.\n")
    run = e2e.Run(SimpleNamespace(build=build), work, identity)
    run.make_apps(timestamp=args.notarize)
    for unused in ("releases", "app b ad hoc"):
        shutil.rmtree(work / unused)
    dist, release = work / "dist", work / "release"
    for folder in (dist, release):
        if folder.exists():
            shutil.rmtree(folder)
        folder.mkdir()
    image = send_and_image(run.app, run.new_app, dist, identity, maybe_notarize, args.only_image)
    image = image.rename(work / IMAGE_NAME)
    # after the send, so that the archive holds the ticket stapled to build 200
    packed = package_macos.make_update_archive(run.new_app, release)
    (release / package.SUMS_NAME).write_text(package_macos.sums_text([packed]))
    package_macos.run(*installed.quarantine_args(image, int(time.time())))
    print(f"prepared: {image}\n{installed.QUARANTINE} of the image: {installed.quarantine_of(image)}")
    sent = "nothing" if not args.notarize else "the image" + ("" if args.only_image else " and build 200's app")
    print(f"sent to Apple: {sent}\nOpen the image in Finder, then run `start`. Do not drag anything.")


def gatekeeper(app: Path) -> str:
    """spctl's verdict on APP without the lines that name the certificate."""
    said = package.output("spctl", "--assess", "--type", "execute", "-vv", app)
    kept = [line for line in (said.stdout + said.stderr).splitlines()
            if line.startswith("source=") or line.endswith((": accepted", ": rejected"))]
    return "; ".join(kept) or f"exit {said.returncode}"


def feed_answers(downloads: str) -> bool:
    at = urlsplit(downloads)
    try:
        with socket.create_connection((at.hostname, at.port), timeout=2):
            return True
    except OSError:
        return False


def launch(env: dict, run: Path, suffix: str) -> None:
    arguments = open_args(env, run / f"game-stdout{suffix}.log", run / f"game-stderr{suffix}.log", IMAGE_APP)
    subprocess.run(arguments, check=True, timeout=OPEN_SECONDS)


def watch(work: Path, record: Path, seconds: int) -> None:
    """Keep the feed up for SECONDS, noting in RECORD each program the measured games ran."""
    deadline, seen = time.monotonic() + seconds, set()
    while time.monotonic() < deadline:
        for number, program in running_games(work).items():
            if program not in seen:
                seen.add(program)
                print(f"seen: process {number} runs {program}", flush=True)
                with record.open("a", encoding="utf-8") as sink:
                    sink.write(f"{program}\n")
        time.sleep(POLL_SECONDS)


def make_check_due(state: Path) -> None:
    if not state.is_file():
        raise Stop(f"{state} is not there: the first start wrote no state")
    text, changed = re.subn(r"(?m)^last_check=\d+$", "last_check=0", state.read_text(encoding="utf-8"))
    if not changed:
        raise Stop(f"{state} holds no last_check line: the next check cannot be made due")
    state.write_text(text, encoding="utf-8")


def start(args) -> None:
    work, rom = args.work, args.rom.resolve()
    layout = checks.Layout(work)
    problem = start_problem(IMAGE_APP, layout.app.parent, layout.data, rom, work) or work_problem(work)
    if problem is None and not is_test_game(IMAGE_APP):
        problem = f"there is no test build at {IMAGE_APP}: open {work / IMAGE_NAME} in Finder first"
    if problem is None and (running := running_games(work)):
        problem = f"a measured game still runs, and `open` would only bring it forward: quit it ({running})"
    if problem is not None:
        raise Stop(problem)
    started = layout.run / "start.json"
    if args.again:
        if not started.is_file():
            raise Stop("there was no `start` to repeat")
        env = json.loads(started.read_text())["env"]
        if not feed_answers(env["GE_UPDATE_TEST_DOWNLOADS"]):
            raise Stop("the first `start` has ended and its feed with it: give it more --seconds")
        if args.due:
            make_check_due(layout.updates / "state.txt")
        (layout.run / "again.txt").write_text(f"{time.time()}\n")
        launch(env, layout.run, "-again")
        print("opened the image's copy again")
        return
    release = work / "release"
    if not (release / package.ARCHIVE_NAME).is_file():
        raise Stop("nothing is prepared: run `prepare` first")
    if layout.run.exists():
        shutil.rmtree(layout.run)
    for folder in (layout.home, layout.data, layout.run / "icon cache", layout.app.parent):
        folder.mkdir(parents=True)
    (layout.data / "midas.ini").write_text(f"{lp64_play_run.WINDOWED_INI}[updates]\nmode=automatic\n")
    server, downloads = update_e2e.serve(release, 0)
    try:
        shutil.copyfile(release / "build-info.json", release / package_macos.BUILD_INFO_NAME)
        env = game_environment(layout, rom, downloads)
        started.write_text(json.dumps({"since": time.time(), "env": env}, indent=2) + "\n")
        print(f"Gatekeeper on the image's app: {gatekeeper(IMAGE_APP)}")
        launch(env, layout.run, "")
        print(f"started {IMAGE_APP}; the feed serves for {args.seconds} s at {downloads}", flush=True)
        watch(work, layout.run / "programs.txt", args.seconds)
    finally:
        server.shutdown()
        server.server_close()
        print("the feed has ended")


def text_of(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def local_time(seconds: float) -> str:
    return time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(seconds))


def read(args) -> None:
    layout = checks.Layout(args.work)
    started = text_of(layout.run / "start.json")
    if not started:
        raise Stop("there is no `start` to read")
    since = json.loads(started)["since"]
    log, state = text_of(layout.updates / "log.txt"), text_of(layout.updates / "state.txt")
    print(f"--- {layout.updates / 'log.txt'}\n{log}--- {layout.updates / 'state.txt'}\n{state}")
    lines = reading.log_lines(log)
    again = text_of(layout.run / "again.txt")
    rows = reading.log_rows(lines, state, text_of(layout.run / "programs.txt").splitlines(),
                            str(layout.app.parent), float(again) if again else None)
    last = f"{int((time.time() - since) // 60) + 2}m"
    execv = next((at for at, text in lines if "starting /" in text), since)
    try:
        tcc = installed.log_shown(last, installed.TCC)
        sandbox = installed.log_shown(last, reading.SANDBOX_PREDICATE, "--info")
    except update_probe_core.ProbeFailed as problem:
        rows.append(reading.Row("system log", reading.UNREAD, str(problem)))
    else:
        print("--- the system's log about the game")
        for entry in reading.about_game(tcc, local_time(since)):
            print(entry)
        for entry in sandbox.splitlines():
            if installed.ENTRY.match(entry) and entry >= local_time(since):
                print(entry)
        rows.append(reading.system_row(tcc, sandbox, local_time(since), local_time(execv)))
    print("--- the rows")
    for row in rows:
        print(f"{row.name}: {row.verdict}\n    {row.evidence}")


def clean_folder(work: Path, everything: bool) -> None:
    """Empty WORK of this tool's files, leaving the two apps unless EVERYTHING."""
    if not work.exists():
        return
    if not (work / MARKER).is_file():
        raise Stop(f"{work} holds no mark of this tool: it is left alone")
    if everything:
        shutil.rmtree(work)
        return
    for child in work.iterdir():
        if child.name in (*APPS, MARKER):
            continue
        if child.is_dir() and not child.is_symlink():
            shutil.rmtree(child)
        else:
            child.unlink()


def clean(args) -> None:
    problem = work_problem(args.work)
    if problem is None and (running := running_games(args.work)):
        problem = f"a measured game still runs: quit it first ({running})"
    if problem is not None:
        raise Stop(problem)
    if os.path.ismount(IMAGE_APP.parent):
        problems = package.detach(IMAGE_APP.parent)
        if problems:
            raise Stop(problems[0])
    clean_folder(args.work, args.all)
    print(f"cleaned {args.work}")


START_HELP = """Open the image's app and serve the release to it. Not silent towards Apple: the image is marked as a
download, and this command asks Gatekeeper about its app (spctl --assess) and opens it, so macOS itself may ask Apple
about the app, also after a prepare without --notarize."""


def parser() -> argparse.ArgumentParser:
    top = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = top.add_subparsers(dest="command", required=True)
    made = {}
    for name, run in (("prepare", prepare), ("start", start), ("read", read), ("clean", clean)):
        made[name] = commands.add_parser(name, description=START_HELP if name == "start" else None)
        made[name].set_defaults(run=run)
        made[name].add_argument("--work", type=Path, default=DEFAULT_WORK)
    for name in ("prepare", "start"):
        made[name].add_argument("--rom", type=Path, required=True)
    made["prepare"].add_argument("--build", type=Path, required=True)
    made["prepare"].add_argument("--identity", required=True, help="a keychain signing identity, by name or SHA-1")
    made["prepare"].add_argument("--notarize", action="store_true", help="send to Apple's notary service")
    made["prepare"].add_argument("--only-image", action="store_true",
                                 help="with --notarize: send the image alone, not build 200's app")
    made["prepare"].add_argument("--keychain-profile", help="the notarytool profile (else MACOS_NOTARY_*)")
    made["prepare"].add_argument("--notary-timeout-minutes", type=int, default=notarize_macos.TIMEOUT_MINUTES)
    made["start"].add_argument("--seconds", type=int, default=SERVE_SECONDS, help="how long the feed serves")
    made["start"].add_argument("--again", action="store_true", help="open the image's copy once more")
    made["start"].add_argument("--due", action="store_true", help="with --again: make the game's next check due")
    made["clean"].add_argument("--all", action="store_true", help="the two prepared apps too")
    return top


def main(argv=None) -> int:
    args = parser().parse_args(argv)
    if sys.platform != "darwin":
        parser().error("the Mac's updater is measured on a Mac")
    if args.command == "start" and args.due and not args.again:
        parser().error("--due needs --again")
    if args.command == "prepare" and args.only_image and not args.notarize:
        parser().error("--only-image needs --notarize")
    args.work = args.work.resolve()
    # A deadline's SIGTERM must still close the feed, as every finally here does.
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(128 + signal.SIGTERM))
    try:
        args.run(args)
    except subprocess.SubprocessError as problem:  # its own words hold the whole command line
        tool = Path(str(problem.cmd[0])).name
        how = "did not end in time" if isinstance(problem, subprocess.TimeoutExpired) else \
            f"failed with status {problem.returncode}"
        print(f"update_translocated_macos: {tool} {how}", file=sys.stderr)
        return 1
    except (Stop, ValueError, OSError, update_probe_core.ProbeFailed) as problem:
        print(f"update_translocated_macos: {problem}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
