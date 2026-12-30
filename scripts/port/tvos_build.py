"""Build what the tvOS app needs: SDL3 for tvOS with the Menu patch, the app, and a run of it.

The builder's guide is scripts/port/tvos.md (TV-005); this docstring is the commands' reference.

TV-002 (scripts/port/apple_tv_tv_002.md, Task 1); SDL3 since FORK-148's UPS-004: macos_build.py's pin (the
same archive and SHA-256), built static for arm64 at cmake/tvos.cmake's deployment target. SDL3's CMake
leaves its OpenGL ES code out on tvOS, so GLES_DEFINES goes on the compiler's line (UPS-000's T6; look again
with each SDL3 update). scripts/port/tvos/sdl3-menu.patch, applied whole or the build stops, lets the
remote's Menu reach UIKit when the game allows the Home screen (TV-003 Task 6); tvos/sdl2-scene.patch is
unused and leaves at the landing. Source paths are mapped to relative ones, naming no tree or home.

    python3 scripts/port/tvos_build.py sdl --sdk appletvsimulator [--work build/tvos/deps]

The prefix, WORK/<sdk>, holds SDL3's headers, library and tvos-sdl.json, the inputs' record; a matching one is reused.

Task 7 makes the app from a video tree and runs it in the simulator:
    python3 scripts/port/tvos_build.py app --sdk appletvsimulator [--tree ...] [--bundle-id ID]
    python3 scripts/port/tvos_build.py run --rom ROM [--seconds 90] [--app build/tvos/app/IronSights.app]

`app` writes IronSights.app (--output): the game, the files the build writes beside it, the asset
catalog compiled by actool and the tree's Info.plist, signed ad hoc, its identifier --bundle-id,
else GE_TVOS_BUNDLE_ID, else the tree's (decision 3); it refuses a ROM-sized file or a ROM's
SHA-1. `run` boots the simulator if it is off, installs a copy staged under build/tvos/stage with
the ROM at Data/rom.z64 (TV-003 Task 2), launches it with crash reports sent nowhere, keeps its
console and screenshots in build/tvos/run, uninstalls it and the staged copy (after a failure
too), fails if a ROM-sized file is left in the simulator, and shuts down one it booted.

TV-003 Task 4 checks that the store keeps a player's files when tvOS empties the app's caches:
    python3 scripts/port/tvos_build.py check-storage --rom ROM [--app ...] [--device ...]
It writes Data/Saves/storage-check.txt into the app's root, runs the game 600 frames (it exits,
flushing the store), deletes Library/Caches, runs it again, and prints `OK: restored N files` when
the marker came back. With an Apple TV's UDID as --device (TV-004 Task 5) the check app runs there,
with a purge at start and one on returning from the background (tvos_device_storage.py).

TV-004 Task 1 signs for the owner's Apple TV (scripts/port/apple_tv_tv_004.md):
    python3 scripts/port/tvos_build.py profile --device UDID [--check] [--bundle-id ID]
    python3 scripts/port/tvos_build.py app --sdk appletvos [--check] [--device UDID]
`profile` builds scripts/port/tvos/profile/Profile.xcodeproj with -allowProvisioningUpdates, so
Xcode registers the device and makes a tvOS profile with its account (decision 1). `app --sdk
appletvos` makes build/tvos/app-device (with --check, the check app ...iron-sights.check in
build/tvos/app-check: decision 2) from build/tvos/video-device, signed by tvos_sign.py with the
keychain's Apple Development identity and the profile that names the app, lists the device and is
current; a staged copy is signed again after the ROM goes in.

TV-004 Task 2 installs and runs on the Apple TV through tvos_device.py (`xcrun devicectl`):
    python3 scripts/port/tvos_build.py install --rom ROM --device UDID [--app build/tvos/app-device/...]
    python3 scripts/port/tvos_build.py device-run --rom ROM --device UDID [--seconds 60] [--env K=V ...]
        [--fetch NAME ...] [--push FILE ...] [--app build/tvos/app-check/IronSights.app]
`install` puts the owner's app with the ROM over any earlier copy, whose saves stay; no tool
uninstalls it (decision 2). The rest take the check app only, installed for the command and then
uninstalled with its data, after a failure too (check_app); its log (GE_TVOS_LOG) and console go to
build/tvos/device-run. `device-run` pushes each --push file into the game's root, launches it with
the variables, screenshots it after --seconds and fetches each --fetch file. Task 6:
    python3 scripts/port/tvos_build.py device-bench --rom ROM --device UDID [--lowres 0|1080] [--ini K=V ...]
    python3 scripts/port/tvos_build.py device-smoke --rom ROM --device UDID [--ini K=V ...]
measure frame time and play the 20 missions there (tvos_device_bench.py).
"""
import argparse
import contextlib
import hashlib
import json
import os
from pathlib import Path
import plistlib
import re
import shutil
import signal
import subprocess
import sys
import tarfile
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
from linux_build import download  # noqa: E402  (beside this file)
from macos_build import AVAILABILITY, SDL_SHA256, SDL_URL, SDL_VERSION, prefix_map, run  # noqa: E402,F401
from rom_leak import ROM_BYTES, rom_hashes, rom_sized_files  # noqa: E402,F401
import rom_leak  # noqa: E402
import tvos_device  # noqa: E402
import tvos_device_bench  # noqa: E402
import tvos_device_storage  # noqa: E402
import tvos_sign  # noqa: E402
import tvos_sim  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
TOOLCHAIN = ROOT / "cmake/tvos.cmake"
MENU_PATCH = Path(__file__).resolve().parent / "tvos/sdl3-menu.patch"
SDKS = ("appletvsimulator", "appletvos")
LIBRARIES = ("libSDL3.a",)   # SDL3/SDL_main.h supplies the entry point; there is no libSDL3main
# SDL3's Xcode configuration defines these for tvOS and its CMake build does not: no GL context without them.
GLES_DEFINES = "-DSDL_VIDEO_OPENGL_ES=1 -DSDL_VIDEO_OPENGL_ES2=1"
RECORD = "tvos-sdl.json"
# The macOS build's copy of the same archive, used when it is already here.
MAC_ARCHIVE = ROOT / "build/mac/deps/downloads/sdl.tar.gz"
# The app (Task 7): what the build writes beside the game, as package_linux.py ships it.
BUNDLE_FILES = ("IronSights", "gamecontrollerdb.txt", "gamecontrollerdefault.txt", "midas_ini_help.txt",
                "Data/shaders_base.txt")
ASSETS = ROOT / "port/tvos/Assets.xcassets"
APP_ICON = "App Icon & Top Shelf Image"
BUILD_INFO = "generated/build-info.json"   # written by every build (scripts/port/build_info.py)
BUNDLE_ID_VARIABLE = "GE_TVOS_BUNDLE_ID"
RUN = ROOT / "build/tvos/run"
# TV-003 Task 2: the copy of the app that carries the ROM for one install, removed after it.
STAGE = ROOT / "build/tvos/stage"
STAGED_ROM = "Data/rom.z64"
# TV-003 Task 4: the storage check's marker, a file in the store's set that the game never writes.
CACHES_ROOT = tvos_device.CACHES_ROOT
MARKER = "Data/Saves/storage-check.txt"
MARKER_TEXT = "TV-003 storage check: this file must come back after Library/Caches is emptied.\n"
# The game ends itself after this many paced frames, about 10 s, and its exit flushes the store.
CHECK_FRAMES = 600
CHECK_LAUNCH_SECONDS = 300
RESTORED_LINE = re.compile(r"ge: store: restored (\d+), pushed \d+, \d+ bytes")
# A loopback address that refuses, so an automated run sends no crash report.
SENTRY_OFF = "http://key@127.0.0.1:9/1"
# The simulator draws an app in software at 3840 x 2160, a title frame in about 0.1 to 0.5 s, so at
# 90 s the title stage shows the Rareware logo; at 60 s it was between screens (TV-002 Task 7).
RUN_SECONDS = 90
# After the game is terminated, the Home screen is back within this (measured: TV-002 Task 7).
HOME_SECONDS = 5
UNINSTALL_SECONDS = 30
# TV-004 Task 1: the app for the owner's Apple TV, and the check app (tvos_sign.py).
DEVICE_TREE = ROOT / "build/tvos/video-device"
DEVICE_APP = ROOT / "build/tvos/app-device"
CHECK_APP = ROOT / "build/tvos/app-check"
# TV-004 Task 2: a device run's console, log, screenshot and fetched files.
DEVICE_RUN = ROOT / "build/tvos/device-run"   # not build/tvos/device, TV-001's headless tree
DEVICE_LOG = "device.log"   # GE_TVOS_LOG: in the app's Library/Caches, opened before the root
DEVICE_ENV = {"GE_TVOS_LOG": DEVICE_LOG, "GE_SENTRY_DSN": SENTRY_OFF}
DEVICE_RUN_SECONDS = 60
UNINSTALL_SETTLE_SECONDS = 30
TARGET_LINE = re.compile(r"^set\(GE_TVOS_DEPLOYMENT_TARGET ([0-9]+(?:\.[0-9]+)*)\)$", re.MULTILINE)



def deployment_target(toolchain: Path = TOOLCHAIN) -> str:
    """The tvOS version the toolchain file builds for; raises when it names none."""
    match = TARGET_LINE.search(toolchain.read_text(encoding="utf-8"))
    if match is None:
        raise ValueError(f"{toolchain} has no set(GE_TVOS_DEPLOYMENT_TARGET ...) line")
    return match[1]


def sdl_prefix(work: Path, sdk: str) -> Path:
    """Where SDK's SDL3 is installed under WORK."""
    return work / sdk


def sdl_configure_args(source: Path, build: Path, prefix: Path, sdk: str, target: str) -> list:
    """The argument list that configures SDL3, with OpenGL ES, as a static arm64 library for SDK at TARGET."""
    if sdk not in SDKS:
        raise ValueError(f"unknown tvOS SDK {sdk!r}: use one of {', '.join(SDKS)}")
    flag = prefix_map(source) + " " + AVAILABILITY + " " + GLES_DEFINES
    return ["cmake", "-S", source, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
            "-DCMAKE_SYSTEM_NAME=tvOS", "-DCMAKE_OSX_SYSROOT=" + sdk,
            "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=" + target,
            "-DCMAKE_C_FLAGS=" + flag, "-DCMAKE_OBJC_FLAGS=" + flag,
            "-DSDL_STATIC=ON", "-DSDL_SHARED=OFF", "-DSDL_TESTS=OFF", "-DSDL_TEST_LIBRARY=OFF", "-DSDL_EXAMPLES=OFF",
            "-DCMAKE_INSTALL_PREFIX=" + str(prefix)]


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def archive_candidates(work: Path) -> tuple:
    """Where the pinned archive may already be: this tool's download, then the macOS build's."""
    return (work / "downloads/sdl.tar.gz", MAC_ARCHIVE)


def archive(work: Path) -> Path:
    """The pinned SDL3 archive, reused when present with its hash, else downloaded."""
    for path in archive_candidates(work):
        if path.exists() and sha256(path) == SDL_SHA256:
            return path
    return download(SDL_URL, SDL_SHA256, archive_candidates(work)[0])


def unpack(source_archive: Path, destination: Path) -> None:
    """Unpack the pinned archive into DESTINATION, refusing any other archive before writing."""
    if sha256(source_archive) != SDL_SHA256:
        raise ValueError(f"{source_archive} is not SDL {SDL_VERSION}'s pinned archive")
    unpacked = destination.with_name(destination.name + "-unpack")
    shutil.rmtree(unpacked, ignore_errors=True)
    shutil.rmtree(destination, ignore_errors=True)
    with tarfile.open(source_archive) as stream:
        stream.extractall(unpacked, filter="data")
    (unpacked / f"SDL3-{SDL_VERSION}").rename(destination)
    unpacked.rmdir()


def apply_patch(source: Path, patch: Path = MENU_PATCH) -> None:
    """Apply PATCH to SOURCE, or raise without changing anything when it does not apply whole."""
    for check in (("--dry-run",), ()):
        subprocess.run(["patch", "-p1", "--forward", "--batch", "--no-backup-if-mismatch",
                        *check, "-d", str(source), "-i", str(patch)],
                       check=True, timeout=60)


def record(sdk: str, target: str) -> dict:
    """What a prefix was built from."""
    return {"sdl": SDL_VERSION, "sdl_sha256": SDL_SHA256, "patch_sha256": sha256(MENU_PATCH),
            "defines": GLES_DEFINES, "sdk": sdk, "target": target}


def write_record(prefix: Path, wanted: dict) -> None:
    (prefix / RECORD).write_text(json.dumps(wanted, indent=2, sort_keys=True) + "\n")


def is_current(prefix: Path, wanted: dict) -> bool:
    """Whether PREFIX holds the library, built from WANTED's inputs."""
    path = prefix / RECORD
    if not path.exists() or not all((prefix / "lib" / name).exists() for name in LIBRARIES):
        return False
    return json.loads(path.read_text()) == wanted


def sdl(work: Path, sdk: str) -> Path:
    """Build and install SDK's SDL3 under WORK unless it is current; return its prefix."""
    target = deployment_target()
    prefix, wanted = sdl_prefix(work, sdk), record(sdk, target)
    if is_current(prefix, wanted):
        print(f"SDL3 for {sdk} is current: {prefix}")
        return prefix
    source, build = work / f"{sdk}-source", work / f"{sdk}-build"
    unpack(archive(work), source)
    apply_patch(source)
    shutil.rmtree(build, ignore_errors=True)
    shutil.rmtree(prefix, ignore_errors=True)
    run(*sdl_configure_args(source, build, prefix, sdk, target))
    run("cmake", "--build", build)
    run("cmake", "--install", build)
    write_record(prefix, wanted)
    return prefix


def bundle_files(bundle: Path) -> list:
    """The bundle's files, as sorted paths relative to it, signature excluded."""
    return sorted(path.relative_to(bundle).as_posix() for path in bundle.rglob("*")
                  if path.is_file() and "_CodeSignature" not in path.parts)


def refuse_rom(bundle: Path) -> None:
    """Raise when BUNDLE holds a ROM, or a package rom_leak cannot look inside: an app never carries a ROM."""
    result = rom_leak.scan([bundle], hashes=rom_hashes())
    if result.leaks or result.unopened:
        raise ValueError(f"{'; '.join(result.leaks + result.unopened)}: a ROM's size or hash, or a package "
                         "that cannot be scanned; an app never carries a ROM")


def device_data(udid: str) -> Path:
    """The simulator's own folder for device UDID, where an installed app's bundle is kept."""
    return Path.home() / "Library/Developer/CoreSimulator/Devices" / udid / "data"


@contextlib.contextmanager
def stage(bundle: Path, rom: Path, base: Path = None):
    """Yield a copy of BUNDLE under BASE (STAGE) holding ROM at STAGED_ROM, signed ad hoc, for one
    install; the copy is removed on the way out, after a failure too (the Apple TV plan's decision
    4: the ROM reaches an app only for its builder's own install)."""
    base = base or STAGE
    base.mkdir(parents=True, exist_ok=True)
    for stale in base.glob("app-*"):   # a copy a killed run left, with its ROM
        remove_staged(stale)
    folder = Path(tempfile.mkdtemp(prefix="app-", dir=base))
    try:
        copy = folder / bundle.name
        shutil.copytree(bundle, copy, symlinks=True)
        (copy / STAGED_ROM).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(rom, copy / STAGED_ROM)
        if (copy / "embedded.mobileprovision").exists():   # an app for the Apple TV (TV-004)
            tvos_sign.sign(copy, tvos_sign.device_identity(), copy / "embedded.mobileprovision")
        else:
            run("codesign", "--force", "--sign", "-", "--timestamp=none", copy)
        yield copy
    finally:
        remove_staged(folder)


def remove_staged(folder: Path) -> None:
    """Remove a staged copy, raising when any of it, and so maybe its ROM, is left."""
    shutil.rmtree(folder, ignore_errors=True)
    if folder.exists():
        raise ValueError(f"the staged copy {folder} could not be removed; delete it, it may hold a ROM")


def on_term(signum, frame) -> None:
    """SIGTERM (a `timeout`, a killed terminal) as SystemExit, so the staged copy and the installed
    app are removed on the way out as after any other failure."""
    raise SystemExit(128 + signum)


def build_version(tree: Path):
    """TREE's build number (build_info.py's commit count, About's) for the app's CFBundleVersion, so
    devicectl tells builds apart (tvos_update.py); None without one, as in a shallow clone (0)."""
    path = tree / BUILD_INFO
    number = json.loads(path.read_text(encoding="utf-8")).get("build_number", 0) if path.is_file() else 0
    return str(number) if number > 0 else None


def actool_args(compiled: Path, partial: Path, sdk: str, target: str) -> list:
    """actool's command for the catalog: Assets.car into COMPILED, its Info.plist keys to PARTIAL."""
    return ["xcrun", "actool", "--compile", compiled, "--platform", sdk, "--minimum-deployment-target",
            target, "--target-device", "tv", "--app-icon", APP_ICON, "--output-partial-info-plist",
            partial, "--output-format", "human-readable-text", "--notices", "--warnings", ASSETS]


def app(tree: Path, sdk: str, maybe_bundle_id, output: Path, check: bool = False, maybe_device=None) -> Path:
    """Write OUTPUT/IronSights.app from the video TREE for SDK; return the bundle. CHECK gives it the
    check app's identifier. For the Apple TV it is signed with the builder's Apple Development
    identity and a tvOS profile (listing MAYBE_DEVICE when given); for the simulator, ad hoc."""
    info = plistlib.loads((tree / "tvos/Info.plist").read_bytes())
    bundle = output / "IronSights.app"
    shutil.rmtree(bundle, ignore_errors=True)
    bundle.mkdir(parents=True)
    for name in BUNDLE_FILES:
        (bundle / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(tree / name, bundle / name)
    partial = output / "actool-info.plist"
    run(*actool_args(bundle, partial, sdk, deployment_target()))
    info.update(plistlib.loads(partial.read_bytes()))
    partial.unlink()
    bundle_id = maybe_bundle_id or os.environ.get(BUNDLE_ID_VARIABLE) or info["CFBundleIdentifier"]
    info["CFBundleIdentifier"] = tvos_sign.check_id(bundle_id) if check else bundle_id
    info["CFBundleVersion"] = build_version(tree) or info.get("CFBundleVersion", "1")
    (bundle / "Info.plist").write_bytes(plistlib.dumps(info))
    refuse_rom(bundle)
    if sdk == "appletvos":
        identity = tvos_sign.device_identity()
        tvos_sign.sign(bundle, identity, tvos_sign.find_profile(info["CFBundleIdentifier"], identity, maybe_device))
    else:
        run("codesign", "--force", "--sign", "-", "--timestamp=none", bundle)
    for name in bundle_files(bundle):
        print(f"  {name}")
    return bundle


def app_simctl(*arguments: str, env=None, timeout: float = tvos_sim.SIMCTL_SECONDS) -> str:
    """One `xcrun simctl` step of a run, failing on a non-zero status; returns its output."""
    done = subprocess.run(["xcrun", "simctl", *arguments], env=env, capture_output=True, text=True,
                          timeout=timeout)
    if done.returncode != 0:
        raise tvos_sim.SimulatorError(f"simctl {' '.join(arguments)} failed ({done.returncode}): "
                                      f"{done.stderr.strip()}")
    return done.stdout


def end_app(udid: str, bundle_id: str) -> None:
    """Terminate and uninstall the app while another error is on its way out, and wait for the
    uninstall as wait_uninstalled does: without the wait, the shutdown that follows brought the app
    back at the next boot (TV-003 Task 4, as TV-002 Task 7 found after a run that passed). A failure
    here is printed, so that error stays the one reported."""
    for step in (("terminate", udid, bundle_id), ("uninstall", udid, bundle_id)):
        try:
            app_simctl(*step)
        except tvos_sim.SimulatorError as error:
            print(f"tvos_build: {error}", file=sys.stderr)
    try:
        wait_uninstalled(udid, bundle_id)
    except tvos_sim.SimulatorError as error:
        print(f"tvos_build: {error}", file=sys.stderr)


def wait_uninstalled(udid: str, bundle_id: str, deadline: float = UNINSTALL_SECONDS) -> None:
    """Wait until the simulator has no container for BUNDLE_ID, then UNINSTALL_SETTLE_SECONDS more.
    Measured in TV-002 Task 7: after the app had run, a shutdown straight after `simctl uninstall`
    returned, even once the container was gone, brought the app back at the next boot; 30 s later
    it stayed uninstalled."""
    for _ in range(int(deadline)):
        try:
            app_simctl("get_app_container", udid, bundle_id)
        except tvos_sim.SimulatorError:
            time.sleep(UNINSTALL_SETTLE_SECONDS)
            return
        time.sleep(1)
    raise tvos_sim.SimulatorError(f"{bundle_id} was still installed {deadline:g} s after its uninstall")


def refuse_rom_left(udid: str) -> None:
    """Raise when the simulator's folder for UDID still holds a file of a ROM's size."""
    left = rom_sized_files(device_data(udid))
    if left:
        raise ValueError(f"a file of a ROM's size is left in the simulator: {left[0]}")


@contextlib.contextmanager
def installed(udid: str, staged: Path, bundle_id: str):
    """Install STAGED in UDID for the block; on the way out uninstall it, wait for that, and refuse
    a ROM left in the simulator. After a failure, the install's included (CoreSimulator may finish
    one simctl gave up on), end the app and print any ROM-sized file left, keeping that error the
    one raised."""
    try:
        app_simctl("install", udid, str(staged))
        yield
    except BaseException:
        end_app(udid, bundle_id)
        for path in rom_sized_files(device_data(udid)):
            print(f"tvos_build: a file of a ROM's size is left in the simulator: {path}", file=sys.stderr)
        raise
    app_simctl("uninstall", udid, bundle_id)
    wait_uninstalled(udid, bundle_id)
    refuse_rom_left(udid)


def run_app(bundle: Path, rom: Path, seconds: float, maybe_device, folder: Path = RUN) -> Path:
    """Install a copy of BUNDLE holding ROM in the simulator, run it SECONDS and keep its
    screenshot, then the Home screen's with the app's icon on it; return the first. The game keeps
    its own root, in the app's Library/Caches (TV-003 Task 1), and finds the ROM in its bundle."""
    bundle_id = plistlib.loads((bundle / "Info.plist").read_bytes())["CFBundleIdentifier"]
    folder.mkdir(parents=True, exist_ok=True)
    console, shot, home = folder / "console.log", folder / "shot.png", folder / "home.png"
    env = dict(os.environ)
    env.update({tvos_sim.CHILD_PREFIX + "GE_SENTRY_DSN": SENTRY_OFF})
    with tvos_sim.Booted(maybe_device) as udid, stage(bundle, rom) as staged, installed(udid, staged, bundle_id):
        app_simctl("launch", "--terminate-running-process", f"--stdout={console}", f"--stderr={console}",
                   udid, bundle_id, env=env)
        time.sleep(seconds)
        app_simctl("io", udid, "screenshot", str(shot))
        app_simctl("terminate", udid, bundle_id)
        time.sleep(HOME_SECONDS)
        app_simctl("io", udid, "screenshot", str(home))
    print(f"the console: {console}\nthe screenshot after {seconds:g} s: {shot}\nthe Home screen: {home}")
    return shot


def check_storage(bundle: Path, rom: Path, maybe_device, folder: Path = RUN) -> int:
    """TV-003 Task 4: install a copy of BUNDLE holding ROM, put MARKER in the app's root, run the
    game CHECK_FRAMES frames, empty the app's Library/Caches as tvOS may, run it again, and check
    that the store brought the marker back; return how many files it restored. Each run's console
    is kept in FOLDER; the app is uninstalled after a failure too."""
    bundle_id = plistlib.loads((bundle / "Info.plist").read_bytes())["CFBundleIdentifier"]
    folder.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ)
    env.update({tvos_sim.CHILD_PREFIX + "GE_SENTRY_DSN": SENTRY_OFF,
                tvos_sim.CHILD_PREFIX + "GE_FRAMES": str(CHECK_FRAMES)})
    # A pseudo-terminal carries the game's stderr, where its log goes, with its stdout.
    launch = ("launch", "--console-pty", "--terminate-running-process")
    with tvos_sim.Booted(maybe_device) as udid, stage(bundle, rom) as staged, installed(udid, staged, bundle_id):
        data = Path(app_simctl("get_app_container", udid, bundle_id, "data").strip())
        marker = data / CACHES_ROOT / MARKER
        marker.parent.mkdir(parents=True, exist_ok=True)
        marker.write_text(MARKER_TEXT, encoding="utf-8")
        first = app_simctl(*launch, udid, bundle_id, env=env, timeout=CHECK_LAUNCH_SECONDS)
        (folder / "storage-first.log").write_text(first, encoding="utf-8")
        shutil.rmtree(data / "Library/Caches")
        second = app_simctl(*launch, udid, bundle_id, env=env, timeout=CHECK_LAUNCH_SECONDS)
        (folder / "storage-second.log").write_text(second, encoding="utf-8")
        if not marker.is_file() or marker.read_text(encoding="utf-8") != MARKER_TEXT:
            raise ValueError(f"the marker {MARKER} did not come back after Library/Caches was emptied")
        match = RESTORED_LINE.search(second)
        if match is None or int(match[1]) < 1:
            raise ValueError(f"the second run restored nothing: {match[0] if match else 'no store line'}")
    print(f"OK: restored {match[1]} files")
    return int(match[1])


def bundle_id_of(bundle: Path) -> str:
    """BUNDLE's identifier."""
    return plistlib.loads((bundle / "Info.plist").read_bytes())["CFBundleIdentifier"]


def install(bundle: Path, rom: Path, device: str) -> None:
    """TV-004 Task 2: install the owner's copy of BUNDLE, holding ROM, on the Apple TV DEVICE, over
    any earlier copy, so its saves and settings stay (never uninstalled by a tool: decision 2)."""
    if bundle_id_of(bundle).endswith(tvos_sign.CHECK_SUFFIX):
        raise ValueError(f"{bundle}: `install` puts the owner's app on the Apple TV, not the check app")
    with stage(bundle, rom) as staged:
        tvos_device.install(device, staged)
    left = rom_sized_files(STAGE)
    if left:
        raise ValueError(f"a ROM-sized file is left in the stage: {left[0]}")
    print(f"installed {bundle_id_of(bundle)} on {device}")


APPLE_TV_UDID = re.compile(r"^[0-9A-Fa-f]{8}-[0-9A-Fa-f]{16}$")   # a simulator's is 8-4-4-4-12


def is_apple_tv(name: str) -> bool:
    """Whether NAME is a real Apple TV's UDID rather than a simulator's UDID or name."""
    return bool(APPLE_TV_UDID.match(name or ""))


@contextlib.contextmanager
def check_app(bundle: Path, rom: Path, device: str):
    """TV-004: the check app BUNDLE holding ROM installed on the Apple TV DEVICE for the block,
    which gets its identifier; afterwards, a failure too, it is uninstalled with its data."""
    bundle_id = bundle_id_of(bundle)
    if not bundle_id.endswith(tvos_sign.CHECK_SUFFIX):
        raise ValueError(f"{bundle_id}: device runs use the check app (`app --sdk appletvos --check`)")
    try:
        with stage(bundle, rom) as staged:
            tvos_device.install(device, staged)
        yield bundle_id
    finally:
        tvos_device.remove_check_app(device, bundle_id)


def device_run(bundle: Path, rom: Path, device: str, seconds: float, env: dict, fetch=(),
               folder: Path = DEVICE_RUN, push=()) -> Path:
    """TV-004 Task 2: install the check app BUNDLE holding ROM on the Apple TV DEVICE, launch it with
    ENV (its log in Library/Caches/DEVICE_LOG, crash reports sent nowhere), screenshot it after
    SECONDS, fetch its log and the root's files named in FETCH into FOLDER, and uninstall it with its
    data, after a failure too. PUSH, local files, are copied into the root before launch (a drawn
    case's route, TV-004 Task 4); a run replaying a route (GE_INPUTPLAY) hides the Siri Remote from
    the game, as the simulator's runs do (tvos_sim.CHILD_DEFAULTS), unless ENV says otherwise.
    Returns FOLDER."""
    folder.mkdir(parents=True, exist_ok=True)
    for name in ("console.log", DEVICE_LOG, "shot.png", *(Path(name).name for name in fetch)):
        (folder / name).unlink(missing_ok=True)   # only the run's own files, never the folder
    child = {**DEVICE_ENV, **env}
    if "GE_INPUTPLAY" in env:
        child = {**tvos_sim.CHILD_DEFAULTS, **child}   # else the Siri Remote takes the route's player
    with check_app(bundle, rom, device) as bundle_id:
        for source in push:
            tvos_device.copy_to(device, bundle_id, Path(source), f"{CACHES_ROOT}/{Path(source).name}")
        tvos_device.launch(device, bundle_id, child, folder / "console.log", seconds,
                           before_end=lambda: tvos_device.screenshot(device, folder / "shot.png"))
        tvos_device.copy_from(device, bundle_id, f"Library/Caches/{DEVICE_LOG}", folder / DEVICE_LOG)
        for name in fetch:
            tvos_device.copy_from(device, bundle_id, f"{CACHES_ROOT}/{name}", folder / Path(name).name)
    print(f"the run's files: {folder}\nuninstalled; no check app left")
    return folder


def on_apple_tv(bundle: Path, rom: Path, device: str, work, folder: Path = DEVICE_RUN):
    """TV-004: WORK(bundle_id, FOLDER) with the check app BUNDLE holding ROM installed on the Apple
    TV DEVICE (check_app), its files in FOLDER; returns what WORK returns."""
    folder.mkdir(parents=True, exist_ok=True)
    with check_app(bundle, rom, device) as bundle_id:
        result = work(bundle_id, folder)
    print(f"the files: {folder}\nuninstalled; no check app left")
    return result


def check_storage_device(bundle: Path, rom: Path, device: str, folder: Path = DEVICE_RUN) -> list:
    """TV-004 Task 5: the store's check on the Apple TV (tvos_device_storage.check)."""
    return on_apple_tv(bundle, rom, device, lambda bundle_id, where: tvos_device_storage.check(
        device, bundle_id, where, root=CACHES_ROOT, marker=MARKER, marker_text=MARKER_TEXT, frames=CHECK_FRAMES,
        log=DEVICE_LOG, env=DEVICE_ENV), folder)


def main(argv=None) -> int:
    signal.signal(signal.SIGTERM, on_term)
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = parser.add_subparsers(dest="command", required=True)
    build = sub.add_parser("sdl", help="build SDL3 for a tvOS SDK with the Menu patch")
    build.add_argument("--sdk", choices=SDKS, required=True)
    build.add_argument("--work", type=Path, default=ROOT / "build/tvos/deps")
    make = sub.add_parser("app", help="make IronSights.app from a video tree")
    make.add_argument("--sdk", choices=SDKS, required=True)
    make.add_argument("--tree", type=Path, help="default: build/tvos/video, or video-device for appletvos")
    make.add_argument("--bundle-id")
    make.add_argument("--output", type=Path,
                      help="default: build/tvos/app; app-device or app-check for appletvos")
    make.add_argument("--check", action="store_true", help="the check app's identifier (TV-004)")
    make.add_argument("--device", help="an Apple TV's UDID its profile must list")
    profile = sub.add_parser("profile", help="have Xcode make a tvOS profile for the Apple TV")
    profile.add_argument("--device", required=True, help="the Apple TV's UDID")
    profile.add_argument("--bundle-id", default=None)
    profile.add_argument("--check", action="store_true", help="the check app's profile")
    start = sub.add_parser("run", help="run the app in the tvOS simulator and keep a screenshot")
    start.add_argument("--rom", type=Path, required=True)
    start.add_argument("--seconds", type=float, default=RUN_SECONDS)
    start.add_argument("--app", type=Path, default=ROOT / "build/tvos/app/IronSights.app")
    start.add_argument("--device", help="a simulator's name or UDID (default: the newest Apple TV 4K)")
    storage = sub.add_parser("check-storage", help="check that the saves survive a purge")
    storage.add_argument("--rom", type=Path, required=True)
    storage.add_argument("--app", type=Path, help="default: build/tvos/app, or app-check on an Apple TV")
    storage.add_argument("--device", help="an Apple TV's UDID, or a simulator's name or UDID (default: the "
                                          "newest Apple TV 4K simulator)")
    put = sub.add_parser("install", help="install the owner's app with the ROM on the Apple TV")
    put.add_argument("--rom", type=Path, required=True)
    put.add_argument("--device", required=True, help="the Apple TV's UDID")
    put.add_argument("--app", type=Path, default=DEVICE_APP / "IronSights.app")
    trial = sub.add_parser("device-run", help="run the check app on the Apple TV and fetch its log")
    trial.add_argument("--rom", type=Path, required=True)
    trial.add_argument("--device", required=True, help="the Apple TV's UDID")
    trial.add_argument("--app", type=Path, default=CHECK_APP / "IronSights.app")
    trial.add_argument("--seconds", type=float, default=DEVICE_RUN_SECONDS)
    trial.add_argument("--env", action="append", default=[], metavar="K=V", help="a variable for the game")
    trial.add_argument("--fetch", action="append", default=[], help="a file in the game's root to copy back")
    trial.add_argument("--push", action="append", default=[], type=Path,
                       help="a local file to copy into the game's root before launch")
    for name, what in (("device-bench", "frame time on the Apple TV"), ("device-smoke", "the 20 missions there")):
        tv = sub.add_parser(name, help=what)
        tv.add_argument("--rom", type=Path, required=True)
        tv.add_argument("--device", required=True, help="the Apple TV's UDID")
        tv.add_argument("--app", type=Path, default=CHECK_APP / "IronSights.app")
        tv.add_argument("--lowres", type=int, choices=(0, 1080), default=0, help="device-bench's 3D height")
        tv.add_argument("--repeats", type=int, default=3, help="device-bench's runs of each scenario")
        tv.add_argument("--ini", action="append", default=[], metavar="K=V", help="a [display] line for midas.ini")
    args = parser.parse_args(argv)
    if args.command == "app":
        device = args.sdk == "appletvos"
        tree = args.tree or (DEVICE_TREE if device else ROOT / "build/tvos/video")
        output = args.output or ((CHECK_APP if args.check else DEVICE_APP) if device else ROOT / "build/tvos/app")
        print(app(tree.resolve(), args.sdk, args.bundle_id, output.resolve(), args.check, args.device))
    elif args.command == "profile":
        bundle_id = args.bundle_id or os.environ.get(BUNDLE_ID_VARIABLE) or plistlib.loads(
            (DEVICE_TREE / "tvos/Info.plist").read_bytes())["CFBundleIdentifier"]
        tvos_sign.make_profile(args.device, tvos_sign.check_id(bundle_id) if args.check else bundle_id)
    elif args.command == "run":
        run_app(args.app.resolve(), args.rom.resolve(strict=True), args.seconds, args.device)
    elif args.command == "install":
        install(args.app.resolve(), args.rom.resolve(strict=True), args.device)
    elif args.command == "device-run":
        env = dict(item.split("=", 1) for item in args.env)
        device_run(args.app.resolve(), args.rom.resolve(strict=True), args.device, args.seconds, env, args.fetch,
                   push=[path.resolve(strict=True) for path in args.push])
    elif args.command == "device-bench":
        on_apple_tv(args.app.resolve(), args.rom.resolve(strict=True), args.device, lambda bundle_id, where:
                    tvos_device_bench.bench(args.device, bundle_id, where, args.lowres, args.repeats, env=DEVICE_ENV,
                                            settings=args.ini))
    elif args.command == "device-smoke":
        results = on_apple_tv(args.app.resolve(), args.rom.resolve(strict=True), args.device, lambda bundle_id, where:
                              tvos_device_bench.smoke(args.device, bundle_id, where, DEVICE_ENV, settings=args.ini))
        return 0 if all(passed for _, passed, _ in results) else 1
    elif args.command == "check-storage":
        on_tv = is_apple_tv(args.device)
        bundle = args.app or (CHECK_APP if on_tv else ROOT / "build/tvos/app") / "IronSights.app"
        (check_storage_device if on_tv else check_storage)(bundle.resolve(), args.rom.resolve(strict=True), args.device)
    else:
        print(sdl(args.work.resolve(), args.sdk))
    return 0


if __name__ == "__main__":
    sys.exit(main())
