"""End-to-end check of the in-game updater on a real executable (FORK-095, UPD-002 and UPD-003).

    python scripts/port/update_e2e.py --exe build_win/upd-test/IronSights.exe --rom PATH
        [--to-exe EXE --eeprom FILE] [--work DIR] [--mode automatic|notify|both] [--slow SECONDS] [--shots N] [--keep]

EXE must be a GE_UPDATE_TEST build (`-DGE_UPDATE_TEST=ON`), which takes its
release address and build number from the environment. Each case lays EXE out
as an installed windows-x86-zip package of build 100 in WORK/MODE/install,
writes a release of build 200 (the same executable plus a marker file) to
WORK/MODE/release, serves it on 127.0.0.1, and launches the install once with
`[updates] mode=MODE`.

automatic: the game must find the release while the legal screen holds,
download and unpack it, swap its files while it runs, restart itself, and the
new process must reach the legal screen and confirm the install. notify: the
game must find the release in the background and install nothing.

Each case then checks the files, the player data and Data/Updates/log.txt. A
real window opens for a few seconds; sound is off. --slow spreads the package
over SECONDS, so the legal screen's indicator stays up, and --shots N keeps a
screenshot of every Nth frame (shot_*.bmp in the install folder; keep them with
--keep). GE_WINDOW_HIDDEN=1 in the environment hides the window.

--to-exe is the executable of build 200 when it is another game than EXE, also
a GE_UPDATE_TEST build: the published game updating itself to a new one. It is
how the step from SDL2 to SDL3 was checked (FORK-150). Then the old game's SDL
DLL must be gone if the new one brings another, and --eeprom FILE, an old save,
must have been read into midas.sav and kept as it was (test_save_widths.sh
makes one with twelve missions done: MIDAS_SAVE_WIDTHS_KEEP).

Windows only for now (the zip flavors, by EXE's width). WORK defaults to
build_win/update-e2e and is deleted on success unless --keep.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_identity  # noqa: E402
import update_fixture  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
TAG = "build-200.1-0123456789ab"
SDL_DLLS = ("SDL3.dll", "SDL2.dll")


def flavor_of(exe):
    """The zip flavor of EXE's width, by its PE header."""
    data = exe.read_bytes()
    machine = data[int.from_bytes(data[0x3c:0x40], "little") + 4:][:2]
    return "windows-x64-zip" if machine == b"\x64\x86" else "windows-x86-zip"


def sdl_of(exe):
    return next(name for name in SDL_DLLS if (exe.parent / name).is_file())


def package_files(exe, extra):
    """The package's files: EXE and the SDL DLL beside it, package.txt, extra, SHA256SUMS.txt."""
    sdl = sdl_of(exe)
    files = {"IronSights.exe": exe.read_bytes(), sdl: (exe.parent / sdl).read_bytes(),
             "Data/shaders_base.txt": (ROOT / "tools/shaders_base.txt").read_bytes(),
             package_identity.NAME: package_identity.text(flavor_of(exe))}
    files.update(extra)
    files[package_identity.SUMS] = package_identity.sums(files).encode()
    return files


def lay_out(work, exe, to_exe, eeprom, rom, mode):
    install, release = work / "install", work / "release"
    for name, data in package_files(exe, {}).items():
        update_fixture.write(install / name, data)
    update_fixture.write(install / "midas.ini", (f"[display]\nfullscreen=windowed\n[data]\nrom={rom}\n"
                                                 f"[updates]\nmode={mode}\n").encode())
    # The game rewrites eeprom.bin itself; a file it never touches stands for player data.
    update_fixture.write(install / "Data/Saves/updater-check.txt", b"player data")
    if eeprom is not None:
        update_fixture.write(install / "Data/Saves/eeprom.bin", eeprom.read_bytes())
    package = update_fixture.zip_bytes(package_files(to_exe, {"new-only.txt": b"from build 200"}))
    name, sums, _ = package_identity.FLAVORS[flavor_of(exe)]
    update_fixture.write(release / name, package)
    update_fixture.write(release / sums, f"{hashlib.sha256(package).hexdigest()}  {name}\n".encode())
    return install, release


def serve(release, slow, maybe_requests=None, maybe_before=None, info_name="build-info.json"):
    """Serves RELEASE so that DOWNLOADS/latest/download/X and DOWNLOADS/download/TAG/X are its files.

    With slow, the package goes out in pieces over that many seconds. The path of each request
    answered is added to the list MAYBE_REQUESTS, when one is given, and MAYBE_BEFORE, when given, is
    called before each answer."""
    import functools
    import http.server

    class Handler(http.server.SimpleHTTPRequestHandler):
        def translate_path(self, path):
            return str(release / Path(path.split("?")[0]).name)

        def do_GET(self):
            if maybe_before is not None:
                maybe_before()
            super().do_GET()

        def copyfile(self, source, outputfile):
            if not slow or not self.path.endswith(".zip"):
                return super().copyfile(source, outputfile)
            data = source.read()
            pieces = 40
            step = max(1, len(data) // pieces)
            for at in range(0, len(data), step):
                outputfile.write(data[at:at + step])
                outputfile.flush()
                time.sleep(slow / pieces)

        def log_request(self, *args):
            if maybe_requests is not None:
                maybe_requests.append(self.path)

        def log_message(self, *args):
            pass

    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Handler, directory=str(release)))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    downloads = f"http://127.0.0.1:{server.server_address[1]}/releases"
    info = dict(schema=1, build_number=200, ci=True, dirty=False, release_url=f"{downloads}/tag/{TAG}")
    update_fixture.write(release / info_name, (json.dumps(info) + "\n").encode())
    return server, downloads


def wait_for(condition, seconds):
    deadline = time.time() + seconds
    while time.time() < deadline:
        if condition():
            return True
        time.sleep(0.5)
    return condition()


def running(exe):
    """True while a process runs EXE (the restarted one is not our child)."""
    listing = subprocess.run(["powershell", "-NoProfile", "-Command",
                              "Get-Process IronSights -ErrorAction SilentlyContinue | ForEach-Object Path"],
                             capture_output=True, text=True).stdout
    return str(exe).lower() in listing.lower()


def state_of(install):
    path = install / "Data/Updates/state.txt"
    return path.read_text(encoding="utf-8") if path.is_file() else ""


def automatic_results(install, log):
    updates = install / "Data/Updates"
    state = state_of(install)
    return {
        "the launch's run started on the first frame": "looking for a build to install at launch" in log,
        "the new build's marker file is in place": (install / "new-only.txt").is_file(),
        "the old executable is gone after confirmation": not (install / "IronSights.exe.old").exists(),
        "the journal was confirmed and removed": not (updates / "journal.txt").exists(),
        "the staging folder is gone": not (updates / TAG).exists(),
        "the state records the install": f"installed: {TAG}" in state and "outcome=4" in state,
        "player data is untouched": (install / "Data/Saves/updater-check.txt").read_bytes() == b"player data",
        "midas.ini still asks for automatic updates": "mode=automatic" in (install / "midas.ini").read_text(),
        "the update log shows the install": f"installed (installed: {TAG})" in log,
        "the update log shows the restart": "restarted into the installed build" in log,
        "the new process counted its first start": "start 1 of build 200 after its install" in log,
        "the new process confirmed at the legal screen": "build 200 reached the legal screen" in log,
    }


def other_game_results(install, exe, to_exe, eeprom):
    """What an update to another game must also have done: the SDL library and the save."""
    old, new = sdl_of(exe), sdl_of(to_exe)
    results = {
        f"the installed game is the new one, with {new}": (install / "IronSights.exe").read_bytes() == to_exe.read_bytes()
                                                          and (install / new).is_file(),
        f"{old} is gone": old == new or not list(install.glob(old + "*")),
    }
    if eeprom is not None:
        save = install / "Data/Saves/midas.sav"
        text = save.read_text(encoding="utf-8") if save.is_file() else ""
        folder = text.partition("[folder1]")[2].partition("[folder")[0]
        results["eeprom.bin is kept as it was"] = (install / "Data/Saves/eeprom.bin").read_bytes() == eeprom.read_bytes()
        results["midas.sav has folder 1's missions"] = ".agent=" in folder
        print(folder)
    return results


def notify_results(install, log):
    state = state_of(install)
    return {
        "the launch's check started on the first frame": "checking for a newer build at launch" in log,
        "the check found build 200": "available (a newer build is available: 200)" in log,
        "the state names the new build and its tag": "newest=200" in state and f"newest_tag={TAG}" in state
                                                     and "outcome=5" in state,
        "nothing was installed": not (install / "new-only.txt").exists()
                                 and not (install / "Data/Updates/journal.txt").exists(),
        "the game did not restart": "restart" not in log,
        "player data is untouched": (install / "Data/Saves/updater-check.txt").read_bytes() == b"player data",
    }


def run_case(work, exe_source, to_exe, eeprom, rom, mode, slow, shots):
    install, release = lay_out(work, exe_source, to_exe, eeprom, rom, mode)
    server, downloads = serve(release, slow, info_name=package_identity.FLAVORS[flavor_of(exe_source)][2])
    env = dict(os.environ, GE_UPDATE_TEST_DOWNLOADS=downloads, GE_UPDATE_TEST_BUILD="100", GE_UPDATE_TEST_CI="1",
               SDL_AUDIODRIVER="dummy", GE_WINDOW="640x480",
               # 900 frames, plus room for a slowed download (frames count retraces, 120 a second)
               GE_FRAMES=str(900 + int(slow * 240)))
    env.pop("GE_NOUPDATE", None)
    if shots:
        env["GE_SHOT"] = str(shots)
    exe = install / "IronSights.exe"
    first = subprocess.run([str(exe)], cwd=install, env=env, timeout=240)
    print(f"{mode}: first process exited {first.returncode}")
    if mode == "automatic":
        wait_for(lambda: running(exe), 10)
        wait_for(lambda: not running(exe), 240)
    server.shutdown()
    log_file = install / "Data/Updates/log.txt"
    log = log_file.read_text(encoding="utf-8", errors="replace") if log_file.is_file() else ""
    print(log, end="")
    results = (automatic_results if mode == "automatic" else notify_results)(install, log)
    if mode == "automatic" and to_exe != exe_source:
        results.update(other_game_results(install, exe_source, to_exe, eeprom))
    for name, ok in results.items():
        print(f"{'PASS' if ok else 'FAIL'} {mode}: {name}")
    return all(results.values())


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--to-exe", type=Path)
    parser.add_argument("--eeprom", type=Path)
    parser.add_argument("--rom", type=Path, required=True)
    parser.add_argument("--work", type=Path, default=ROOT / "build_win/update-e2e")
    parser.add_argument("--mode", choices=("automatic", "notify", "both"), default="both")
    parser.add_argument("--slow", type=float, default=0.0)
    parser.add_argument("--shots", type=int, default=0)
    parser.add_argument("--keep", action="store_true")
    args = parser.parse_args()
    args.work = args.work.resolve()  # the game restarts by the path it was started with
    if args.work.exists():
        shutil.rmtree(args.work)
    modes = ("automatic", "notify") if args.mode == "both" else (args.mode,)
    to_exe = (args.to_exe or args.exe).resolve()
    ok = all([run_case(args.work / mode, args.exe.resolve(), to_exe, args.eeprom, args.rom.resolve(), mode, args.slow, args.shots)
              for mode in modes])
    if not ok or args.keep:
        print(f"kept {args.work}")
    else:
        shutil.rmtree(args.work)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
