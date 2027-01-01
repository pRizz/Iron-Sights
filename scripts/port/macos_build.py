"""Build the macOS release tree: SDL3 from its pinned source archive, the pinned Sentry SDK, then the
game against both.

MAC-004 (scripts/port/macos_mac_004.md, Task 1), beside linux_build.py. SDL is 3.4.18 since the
merge of upstream 1.1.0 (FORK-148, UPS-004), the version upstream pins and every other build of
the fork takes, checked against a pinned SHA-256 and built for arm64 at the deployment target
CMakeLists.txt names (GE_MACOS_DEPLOYMENT_TARGET, decision 4). The development trees take the
same library (UPS-004's decision 2): `--sdl-only` builds it and stops, and CMakeLists.txt looks
for it under build/mac/deps. Its install name is absolute, as Homebrew's is, so the tree's game runs where it is
built; package_macos.py rewrites it for the bundle. Source paths are mapped to relative ones, so
neither file names the tree or the builder's home.

The Sentry SDK (MAC-005, scripts/port/macos_mac_005.md, Task 1) is sentry-native at the commit
sentry_config.json pins, checked out as the other platforms check it out, with the native backend
they ship (decision 1). Its library takes its bundle name now, so no file says @rpath, and its
paths are mapped for macros only, so that its dSYMs keep the absolute source paths sentry-cli
bundles (decision 4).

    python3 scripts/port/macos_build.py --work build/mac/deps --output build/mac/release
    python3 scripts/port/macos_build.py --sdl-only      (SDL3 alone, for build/mac/headless and video)

The output holds the game, libsentry.dylib and sentry-crash beside it, include/sentry.h,
symbols/ with the three dSYMs, SDL3-LICENSE.txt, Sentry-LICENSE.txt and macos-build.json, which
records what the package's inputs were (package_macos.py checks the library against it).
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
from sentry_tools import CONFIG, checkout_source, licenses  # noqa: E402  (beside this file)

ROOT = Path(__file__).resolve().parents[2]
SDL_VERSION = "3.4.18"
SDL_SHA256 = "9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3"
SDL_URL = f"https://github.com/libsdl-org/SDL/releases/download/release-{SDL_VERSION}/SDL3-{SDL_VERSION}.tar.gz"
SDL_LIBRARY = "libSDL3.0.dylib"
SENTRY_LIBRARY = "libsentry.dylib"
SENTRY_INSTALL_NAME = f"@executable_path/../Frameworks/{SENTRY_LIBRARY}"
SENTRY_FILES = (SENTRY_LIBRARY, "sentry-crash")
TARGET_LINE = re.compile(r"^set\(GE_MACOS_DEPLOYMENT_TARGET ([0-9]+(?:\.[0-9]+)*)\)$", re.MULTILINE)
# A step that takes longer than this has hung (SDL builds in about 20 s here, the game in 3 min).
STEP_SECONDS = 1800


def deployment_target(cmakelists: Path = ROOT / "CMakeLists.txt") -> str:
    """The macOS version CMakeLists.txt builds every tree for; raises when it names none."""
    match = TARGET_LINE.search(cmakelists.read_text(encoding="utf-8"))
    if match is None:
        raise ValueError(f"{cmakelists} has no set(GE_MACOS_DEPLOYMENT_TARGET ...) line")
    return match[1]


def prefix_map(source: Path) -> str:
    """The flag that writes SOURCE's paths relative to it in __FILE__ and the debug information."""
    return f"-ffile-prefix-map={source}/="


def macro_map(source: Path) -> str:
    """The flag that writes SOURCE's paths relative to it in __FILE__ only. The debug information
    keeps absolute paths, which sentry-cli needs to find the files it bundles as source context
    (MAC-005 decision 4); the package check refuses the build folder in the shipped strings."""
    return f"-fmacro-prefix-map={source}/="


# A call newer than the deployment target without an @available check fails the build, as it does
# in the game (CMakeLists.txt; MAC-006 decision 1). SDL and the SDK build at 11.0 with none.
AVAILABILITY = "-Werror=unguarded-availability"


def sdl_configure_args(source: Path, build: Path, prefix: Path, target: str) -> list:
    """The argument list that configures SDL3 for arm64 at TARGET, installing into PREFIX."""
    flag = prefix_map(source) + " " + AVAILABILITY
    return ["cmake", "-S", source, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
            "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=" + target,
            "-DCMAKE_C_FLAGS=" + flag, "-DCMAKE_OBJC_FLAGS=" + flag,
            "-DSDL_SHARED=ON", "-DSDL_STATIC=OFF", "-DSDL_TESTS=OFF", "-DSDL_TEST_LIBRARY=OFF",
            "-DSDL_EXAMPLES=OFF",
            "-DCMAKE_INSTALL_PREFIX=" + str(prefix), "-DCMAKE_INSTALL_NAME_DIR=" + str(prefix / "lib")]


def sentry_configure_args(source: Path, build: Path, target: str) -> list:
    """The argument list that configures the pinned Sentry SDK for arm64 at TARGET: the arguments
    linux_build.py gives it, less the $ORIGIN run paths, with only macro paths mapped."""
    flag = macro_map(source) + " " + AVAILABILITY
    return ["cmake", "-S", source, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=RelWithDebInfo",
            "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=" + target,
            "-DCMAKE_C_FLAGS=" + flag, "-DCMAKE_CXX_FLAGS=" + flag,
            "-DSENTRY_BACKEND=native", "-DSENTRY_BUILD_SHARED_LIBS=ON", "-DSENTRY_LINK_CURL=OFF",
            "-DSENTRY_BUILD_TESTS=OFF", "-DSENTRY_BUILD_EXAMPLES=OFF"]


def game_configure_args(output: Path, prefix: Path, target: str, defines: list | tuple = ()) -> list:
    """The argument list that configures the game's release tree in OUTPUT against PREFIX's SDL3,
    with each NAME=VALUE of DEFINES last."""
    flag = macro_map(ROOT)
    return ["cmake", "-S", ROOT, "-B", output, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug",
            "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", "-DGE_ROMDATA_FALLBACK=OFF",
            "-DGE_RETROACHIEVEMENTS=ON", "-DGE_MAC_UPDATER=ON",
            "-DSDL3_MACOS_ROOT=" + str(prefix), "-DCMAKE_OSX_DEPLOYMENT_TARGET=" + target,
            "-DMIDAS_SENTRY_INCLUDE_DIR=" + str(output / "include"),
            "-DCMAKE_C_FLAGS=" + flag, "-DCMAKE_CXX_FLAGS=" + flag, *("-D" + define for define in defines)]


def run(*args) -> None:
    """Run one build step, failing on a non-zero status or after STEP_SECONDS."""
    print("+ " + " ".join(str(arg) for arg in args), flush=True)
    subprocess.run([str(arg) for arg in args], check=True, timeout=STEP_SECONDS)


def output_of(*args) -> str:
    """The standard output of a quick query."""
    return subprocess.run([str(arg) for arg in args], check=True, capture_output=True, text=True,
                          timeout=60).stdout.strip()


def sdl(work: Path, target: str) -> tuple:
    """Fetch, build and install SDL3 under WORK; return its source folder and install prefix."""
    source, build, prefix = work / "sdl-source", work / "sdl-build", work / "sdl"
    archive = download(SDL_URL, SDL_SHA256, work / "downloads/sdl.tar.gz")
    if not source.exists():
        unpack = work / "sdl-unpack"
        shutil.rmtree(unpack, ignore_errors=True)
        with tarfile.open(archive) as stream:
            stream.extractall(unpack, filter="data")
        (unpack / f"SDL3-{SDL_VERSION}").rename(source)
        unpack.rmdir()
    run(*sdl_configure_args(source, build, prefix, target))
    run("cmake", "--build", build)
    run("cmake", "--install", build)
    return source, prefix


def sentry(work: Path, target: str) -> tuple:
    """Check out and build the pinned Sentry SDK under WORK; return its source and build folders."""
    source, build = checkout_source(work / "sentry")
    run(*sentry_configure_args(source, build, target))
    run("cmake", "--build", build)
    return source, build


def install_name(listing: str) -> str:
    """The install name in `otool -D`'s LISTING; raises unless it is the bundle's name."""
    lines = [line.strip() for line in listing.splitlines()[1:] if line.strip()]
    name = lines[0].split(" (")[0] if lines else ""
    if name != SENTRY_INSTALL_NAME:
        raise ValueError(f"{SENTRY_LIBRARY} has the install name {name!r}, not {SENTRY_INSTALL_NAME}")
    return name


def stage_sentry(source: Path, build: Path, output: Path) -> dict:
    """Copy the SDK's library, helper, header, notices and dSYMs into the release tree OUTPUT, give
    the library its bundle name, and return the two files' SHA-256 values."""
    for name in SENTRY_FILES:
        shutil.copy2(build / name, output / name)
    run("install_name_tool", "-id", SENTRY_INSTALL_NAME, output / SENTRY_LIBRARY)
    # install_name_tool leaves the linker's ad hoc signature invalid; the tree's game loads the
    # library from here, so it is signed again (the packager signs every file once more).
    run("codesign", "--force", "--sign", "-", output / SENTRY_LIBRARY)
    install_name(output_of("otool", "-D", output / SENTRY_LIBRARY))
    (output / "include").mkdir(exist_ok=True)
    shutil.copy2(source / "include/sentry.h", output / "include/sentry.h")
    licenses(source, output)
    for name in SENTRY_FILES:
        dsym = output / "symbols" / f"{name}.dSYM"
        shutil.rmtree(dsym, ignore_errors=True)
        run("dsymutil", build / name, "-o", dsym)
    return {name: sha256(output / name) for name in SENTRY_FILES}


def sentry_record(digests: dict) -> dict:
    """The SDK's fields of macos-build.json, as sentry-build.json records them on Linux."""
    return dict(sentry_version=CONFIG["sdk_version"], sentry_commit=CONFIG["sdk_commit"],
                sentry_backend="native", sentry_sha256=digests)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def relative(path: Path) -> str:
    """PATH relative to the source tree, so that no record names the builder's home."""
    try:
        return path.relative_to(ROOT).as_posix()
    except ValueError:
        return "(outside the source tree)"


def record(prefix: Path, target: str, defines: list | tuple = ()) -> dict:
    """What the release tree was built from and with: macos-build.json's content. Its defines are
    this configure's; a tree's CMake cache keeps those of an earlier one too."""
    return dict(schema=1, architecture="aarch64", deployment_target=target,
                sdl_version=SDL_VERSION, sdl_sha256=SDL_SHA256, sdl_library=SDL_LIBRARY,
                sdl_library_sha256=sha256(prefix / "lib" / SDL_LIBRARY),
                sdl_prefix=relative(prefix), defines=list(defines),
                compiler=output_of("cc", "--version").splitlines()[0],
                xcode=" ".join(output_of("xcodebuild", "-version").split()),
                sdk=output_of("xcrun", "--show-sdk-version"),
                macos=output_of("sw_vers", "-productVersion"))


def build(work: Path, output: Path, defines: list | tuple = ()) -> None:
    target = deployment_target()
    source, prefix = sdl(work, target)
    sentry_source, sentry_build = sentry(work, target)
    output.mkdir(parents=True, exist_ok=True)
    (output / "symbols").mkdir(exist_ok=True)
    digests = stage_sentry(sentry_source, sentry_build, output)
    run(*game_configure_args(output, prefix, target, defines))
    run("cmake", "--build", output)
    symbols = output / "symbols"
    shutil.rmtree(symbols / "IronSights.dSYM", ignore_errors=True)
    symbols.mkdir(exist_ok=True)
    run("dsymutil", output / "IronSights", "-o", symbols / "IronSights.dSYM")
    shutil.copy2(source / "LICENSE.txt", output / "SDL3-LICENSE.txt")
    (output / "macos-build.json").write_text(
        json.dumps(record(prefix, target, defines) | sentry_record(digests), indent=2) + "\n")
    print(output / "IronSights")


def cmake_define(text: str) -> str:
    """TEXT, a CMake cache entry as NAME=VALUE; the argument parser prints the refusal."""
    if re.fullmatch(r"[A-Za-z_]\w*=.+", text) is None:
        raise argparse.ArgumentTypeError(f"{text!r} is not NAME=VALUE")
    return text


def main(argv=None) -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--work", type=Path, default=ROOT / "build/mac/deps")
    parser.add_argument("--output", type=Path, default=ROOT / "build/mac/release")
    parser.add_argument("--define", type=cmake_define, action="append", default=[], metavar="NAME=VALUE",
                        help="one more CMake option for the game (repeatable); the tree keeps it, so give --output too")
    parser.add_argument("--sdl-only", action="store_true",
                        help="build the pinned SDL3 under --work and stop: what a development tree needs")
    args = parser.parse_args(argv)
    if sys.platform != "darwin":
        parser.error("the macOS release tree is built on a Mac")
    if args.sdl_only:
        print(sdl(args.work.resolve(), deployment_target())[1])
        return
    build(args.work.resolve(), args.output.resolve(), args.define)


if __name__ == "__main__":
    main()
