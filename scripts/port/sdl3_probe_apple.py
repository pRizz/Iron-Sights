"""The Mac and Apple TV commands of sdl3_probe.py (UPS-000, Tasks 3 and 4).

SDL3's release archive is built as macos_build.py and tvos_build.py build SDL2, by their own
configure lines: for the Mac a shared arm64 library at GE_MACOS_DEPLOYMENT_TARGET, for Apple TV a
static arm64 library for each tvOS SDK at GE_TVOS_DEPLOYMENT_TARGET. No patch is applied. The
probes are compiled against them and run:

    python3 scripts/port/sdl3_probe.py mac                  build, then run hidden
    python3 scripts/port/sdl3_probe.py mac --sitting        the owner's sitting: a window opens
    python3 scripts/port/sdl3_probe.py mac --sitting hdr    its brightness step alone (M4)
    python3 scripts/port/sdl3_probe.py tvos                 build both SDKs, run in the simulator
    python3 scripts/port/sdl3_probe.py tvos --gles define   the same, with OpenGL ES compiled in
    python3 scripts/port/sdl3_probe.py tvos --sitting [--device UDID]

SDL3's CMake build leaves OpenGL ES out on tvOS (`--gles cmake`, the release as it is); `--gles
define` adds the two macros its Xcode project's configuration defines there. `--scene` picks the
app's Info.plist: `none` has no scene manifest, `sdl` names SDL3's scene delegate and `own` the
app's own, as the fork's Info.plist does today.

Only a sitting shows anything: the Mac's opens the probe's window, the simulator's opens Xcode's
Device Hub (or the Simulator app), and the Apple TV's installs the probe there, signed as
tvos_sign.py signs the game, and uninstalls it afterwards. The other runs open no window and make
no sound.
"""
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys
import tarfile
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import macos_build  # noqa: E402  (beside this file)
import tvos_build  # noqa: E402
import tvos_device  # noqa: E402
import tvos_sign  # noqa: E402
import tvos_sim  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
PROBE = ROOT / "scripts/port/sdl3_probe"
MAC_SOURCES = ("probe_mac.c", "probe_mac_sitting.c", "probe_mac_window.m")
MAC_FRAMEWORKS = ("Cocoa", "OpenGL", "QuartzCore")
TVOS_SOURCES = ("probe_tvos.m", "probe_tvos_sitting.m")
GLES_DEFINES = "-DSDL_VIDEO_OPENGL_ES=1 -DSDL_VIDEO_OPENGL_ES2=1"
APP_NAME = "SDL3Probe"
# The probe's own identifier, so that it never stands in for the game or its check app. On the
# Apple TV it is signed with the builder's wildcard tvOS profile (tvos_sign.py picks it); without
# one tvos_sign.py says so, and nothing is registered with Apple by this tool.
PROBE_ID = "io.github.prizz.iron-sights.sdl3probe"
SETTINGS_ID = "com.apple.TVSettings"   # launched to send the probe to the background
RUN_SECONDS = 120
LINE_SECONDS = 90
SITTING_SECONDS = 900
SCENES = {"none": None, "sdl": "SDLUIKitSceneDelegate", "own": "ProbeSceneDelegate"}


def unpack(archive: Path, source: Path, version: str) -> None:
    """SDL3's sources from ARCHIVE into SOURCE, fresh."""
    unpacked = source.with_name(source.name + "-unpack")
    shutil.rmtree(unpacked, ignore_errors=True)
    shutil.rmtree(source, ignore_errors=True)
    with tarfile.open(archive) as stream:
        stream.extractall(unpacked, filter="data")
    (unpacked / f"SDL3-{version}").rename(source)
    unpacked.rmdir()


def minimum_os(binary: Path) -> str:
    """The `minos` of BINARY's first build version command (an archive's first member's)."""
    match = re.search(r"^\s*minos (\S+)", macos_build.output_of("otool", "-l", binary), re.MULTILINE)
    return match[1] if match else "?"


def run_kept(command: list, kept: Path, seconds: float, env=None) -> int:
    """Run COMMAND, printing its output as it comes and keeping it in KEPT; ended after SECONDS."""
    kept.parent.mkdir(parents=True, exist_ok=True)
    print("RUN " + " ".join(str(part) for part in command), flush=True)
    process = subprocess.Popen([str(part) for part in command], stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, env=env)

    def copy() -> None:
        with kept.open("w", encoding="utf-8") as log:
            for line in process.stdout:
                print(line, end="", flush=True)
                log.write(line)
                log.flush()

    reader = threading.Thread(target=copy, daemon=True)
    reader.start()
    try:
        status = process.wait(timeout=seconds)
    except subprocess.TimeoutExpired:
        process.kill()
        status = 124
    reader.join(timeout=10)
    if status == 124:
        with kept.open("a", encoding="utf-8") as log:
            log.write(f"probe: note: the run was ended after {seconds:g} s\n")
        print(f"probe: note: the run was ended after {seconds:g} s", flush=True)
    return status


def mac_sdl(work: Path, archive: Path, version: str) -> Path:
    """SDL3 for the Mac under WORK, built by macos_build.py's own configure line; its prefix."""
    source, build, prefix = work / "sdl-source", work / "sdl-build", work / "prefix"
    library = prefix / "lib/libSDL3.0.dylib"
    if not library.exists():
        unpack(archive, source, version)
        macos_build.run(*macos_build.sdl_configure_args(source, build, prefix, macos_build.deployment_target()))
        macos_build.run("cmake", "--build", build)
        macos_build.run("cmake", "--install", build)
    print(f"builder: M1: {library.relative_to(ROOT)} is {macos_build.output_of('lipo', '-archs', library)}, "
          f"minos {minimum_os(library)}, {library.stat().st_size} bytes", flush=True)
    return prefix


def mac(archive: Path, version: str, work: Path, maybe_sitting, missing_names) -> int:
    """Build SDL3 and the Mac probe; run it hidden, with its control, or as the owner's sitting:
    MAYBE_SITTING is None, "all" or "hdr", and each sitting keeps its lines in a file of its own."""
    if sys.platform != "darwin":
        raise SystemExit("the Mac probe is built and run on a Mac")
    prefix = mac_sdl(work, archive, version)
    probe = work / "probe_mac"
    macos_build.run("cc", "-arch", "arm64", "-mmacosx-version-min=" + macos_build.deployment_target(), "-O1", "-g",
                    "-Wall", "-Wextra", "-Werror", "-fobjc-arc", "-I", prefix / "include",
                    *(PROBE / name for name in MAC_SOURCES), prefix / "lib/libSDL3.0.dylib",
                    *(part for name in MAC_FRAMEWORKS for part in ("-framework", name)), "-o", probe)
    missing, listed = missing_names(prefix / "include/SDL3")
    (work / "names_missing.txt").write_text("".join(name + "\n" for name in missing), encoding="utf-8")
    print(f"names: {len(missing)} of {listed} listed names are not declared by the Mac's SDL3 headers")
    if maybe_sitting == "hdr":
        print("the sitting's brightness step: a window opens; its title says what to do", flush=True)
        return run_kept([probe, "sitting", "hdr"], work / "sitting-hdr.txt", SITTING_SECONDS)
    if maybe_sitting:
        print("the sitting: a window opens; its title says what to do, S skips a step", flush=True)
        return run_kept([probe, "sitting"], work / "sitting.txt", SITTING_SECONDS * 2)
    status = run_kept([probe], work / "run.txt", RUN_SECONDS)
    return run_kept([probe, "control"], work / "control.txt", RUN_SECONDS) or status


def tvos_configure_args(source: Path, build: Path, prefix: Path, sdk: str, gles: str) -> list:
    """tvos_build.py's configure line for SDL2, given SDL3's SOURCE; with GLES `define`, the two
    macros that compile SDL3's OpenGL ES code are added to its compiler flags."""
    args = tvos_build.sdl_configure_args(source, build, prefix, sdk, tvos_build.deployment_target())
    if gles != "define":
        return args
    return [arg + " " + GLES_DEFINES if str(arg).startswith(("-DCMAKE_C_FLAGS=", "-DCMAKE_OBJC_FLAGS=")) else arg
            for arg in args]


def tvos_sdl(work: Path, archive: Path, version: str, sdk: str, gles: str) -> Path:
    """Static SDL3 for SDK under WORK, unpatched; its prefix."""
    stem = work / f"{sdk}-{gles}"
    source, build, prefix = Path(f"{stem}-source"), Path(f"{stem}-build"), stem
    library = prefix / "lib/libSDL3.a"
    if not library.exists():
        unpack(archive, source, version)
        macos_build.run(*tvos_configure_args(source, build, prefix, sdk, gles))
        macos_build.run("cmake", "--build", build)
        macos_build.run("cmake", "--install", build)
    cache = (build / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace") if build.exists() else ""
    option = re.search(r"^SDL_OPENGLES:\w+=(\S+)", cache, re.MULTILINE)
    symbols = macos_build.output_of("nm", "-gU", library)
    print(f"builder: T1: {library.relative_to(ROOT)} for {sdk} is {macos_build.output_of('lipo', '-archs', library)}, "
          f"minos {minimum_os(library)}, {library.stat().st_size} bytes; CMake's SDL_OPENGLES is "
          f"{option[1] if option else 'forced off (not in the cache)'}; UIKit_GL_CreateContext is "
          f"{'defined' if '_UIKit_GL_CreateContext' in symbols else 'not defined'}", flush=True)
    return prefix


def private_libraries(prefix: Path) -> list:
    """What a program linking PREFIX's static SDL3 must link too: the frameworks and libraries its
    sdl3.pc names, the library itself left out."""
    text = (prefix / "lib/pkgconfig/sdl3.pc").read_text(encoding="utf-8")
    words = [word for line in re.findall(r"^Libs(?:\.private)?:(.*)$", text, re.MULTILINE) for word in line.split()]
    return [word for word in words if not word.startswith("-L") and word != "-lSDL3"]


def info_plist(sdk: str, bundle_id: str, scene: str) -> dict:
    """The probe app's Info.plist: the game's keys (port/tvos/Info.plist.in), with SCENE's manifest."""
    info = {"CFBundleDevelopmentRegion": "en", "CFBundleExecutable": APP_NAME, "CFBundleIdentifier": bundle_id,
            "CFBundleInfoDictionaryVersion": "6.0", "CFBundleName": "SDL3 probe", "CFBundleDisplayName": "SDL3 probe",
            "CFBundlePackageType": "APPL", "CFBundleShortVersionString": "1.0", "CFBundleVersion": "1",
            "CFBundleSupportedPlatforms": ["AppleTVOS" if sdk == "appletvos" else "AppleTVSimulator"],
            "MinimumOSVersion": tvos_build.deployment_target(), "UIDeviceFamily": [3],
            "UIRequiredDeviceCapabilities": ["arm64"], "UIApplicationSupportsIndirectInputEvents": True}
    if SCENES[scene] is not None:
        info["UIApplicationSceneManifest"] = {
            "UIApplicationSupportsMultipleScenes": False,
            "UISceneConfigurations": {"UIWindowSceneSessionRoleApplication": [
                {"UISceneConfigurationName": "Default", "UISceneDelegateClassName": SCENES[scene]}]}}
    return info


def tvos_app(work: Path, prefix: Path, sdk: str, gles: str, scene: str, maybe_device) -> Path:
    """The probe as an app for SDK under WORK: ad hoc signed for the simulator, and for the Apple TV
    signed as the fork's own app is (tvos_sign.py)."""
    bundle = work / f"app-{sdk}-{gles}-{scene}" / f"{APP_NAME}.app"
    shutil.rmtree(bundle.parent, ignore_errors=True)
    bundle.mkdir(parents=True)
    minimum = ("-mtvos-version-min=" if sdk == "appletvos" else "-mtvos-simulator-version-min=")
    macos_build.run("xcrun", "--sdk", sdk, "clang", "-arch", "arm64", minimum + tvos_build.deployment_target(),
                    "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-DGLES_SILENCE_DEPRECATION=1", "-fobjc-arc",
                    "-I", prefix / "include", *(PROBE / name for name in TVOS_SOURCES), prefix / "lib/libSDL3.a",
                    *private_libraries(prefix), "-Wl,-framework,OpenGLES", "-o", bundle / APP_NAME)
    (bundle / "Info.plist").write_bytes(plistlib.dumps(info_plist(sdk, PROBE_ID, scene)))
    if sdk == "appletvos":
        identity = tvos_sign.device_identity()
        tvos_sign.sign(bundle, identity, tvos_sign.find_profile(PROBE_ID, identity, maybe_device))
    else:
        macos_build.run("codesign", "--force", "--sign", "-", "--timestamp=none", bundle)
    return bundle


def wait_for_line(console: Path, wanted: str, seconds: float) -> bool:
    """Whether CONSOLE comes to hold WANTED within SECONDS."""
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if console.exists() and wanted in console.read_text(encoding="utf-8", errors="replace"):
            return True
        time.sleep(0.5)
    return False


def simulator_launch(udid: str, console: Path, mode: str) -> None:
    console.unlink(missing_ok=True)
    env = dict(os.environ)
    env[tvos_sim.CHILD_PREFIX + "PROBE_MODE"] = mode
    tvos_build.app_simctl("launch", "--terminate-running-process", f"--stdout={console}", f"--stderr={console}",
                          udid, PROBE_ID, env=env)


def simulator_run(bundle: Path, folder: Path, maybe_device) -> int:
    """Install BUNDLE in the tvOS simulator and run it twice: the automated run, sent to the
    background and brought back, and the message box before any window. Consoles and screenshots
    are kept in FOLDER; the app is uninstalled afterwards, after a failure too."""
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    console, box = folder / "console.log", folder / "box.log"
    with tvos_sim.Booted(maybe_device) as udid:
        tvos_build.app_simctl("install", udid, str(bundle))
        try:
            simulator_launch(udid, console, "")
            ready = wait_for_line(console, "ready for the background", LINE_SECONDS)
            tvos_build.app_simctl("io", udid, "screenshot", str(folder / "shot.png"))
            if ready:
                tvos_build.app_simctl("launch", udid, SETTINGS_ID)
                time.sleep(6)
                tvos_build.app_simctl("io", udid, "screenshot", str(folder / "away.png"))
                tvos_build.app_simctl("launch", udid, PROBE_ID)
                wait_for_line(console, "automated part done", LINE_SECONDS)
                tvos_build.app_simctl("io", udid, "screenshot", str(folder / "back.png"))
                tvos_build.app_simctl("terminate", udid, SETTINGS_ID)
            tvos_build.app_simctl("terminate", udid, PROBE_ID)
            simulator_launch(udid, box, "box")
            wait_for_line(box, "probe: T3:", 30)
            time.sleep(2)
            tvos_build.app_simctl("io", udid, "screenshot", str(folder / "box.png"))
            tvos_build.app_simctl("terminate", udid, PROBE_ID)
        finally:
            tvos_build.end_app(udid, PROBE_ID)
    for kept in (console, box):
        text = kept.read_text(encoding="utf-8", errors="replace") if kept.exists() else ""
        print(f"--- {kept.relative_to(ROOT)}\n{text}", end="", flush=True)
    print(f"screenshots: {folder.relative_to(ROOT)}/shot.png, away.png, back.png, box.png", flush=True)
    return 0


def simulator_window() -> None:
    """Open the app that shows simulators and their remote: Device Hub in Xcode 27, Simulator in
    earlier ones. Where neither is found the sitting goes on and says so."""
    developer = Path(macos_build.output_of("xcode-select", "-p"))
    for app in (developer.parent / "Applications/DeviceHub.app", developer / "Applications/Simulator.app"):
        if app.exists():
            macos_build.run("open", app)
            return
    print("the sitting: no Device Hub or Simulator app found in Xcode; open the simulator's window yourself",
          flush=True)


def follow(console: Path, stop: threading.Event) -> None:
    """Print what is written to CONSOLE as it comes, until STOP is set and the rest is printed."""
    position = 0
    while True:
        last = stop.is_set()
        if console.exists():
            with console.open("rb") as stream:
                stream.seek(position)
                data = stream.read()
            position += len(data)
            print(data.decode("utf-8", errors="replace"), end="", flush=True)
        if last:
            return
        time.sleep(0.3)


def followed(console: Path):
    """Start printing CONSOLE as it is written; returns what ends it."""
    console.unlink(missing_ok=True)
    stop = threading.Event()
    reader = threading.Thread(target=follow, args=(console, stop), daemon=True)
    reader.start()

    def end() -> None:
        stop.set()
        reader.join(timeout=10)
    return end


SITTING_NOTE = ("the sitting: each step is written on the television's screen and printed here as it comes; "
                "Control-C ends it")


def simulator_sitting(bundle: Path, folder: Path, maybe_device, minutes: float) -> int:
    """The sitting in the simulator: the window that shows it is opened, which no other command
    here does, and the app is left running for MINUTES, for the owner to work it with that
    window's remote. Its console is printed as it comes and kept, and the app is uninstalled."""
    folder.mkdir(parents=True, exist_ok=True)
    console = folder / "simulator.log"
    with tvos_sim.Booted(maybe_device) as udid:
        tvos_build.app_simctl("install", udid, str(bundle))
        end = followed(console)
        try:
            simulator_window()
            simulator_launch(udid, console, "sitting")
            print(f"{SITTING_NOTE}, or {minutes:g} minutes", flush=True)
            try:
                time.sleep(minutes * 60)
            except KeyboardInterrupt:
                pass
        finally:
            tvos_build.end_app(udid, PROBE_ID)
            end()
    return 0


def device_sitting(bundle: Path, folder: Path, device: str, minutes: float) -> int:
    """The sitting on the Apple TV DEVICE: install the probe, run it MINUTES with its console
    printed as it comes and kept, then uninstall it with its data, after a failure too."""
    folder.mkdir(parents=True, exist_ok=True)
    console = folder / "device.log"
    end = followed(console)
    try:
        tvos_device.install(device, bundle)
        print(f"{SITTING_NOTE}, or {minutes:g} minutes", flush=True)
        tvos_device.launch(device, PROBE_ID, {"PROBE_MODE": "sitting"}, console, minutes * 60)
    except KeyboardInterrupt:
        print("the sitting: ended from the keyboard", flush=True)
    finally:
        end()
        if PROBE_ID in tvos_device.installed(device):
            tvos_device.uninstall(device, PROBE_ID)
        if PROBE_ID in tvos_device.installed(device):
            raise tvos_device.DeviceError(f"{PROBE_ID} is still installed on {device}: uninstall it")
    print("uninstalled; no probe left on the Apple TV", flush=True)
    return 0


def tvos(archive: Path, version: str, work: Path, options) -> int:
    """Build SDL3 for both tvOS SDKs (T1) and the probe app, then run it."""
    if sys.platform != "darwin":
        raise SystemExit("the Apple TV probe is built and run on a Mac")
    prefixes = {sdk: tvos_sdl(work, archive, version, sdk, options.gles) for sdk in tvos_build.SDKS}
    on_tv = tvos_build.is_apple_tv(options.device)
    sdk = "appletvos" if on_tv else "appletvsimulator"
    bundle = tvos_app(work, prefixes[sdk], sdk, options.gles, options.scene, options.device if on_tv else None)
    print(f"app: {bundle.relative_to(ROOT)} ({options.gles} OpenGL ES, scene manifest {options.scene})", flush=True)
    if options.build_only:
        return 0
    sittings = work / "sittings"   # apart from the automated runs' folders, which each run empties
    if on_tv:
        return device_sitting(bundle, sittings, options.device, options.minutes)
    if options.sitting:
        return simulator_sitting(bundle, sittings, options.device, options.minutes)
    return simulator_run(bundle, work / f"run-{options.gles}-{options.scene}", options.device)
