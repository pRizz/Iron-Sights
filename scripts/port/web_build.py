#!/usr/bin/env python3
"""Build the real CMake web target with the pinned SDK; optionally smoke a local ROM."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import shutil
import sys
import urllib.request

from web_spike import ROOT, load_toolchain, run_logged
from web_spike_audit import run_audit

# SDL for the browser (FORK-148, UPS-004): upstream's pinned release, built from its source archive by
# the pinned toolchain, since the toolchain's own SDL3 port is 3.4.2 and lacks a name upstream's code
# uses. The version and hash are linux_build.py's. The archive is fetched once on the host, outside the
# container, so the build itself needs no network; the library is built once into the toolchain's cache.
SDL_VERSION = '3.4.18'
SDL_SHA256 = '9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3'
SDL_URL = f'https://github.com/libsdl-org/SDL/releases/download/release-{SDL_VERSION}/SDL3-{SDL_VERSION}.tar.gz'
SDL_ARCHIVE = ROOT / 'build/web/downloads' / f'SDL3-{SDL_VERSION}.tar.gz'
SDL_ARCHIVE_INSIDE = Path('/sdl3.tar.gz')
SDL_PREFIX = Path('/emsdk/upstream/emscripten/cache') / f'midas-sdl3-{SDL_VERSION}'


def file_sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def fetch_sdl(archive=SDL_ARCHIVE):
    """The pinned SDL archive on the host: the file already there when its hash is the pin's, else
    downloaded and checked."""
    if archive.is_file() and file_sha256(archive) == SDL_SHA256:
        return archive
    archive.parent.mkdir(parents=True, exist_ok=True)
    with urllib.request.urlopen(SDL_URL, timeout=120) as response:
        data = response.read()
    if hashlib.sha256(data).hexdigest() != SDL_SHA256:
        raise ValueError('Download SHA256 mismatch: ' + SDL_URL)
    archive.write_bytes(data)
    return archive


def build_sdl(output, jobs, archive=SDL_ARCHIVE_INSIDE, prefix=SDL_PREFIX):
    """SDL for the browser under PREFIX, built from ARCHIVE unless a build of this pin is there."""
    stamp = prefix / 'midas-sdl3.sha256'
    if (prefix / 'lib/libSDL3.a').is_file() and stamp.is_file() and stamp.read_text() == SDL_SHA256:
        return prefix
    if file_sha256(archive) != SDL_SHA256:
        raise ValueError(f'{archive} is not SDL {SDL_VERSION}\'s pinned archive')
    source, build = Path('/tmp/midas-sdl3-src'), Path('/tmp/midas-sdl3-build')
    for folder in (source, build, prefix):
        shutil.rmtree(folder, ignore_errors=True)
    source.mkdir(parents=True)
    run_logged(['tar', '-xzf', str(archive), '-C', str(source), '--strip-components=1'], output / 'sdl-unpack.log')
    run_logged(['emcmake', 'cmake', '-S', str(source), '-B', str(build), '-DCMAKE_BUILD_TYPE=Release',
                '-DSDL_SHARED=OFF', '-DSDL_STATIC=ON', '-DSDL_TESTS=OFF', '-DSDL_EXAMPLES=OFF',
                '-DSDL_PTHREADS=OFF', '-DCMAKE_INSTALL_PREFIX=' + str(prefix)], output / 'sdl-configure.log')
    run_logged(['cmake', '--build', str(build), '--parallel', str(jobs)], output / 'sdl-build.log', timeout=900)
    run_logged(['cmake', '--install', str(build)], output / 'sdl-install.log')
    shutil.copyfile(source / 'LICENSE.txt', prefix / 'LICENSE.txt')
    stamp.write_text(SDL_SHA256)
    return prefix


def copy_runtime_notices(output):
    sdk = Path('/emsdk/upstream/emscripten')
    names = ['LICENSE', 'system/lib/libc/musl/COPYRIGHT',
             'system/lib/libcxx/LICENSE.TXT', 'system/lib/libcxxabi/LICENSE.TXT',
             'system/lib/compiler-rt/LICENSE.TXT']
    text = '\n\n'.join(name + '\n' + (sdk / name).read_text(encoding='utf-8') for name in names)
    text += f'\n\nSDL {SDL_VERSION}\n' + (SDL_PREFIX / 'LICENSE.txt').read_text(encoding='utf-8')
    (output / 'runtime-notices.txt').write_text(text, encoding='utf-8')


def check_pauses(options, output):
    """FORK-130: no pause of the game may sit under a call through a pointer
    (web_asyncify.py). The reviewed list is of the shipped runtime's
    functions, the video build's release link, so the headless build and a
    debugging link are not checked."""
    if options.mode != 'video' or options.asyncify_indirect or options.link_opt != 2:
        return
    wat = output / 'ProjectMidas.wat'
    run_logged(['/emsdk/upstream/bin/wasm-dis', str(output / 'ProjectMidas.wasm'), '-o', str(wat)],
               output / 'asyncify-dis.log')
    try:
        run_logged(['python3', str(ROOT / 'scripts/port/web_asyncify.py'), 'check', str(wat),
                    str(output / 'ProjectMidas.mjs')], output / 'asyncify.log')
    finally:
        wat.unlink()


def inside(options):
    output = Path('/out')
    if options.mode == 'files':
        run_logged(['emcmake', 'cmake', '-S', str(ROOT / 'scripts/port/web_probe'),
                    '-B', str(output), '-DCMAKE_BUILD_TYPE=Release',
                    '-DGE_WEB_LINK_OPT=' + str(options.link_opt)], output / 'configure.log')
        run_logged(['cmake', '--build', str(output), '--target', 'web_fs_probe',
                    '--parallel', str(options.jobs)], output / 'build.log')
        return 0
    video = options.mode == 'video'
    sdl = ['-DSDL3_WEB_ROOT=' + str(build_sdl(output, options.jobs))] if video else []
    run_logged(['emcmake', 'cmake', '-S', str(ROOT), '-B', str(output), *sdl,
                '-DCMAKE_BUILD_TYPE=Release', '-DGE_ROMDATA_FALLBACK=OFF',
                '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON',
                '-DGE_WEB_LINK_OPT=' + str(options.link_opt),
                '-DGE_WEB_ASYNCIFY_INDIRECT=' + ('ON' if options.asyncify_indirect else 'OFF'),
                '-DGE_WEB_ASSERTIONS=' + ('ON' if options.assertions else 'OFF'),
                '-DGE_VIDEO=' + ('ON' if video else 'OFF'),
                '-DGE_HEADLESS=' + ('OFF' if video else 'ON')], output / 'configure.log')
    build_command = ['cmake', '--build', str(output), '--parallel', str(options.jobs)]
    if options.keep_going:
        build_command.extend(['--', '-k'])
    run_logged(build_command, output / 'build.log', timeout=900)
    check_pauses(options, output)
    if video:
        shutil.copyfile(ROOT / 'scripts/port/web_probe/play.html', output / 'index.html')
        copy_runtime_notices(output)
        run_logged(['python3', str(ROOT / 'scripts/port/web_logo.py'),
                    '--audit-wasm', str(output / 'ProjectMidas.wasm')], output / 'logo-policy.log')
    if options.callback_types:
        report = run_audit(output / 'compile_commands.json',
                           output / 'callback-types/audit', ROOT, options.jobs, callback_types=True)
        if report['failed']:
            raise RuntimeError('Callback declaration audit failed; see /out/callback-types/audit.json')
    if options.smoke:
        run_logged(['node', str(ROOT / 'scripts/port/web_core_smoke.mjs'),
                    str(output / 'ProjectMidas.mjs'), '/rom.z64', str(options.frames)],
                   output / 'smoke.log')
    return 0


def outside(options):
    config = load_toolchain()
    image = config['image']
    cache = f"midas-emsdk-{config['sdk_version']}-{image.rsplit('sha256:', 1)[1][:12]}"
    output = ROOT / 'build/web' / options.mode
    output.mkdir(parents=True, exist_ok=True)
    inspected = subprocess.run(['docker', 'image', 'inspect', image],
                                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if inspected.returncode:
        run_logged(['docker', 'pull', image], output / 'sdk-pull.log')
    command = ['docker', 'run', '--rm', '-e', 'BINARYEN_CORES=4', '--network=none',
               '--mount', f'type=bind,source={ROOT},target=/src,readonly',
               '--mount', f'type=bind,source={output},target=/out',
               '--mount', f'type=volume,source={cache},target=/emsdk/upstream/emscripten/cache',
               '-w', '/src']
    for name in ('GITHUB_ACTIONS', 'GITHUB_SHA', 'GITHUB_REPOSITORY', 'GITHUB_RUN_ID',
                 'GITHUB_REF_NAME', 'SOURCE_DATE_EPOCH', 'MIDAS_BUILD_TIME_UTC'):
        if os.environ.get(name):
            command.extend(['-e', name + '=' + os.environ[name]])
    if options.mode == 'video':
        command.extend(['--mount', f'type=bind,source={fetch_sdl()},target={SDL_ARCHIVE_INSIDE},readonly'])
    if options.smoke:
        rom = Path(options.rom).resolve()
        if not rom.is_file():
            raise ValueError('The local smoke ROM does not exist')
        command.extend(['--mount', f'type=bind,source={rom},target=/rom.z64,readonly'])
    command.extend([image, 'python3', 'scripts/port/web_build.py', options.mode,
                    '--inside', '--jobs', str(options.jobs), '--frames', str(options.frames),
                    '--link-opt', str(options.link_opt)])
    if options.asyncify_indirect:
        command.append('--asyncify-indirect')
    if options.assertions:
        command.append('--assertions')
    if options.smoke:
        command.extend(['--smoke', '--rom', '/rom.z64'])
    if options.keep_going:
        command.append('--keep-going')
    if options.callback_types:
        command.append('--callback-types')
    print('Web build outputs: ' + str(output), flush=True)
    with (output / 'run.log').open('w', encoding='utf-8') as capture:
        process = subprocess.Popen(command, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, text=True, encoding='utf-8')
        for line in process.stdout:
            print(line, end='', flush=True)
            capture.write(line)
            capture.flush()
        return process.wait()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=('core', 'video', 'files'))
    parser.add_argument('--jobs', type=int, default=8)
    parser.add_argument('--link-opt', type=int, choices=range(4), default=2,
                        help='Use 0 for fast runtime debugging; release defaults to 2')
    parser.add_argument('--asyncify-indirect', action='store_true',
                        help='Instrument every function for pauses, as before FORK-130 (the old path)')
    parser.add_argument('--assertions', action='store_true',
                        help="Link with Emscripten's assertions, as before FORK-130: the build to reproduce an abort with")
    parser.add_argument('--smoke', action='store_true')
    parser.add_argument('--keep-going', action='store_true', help='Collect independent Make build failures')
    parser.add_argument('--callback-types', action='store_true',
                        help='Audit all selected sources with function-pointer warnings enabled and fatal')
    parser.add_argument('--rom')
    parser.add_argument('--frames', type=int, default=360)
    parser.add_argument('--inside', action='store_true', help=argparse.SUPPRESS)
    options = parser.parse_args()
    if not 1 <= options.jobs <= 32 or not 1 <= options.frames <= 36000:
        parser.error('Use 1..32 jobs and 1..36000 smoke frames')
    if options.smoke and (not options.rom or options.mode != 'core'):
        parser.error('--smoke requires core mode and --rom pointing to your local ROM')
    if options.callback_types and options.mode == 'files':
        parser.error('--callback-types audits the core/video game targets, not the filesystem fixture')
    try:
        return inside(options) if options.inside else outside(options)
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        print('ERROR ' + str(error), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
