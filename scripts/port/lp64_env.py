#!/usr/bin/env python3
"""Build and run the game's toolchain containers for i686, x86_64 and aarch64.

`build-images` builds the three toolchain images (`goldeneye-ups`,
`midas-lp64-arm64-ups` and `midas-lp64-i686-video-ups`) and, with `--release`, the
x86_64 release image too; `run --arch ARCH [--video] [--release] --
COMMAND...` runs a command in the right one with the checkout and the ROM
mounted. Docker is always called with an argument list, never through a shell.

`--video` matters only for i686: a 32-bit `GE_VIDEO` executable needs the
i386 EGL that Mesa's offscreen context loads, which the `goldeneye-ups` image
lacks, so it runs in `midas-lp64-i686-video-ups`, built on top of it
(`lp64-i686-video.Dockerfile`). Configure such a tree with
`-DSDL3_LINUX_ROOT=/home/dev/sdl3-linux-i686`, the i386 SDL3 the image
builds, a 64-bit video tree with `/home/dev/sdl3-linux-x86_64`, and an
aarch64 one with `/home/dev/sdl3-linux-aarch64` (UPS-004). The 64-bit video
builds already run offscreen in the plain images.

The `-ups` names are the `upstream-1.1.0` branch's (FORK-148, UPS-003, and
UPS-004 for the aarch64 one): its images add SDL3 to `main`'s, whose checkouts on the same machine go on
building in `goldeneye`. At the landing the names go back.

`--release` matters only for x86_64: it runs in `midas-linux-release-x86_64`
(`linux-release-x86_64.Dockerfile`), the pinned Ubuntu 22.04 image the 64-bit
Linux packages are built in. `build-images --release` builds it as well; plain
`build-images` does not.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from typing import Mapping, Optional

ROOT = Path(__file__).resolve().parents[2]
ARCHES = ('i686', 'x86_64', 'aarch64')
PROJECT_DIR = '/home/dev/project'
ROM_MOUNT = '/rom/baserom.u.z64'
AMD64_IMAGE = 'goldeneye-ups'
ARM64_IMAGE = 'midas-lp64-arm64-ups'
ARM64_DOCKERFILE = Path('scripts/port/lp64-arm64.Dockerfile')
I686_VIDEO_IMAGE = 'midas-lp64-i686-video-ups'
I686_VIDEO_DOCKERFILE = Path('scripts/port/lp64-i686-video.Dockerfile')
RELEASE_IMAGE = 'midas-linux-release-x86_64'
RELEASE_DOCKERFILE = Path('scripts/port/linux-release-x86_64.Dockerfile')


def image_and_platform(arch: str, video: bool = False, release: bool = False) -> tuple[str, str]:
    """Return the Docker image name and platform that run `arch`, with video when `video`.

    `release` picks the x86_64 release image and is refused for any other architecture."""
    if release:
        if arch != 'x86_64':
            raise ValueError(f'--release has an image only for x86_64, not {arch!r}')
        return RELEASE_IMAGE, 'linux/amd64'
    if arch == 'i686' and video:
        return I686_VIDEO_IMAGE, 'linux/amd64'
    if arch in ('i686', 'x86_64'):
        return AMD64_IMAGE, 'linux/amd64'
    if arch == 'aarch64':
        return ARM64_IMAGE, 'linux/arm64'
    raise ValueError(f'unknown architecture {arch!r}; expected one of {ARCHES}')


def find_rom(root: Path, environ: Mapping[str, str]) -> Optional[Path]:
    """Return GE_ROM as an absolute path if set, else the only *.z64 in `root`, else None.

    Raises ValueError when GE_ROM is not an existing file (Docker would otherwise mount a relative
    path as a named volume and create a mistyped absolute one as a directory), or when `root` holds
    more than one *.z64 and GE_ROM is unset.
    """
    explicit = environ.get('GE_ROM')
    if explicit:
        rom = Path(explicit).resolve()
        if not rom.is_file():
            raise ValueError(f'GE_ROM is not an existing file: {rom}')
        return rom
    candidates = sorted(root.glob('*.z64'))
    if len(candidates) > 1:
        names = ', '.join(path.name for path in candidates)
        raise ValueError(f'more than one *.z64 in {root} ({names}); set GE_ROM')
    return candidates[0] if candidates else None


def docker_command(arch: str, root: Path, maybe_rom: Optional[Path], command: list[str],
                   video: bool = False, release: bool = False) -> list[str]:
    """Build the `docker run` argument list for `command` on `arch`, in a video image when `video`
    and in the release image when `release`."""
    image, platform = image_and_platform(arch, video, release)
    argv = ['docker', 'run', '--rm', '--platform', platform,
            '-v', f'{root}:{PROJECT_DIR}', '-w', PROJECT_DIR]
    if maybe_rom is not None:
        argv += ['-v', f'{maybe_rom}:{ROM_MOUNT}:ro', '-e', f'GE_ROM={ROM_MOUNT}']
    return argv + [image] + command


def build_commands(root: Path, maybe_uid: Optional[int], maybe_gid: Optional[int], empty_context: Path,
                   release: bool = False) -> list[list[str]]:
    """Return the `docker build` argument lists for the toolchain images, each after the one it extends.

    Without user ids (Windows has none) the images keep their Dockerfiles' default ids. The i686
    video image's and the release image's Dockerfiles copy nothing, so they are built from
    EMPTY_CONTEXT, an empty folder, and the checkout (the ROM, the build trees) is not sent to
    the Docker daemon. `release` adds the x86_64 release image."""
    ids = []
    if maybe_uid is not None and maybe_gid is not None:
        ids = ['--build-arg', f'HOST_UID={maybe_uid}', '--build-arg', f'HOST_GID={maybe_gid}']
    release_commands = [['docker', 'build', '--platform', 'linux/amd64', '-t', RELEASE_IMAGE,
                         '-f', str(root/RELEASE_DOCKERFILE), str(empty_context)]] if release else []
    return [
        ['docker', 'build', '--platform', 'linux/amd64', *ids, '-t', AMD64_IMAGE, str(root)],
        ['docker', 'build', '--platform', 'linux/arm64', *ids, '-t', ARM64_IMAGE,
         '-f', str(root/ARM64_DOCKERFILE), str(root)],
        ['docker', 'build', '--platform', 'linux/amd64', '-t', I686_VIDEO_IMAGE,
         '-f', str(root/I686_VIDEO_DOCKERFILE), str(empty_context)],
        *release_commands,
    ]


def main(argv: Optional[list[str]] = None) -> int:
    """Run the CLI and return the exit status of the last Docker call."""
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='action', required=True)
    images = sub.add_parser('build-images',
                            help=f'Build the {AMD64_IMAGE} (amd64), {ARM64_IMAGE} and {I686_VIDEO_IMAGE} images, '
                                 f'and {RELEASE_IMAGE} with --release')
    images.add_argument('--release', action='store_true', help=f'also build {RELEASE_IMAGE}')
    run = sub.add_parser('run', help='Run a command in the container for an architecture')
    run.add_argument('--arch', choices=ARCHES, required=True)
    run.add_argument('--video', action='store_true',
                     help='run where a GE_VIDEO build of ARCH builds and runs offscreen')
    run.add_argument('--release', action='store_true',
                     help=f'run in {RELEASE_IMAGE}, where the x86_64 packages are built')
    run.add_argument('command', nargs=argparse.REMAINDER, help='after --')
    options = parser.parse_args(argv)

    if options.action == 'build-images':
        with tempfile.TemporaryDirectory(prefix='midas-lp64-context-') as empty:
            maybe_getuid, maybe_getgid = getattr(os, 'getuid', None), getattr(os, 'getgid', None)
            ids = (maybe_getuid(), maybe_getgid()) if maybe_getuid and maybe_getgid else (None, None)
            for command in build_commands(ROOT, *ids, Path(empty), options.release):
                status = subprocess.run(command).returncode
                if status:
                    return status
        return 0

    command = options.command[1:] if options.command[:1] == ['--'] else options.command
    if not command:
        parser.error('run needs a command after --')
    try:
        maybe_rom = find_rom(ROOT, os.environ)
    except ValueError as error:
        print(f'error: {error}', file=sys.stderr)
        return 2
    try:
        argv = docker_command(options.arch, ROOT, maybe_rom, command, options.video, options.release)
    except ValueError as error:
        print(f'error: {error}', file=sys.stderr)
        return 2
    return subprocess.run(argv).returncode


if __name__ == '__main__':
    sys.exit(main())
