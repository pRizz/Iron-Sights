"""Build what the tvOS app needs: SDL2 for tvOS with the scene patch.

TV-002 (scripts/port/apple_tv_tv_002.md, Task 1). SDL2 is macos_build.py's pin (2.32.10, the
same archive and SHA-256; the Apple TV plan's decision 3), built static for arm64 at the
deployment target cmake/tvos.cmake names, for the simulator or the Apple TV. The tvOS 27 SDK
shows a window only in a window scene, and SDL2 2.32.10 gives its window none, so the build
applies scripts/port/tvos/sdl2-scene.patch first, checking that it applies whole. Source paths
are mapped to relative ones, so no file names the tree or the builder's home.

    python3 scripts/port/tvos_build.py sdl --sdk appletvsimulator [--work build/tvos/deps]

The prefix, WORK/<sdk>, holds include/SDL2/, lib/libSDL2.a, lib/libSDL2main.a and
tvos-sdl.json, which records the inputs; a prefix whose record matches is reused.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from linux_build import download  # noqa: E402  (beside this file)
from macos_build import AVAILABILITY, SDL_SHA256, SDL_URL, SDL_VERSION, prefix_map, run  # noqa: E402,F401

ROOT = Path(__file__).resolve().parents[2]
TOOLCHAIN = ROOT / "cmake/tvos.cmake"
SCENE_PATCH = Path(__file__).resolve().parent / "tvos/sdl2-scene.patch"
SDKS = ("appletvsimulator", "appletvos")
LIBRARIES = ("libSDL2.a", "libSDL2main.a")
RECORD = "tvos-sdl.json"
# The macOS build's copy of the same archive, used when it is already here.
MAC_ARCHIVE = ROOT / "build/mac/deps/downloads/sdl.tar.gz"
TARGET_LINE = re.compile(r"^set\(GE_TVOS_DEPLOYMENT_TARGET ([0-9]+(?:\.[0-9]+)*)\)$", re.MULTILINE)


def deployment_target(toolchain: Path = TOOLCHAIN) -> str:
    """The tvOS version the toolchain file builds for; raises when it names none."""
    match = TARGET_LINE.search(toolchain.read_text(encoding="utf-8"))
    if match is None:
        raise ValueError(f"{toolchain} has no set(GE_TVOS_DEPLOYMENT_TARGET ...) line")
    return match[1]


def sdl_prefix(work: Path, sdk: str) -> Path:
    """Where SDK's SDL2 is installed under WORK."""
    return work / sdk


def sdl_configure_args(source: Path, build: Path, prefix: Path, sdk: str, target: str) -> list:
    """The argument list that configures SDL2 as a static arm64 library for SDK at TARGET."""
    if sdk not in SDKS:
        raise ValueError(f"unknown tvOS SDK {sdk!r}: use one of {', '.join(SDKS)}")
    flag = prefix_map(source) + " " + AVAILABILITY
    return ["cmake", "-S", source, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
            "-DCMAKE_SYSTEM_NAME=tvOS", "-DCMAKE_OSX_SYSROOT=" + sdk,
            "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=" + target,
            "-DCMAKE_C_FLAGS=" + flag, "-DCMAKE_OBJC_FLAGS=" + flag,
            "-DSDL_STATIC=ON", "-DSDL_SHARED=OFF", "-DSDL_TESTS=OFF",
            "-DCMAKE_INSTALL_PREFIX=" + str(prefix)]


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def archive_candidates(work: Path) -> tuple:
    """Where the pinned archive may already be: this tool's download, then the macOS build's."""
    return (work / "downloads/sdl.tar.gz", MAC_ARCHIVE)


def archive(work: Path) -> Path:
    """The pinned SDL2 archive, reused when present with its hash, else downloaded."""
    for path in archive_candidates(work):
        if path.exists() and sha256(path) == SDL_SHA256:
            return path
    return download(SDL_URL, SDL_SHA256, archive_candidates(work)[0])


def unpack(source_archive: Path, destination: Path) -> None:
    """Unpack the pinned archive into DESTINATION, refusing any other archive before writing."""
    if sha256(source_archive) != SDL_SHA256:
        raise ValueError(f"{source_archive} is not SDL2 {SDL_VERSION}'s pinned archive")
    unpacked = destination.with_name(destination.name + "-unpack")
    shutil.rmtree(unpacked, ignore_errors=True)
    shutil.rmtree(destination, ignore_errors=True)
    with tarfile.open(source_archive) as stream:
        stream.extractall(unpacked, filter="data")
    (unpacked / f"SDL2-{SDL_VERSION}").rename(destination)
    unpacked.rmdir()


def apply_patch(source: Path, patch: Path = SCENE_PATCH) -> None:
    """Apply PATCH to SOURCE, or raise without changing anything when it does not apply whole."""
    for check in (("--dry-run",), ()):
        subprocess.run(["patch", "-p1", "--forward", "--batch", "--no-backup-if-mismatch",
                        *check, "-d", str(source), "-i", str(patch)],
                       check=True, timeout=60)


def record(sdk: str, target: str) -> dict:
    """What a prefix was built from."""
    return {"sdl": SDL_VERSION, "sdl_sha256": SDL_SHA256, "patch_sha256": sha256(SCENE_PATCH),
            "sdk": sdk, "target": target}


def write_record(prefix: Path, wanted: dict) -> None:
    (prefix / RECORD).write_text(json.dumps(wanted, indent=2, sort_keys=True) + "\n")


def is_current(prefix: Path, wanted: dict) -> bool:
    """Whether PREFIX holds both libraries, built from WANTED's inputs."""
    path = prefix / RECORD
    if not path.exists() or not all((prefix / "lib" / name).exists() for name in LIBRARIES):
        return False
    return json.loads(path.read_text()) == wanted


def sdl(work: Path, sdk: str) -> Path:
    """Build and install SDK's SDL2 under WORK unless it is current; return its prefix."""
    target = deployment_target()
    prefix, wanted = sdl_prefix(work, sdk), record(sdk, target)
    if is_current(prefix, wanted):
        print(f"SDL2 for {sdk} is current: {prefix}")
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


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = parser.add_subparsers(dest="command", required=True)
    build = sub.add_parser("sdl", help="build SDL2 for a tvOS SDK with the scene patch")
    build.add_argument("--sdk", choices=SDKS, required=True)
    build.add_argument("--work", type=Path, default=ROOT / "build/tvos/deps")
    args = parser.parse_args(argv)
    print(sdl(args.work.resolve(), args.sdk))
    return 0


if __name__ == "__main__":
    sys.exit(main())
