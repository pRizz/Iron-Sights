"""Build the macOS release tree: SDL2 from its pinned source archive, then the game against it.

MAC-004 (scripts/port/macos_mac_004.md, Task 1), beside linux_build.py. SDL2 is 2.32.10, the
version every macOS check ran with (the plan's decision 2), checked against a pinned SHA-256 and
built for arm64 at the deployment target CMakeLists.txt names (GE_MACOS_DEPLOYMENT_TARGET,
decision 4). Its install name is absolute, as Homebrew's is, so the tree's game runs where it is
built; package_macos.py rewrites it for the bundle. Source paths are mapped to relative ones, so
neither file names the tree or the builder's home.

    python3 scripts/port/macos_build.py --work build/mac/deps --output build/mac/release

The output holds the game, symbols/IronSights.dSYM, SDL2-LICENSE.txt and macos-build.json, which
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

ROOT = Path(__file__).resolve().parents[2]
SDL_VERSION = "2.32.10"
SDL_SHA256 = "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165"
SDL_URL = f"https://github.com/libsdl-org/SDL/releases/download/release-{SDL_VERSION}/SDL2-{SDL_VERSION}.tar.gz"
SDL_LIBRARY = "libSDL2-2.0.0.dylib"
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


def sdl_configure_args(source: Path, build: Path, prefix: Path, target: str) -> list:
    """The argument list that configures SDL2 for arm64 at TARGET, installing into PREFIX."""
    flag = prefix_map(source)
    return ["cmake", "-S", source, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
            "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=" + target,
            "-DCMAKE_C_FLAGS=" + flag, "-DCMAKE_OBJC_FLAGS=" + flag,
            "-DSDL_SHARED=ON", "-DSDL_STATIC=OFF", "-DSDL_TESTS=OFF",
            "-DCMAKE_INSTALL_PREFIX=" + str(prefix), "-DCMAKE_INSTALL_NAME_DIR=" + str(prefix / "lib")]


def game_configure_args(output: Path, prefix: Path, target: str) -> list:
    """The argument list that configures the game's release tree in OUTPUT against PREFIX's SDL2."""
    flag = prefix_map(ROOT)
    return ["cmake", "-S", ROOT, "-B", output, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug",
            "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", "-DGE_ROMDATA_FALLBACK=OFF",
            "-DSDL2_MACOS_ROOT=" + str(prefix), "-DCMAKE_OSX_DEPLOYMENT_TARGET=" + target,
            "-DCMAKE_C_FLAGS=" + flag, "-DCMAKE_CXX_FLAGS=" + flag]


def run(*args) -> None:
    """Run one build step, failing on a non-zero status or after STEP_SECONDS."""
    print("+ " + " ".join(str(arg) for arg in args), flush=True)
    subprocess.run([str(arg) for arg in args], check=True, timeout=STEP_SECONDS)


def output_of(*args) -> str:
    """The standard output of a quick query."""
    return subprocess.run([str(arg) for arg in args], check=True, capture_output=True, text=True,
                          timeout=60).stdout.strip()


def sdl(work: Path, target: str) -> tuple:
    """Fetch, build and install SDL2 under WORK; return its source folder and install prefix."""
    source, build, prefix = work / "sdl-source", work / "sdl-build", work / "sdl"
    archive = download(SDL_URL, SDL_SHA256, work / "downloads/sdl.tar.gz")
    if not source.exists():
        unpack = work / "sdl-unpack"
        shutil.rmtree(unpack, ignore_errors=True)
        with tarfile.open(archive) as stream:
            stream.extractall(unpack, filter="data")
        (unpack / f"SDL2-{SDL_VERSION}").rename(source)
        unpack.rmdir()
    run(*sdl_configure_args(source, build, prefix, target))
    run("cmake", "--build", build)
    run("cmake", "--install", build)
    return source, prefix


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def relative(path: Path) -> str:
    """PATH relative to the source tree, so that no record names the builder's home."""
    try:
        return path.relative_to(ROOT).as_posix()
    except ValueError:
        return "(outside the source tree)"


def record(prefix: Path, target: str) -> dict:
    """What the release tree was built from and with: macos-build.json's content."""
    return dict(schema=1, architecture="aarch64", deployment_target=target,
                sdl_version=SDL_VERSION, sdl_sha256=SDL_SHA256, sdl_library=SDL_LIBRARY,
                sdl_library_sha256=sha256(prefix / "lib" / SDL_LIBRARY),
                sdl_prefix=relative(prefix),
                compiler=output_of("cc", "--version").splitlines()[0],
                xcode=" ".join(output_of("xcodebuild", "-version").split()),
                sdk=output_of("xcrun", "--show-sdk-version"),
                macos=output_of("sw_vers", "-productVersion"))


def build(work: Path, output: Path) -> None:
    target = deployment_target()
    source, prefix = sdl(work, target)
    run(*game_configure_args(output, prefix, target))
    run("cmake", "--build", output)
    symbols = output / "symbols"
    shutil.rmtree(symbols / "IronSights.dSYM", ignore_errors=True)
    symbols.mkdir(exist_ok=True)
    run("dsymutil", output / "IronSights", "-o", symbols / "IronSights.dSYM")
    shutil.copy2(source / "LICENSE.txt", output / "SDL2-LICENSE.txt")
    (output / "macos-build.json").write_text(json.dumps(record(prefix, target), indent=2) + "\n")
    print(output / "IronSights")


def main(argv=None) -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--work", type=Path, default=ROOT / "build/mac/deps")
    parser.add_argument("--output", type=Path, default=ROOT / "build/mac/release")
    args = parser.parse_args(argv)
    if sys.platform != "darwin":
        parser.error("the macOS release tree is built on a Mac")
    build(args.work.resolve(), args.output.resolve())


if __name__ == "__main__":
    main()
