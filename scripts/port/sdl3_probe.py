#!/usr/bin/env python3
"""Build the SDL3 probes of UPS-000 (scripts/port/upstream_1_1_0_ups_000.md).

Upstream 1.1.0 needs SDL3 and supports it on Windows and Linux only. The
probes are small programs, none of them the game, that ask whether SDL3 can
do on the browser, the Mac and Apple TV what the fork's SDL2 code does there
today. This builds them; scripts/port/sdl3_probe/ holds their sources.

    python scripts/port/sdl3_probe.py names
    python scripts/port/sdl3_probe.py fetch
    python scripts/port/sdl3_probe.py web [--sdl port|source]

`names` writes sdl3_probe/upstream_names.txt, every SDL identifier that
upstream's code names, from the `upstream/main` ref. `fetch` downloads SDL3's
release archive into build/sdl3-probe/downloads and checks its SHA-256.
`web` builds the browser probe in the pinned Emscripten image with the link
options cmake/emscripten.cmake gives the game, against the toolchain's own
SDL3 port (`port`) or the fetched release built from source (`source`), and
writes beside it: asyncify.txt (the pause analysis of web_asyncify.py on the
probe's link), names_missing.txt (listed names its SDL3 headers do not
declare), internals.txt (the SDL internals port/web/lifecycle.c would need)
and sleeps.txt (every place SDL3's sources pause for the page).

The Mac and Apple TV probes are built on a Mac and have no command yet.
Everything is written under build/sdl3-probe, which Git ignores.
"""
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROBE = ROOT / 'scripts/port/sdl3_probe'
WORK = ROOT / 'build/sdl3-probe'
NAMES = PROBE / 'upstream_names.txt'
SDL_VERSION = '3.4.18'
SDL_SHA256 = '9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3'
SDL_ARCHIVE = f'SDL3-{SDL_VERSION}.tar.gz'
SDL_URL = f'https://github.com/libsdl-org/SDL/releases/download/release-{SDL_VERSION}/{SDL_ARCHIVE}'
NAMES_COMMAND = "git grep -ohI -a 'SDL_[A-Za-z0-9_]*' upstream/main -- port src"
INTERNALS = ('SDL_ResetKeyboard', 'SDL_SetKeyboardFocus', 'SDL_SetMouseFocus', 'SDL_SendMouseButton')
EMSDK = Path('/emsdk/upstream')
SYSROOT = EMSDK / 'emscripten/cache/sysroot'


def run(command, **options):
    print('RUN ' + ' '.join(map(str, command)), flush=True)
    return subprocess.run(list(map(str, command)), check=True, **options)


def write_text(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(text.encode('utf-8'))


def names():
    """Every SDL identifier upstream's port and src name, a line each. A
    name ending in `_` is the stem of a family in a comment, and is left
    out; a name of SDL2's in a comment stays, and shows as missing."""
    found = subprocess.run(['git', 'grep', '-ohI', '-a', 'SDL_[A-Za-z0-9_]*', 'upstream/main', '--',
                            'port', 'src'], cwd=ROOT, check=True, capture_output=True, text=True).stdout
    listed = sorted({name for name in found.split() if not name.endswith('_')})
    commit = subprocess.run(['git', 'rev-parse', 'upstream/main'], cwd=ROOT, check=True,
                            capture_output=True, text=True).stdout.strip()
    write_text(NAMES, f'# SDL identifiers upstream names, at {commit}.\n# Written by sdl3_probe.py names: '
               f'{NAMES_COMMAND}\n' + '\n'.join(listed) + '\n')
    print(f'{NAMES.relative_to(ROOT)}: {len(listed)} names')
    return 0


def sha256(path):
    digest = hashlib.sha256()
    with path.open('rb') as data:
        for block in iter(lambda: data.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def fetch():
    """SDL3's release archive, downloaded once and checked every time."""
    archive = WORK / 'downloads' / SDL_ARCHIVE
    if not archive.is_file():
        archive.parent.mkdir(parents=True, exist_ok=True)
        print('GET ' + SDL_URL, flush=True)
        with urllib.request.urlopen(SDL_URL) as reply, archive.open('wb') as out:
            shutil.copyfileobj(reply, out)
    if sha256(archive) != SDL_SHA256:
        raise SystemExit(f'{archive} is not SDL3 {SDL_VERSION}: its SHA-256 differs from the pinned one')
    print(f'{archive.relative_to(ROOT)}: SDL3 {SDL_VERSION}, SHA-256 as pinned')
    return archive


def link_options():
    """The options the game's browser runtime is linked with, read from
    cmake/emscripten.cmake's midas_web_target so that they are the game's
    and not a copy: every -s setting of the shipped (assertions off) link,
    and the JavaScript libraries."""
    text = (ROOT / 'cmake/emscripten.cmake').read_bytes().decode('utf-8')
    body = text[text.index('function(midas_web_target target)'):]
    body = body[:body.index('endfunction()')]
    found = re.findall(r'(?<![\w-])-s[A-Z0-9_]+=[^\s)]+|(?<![\w-])-l\w+\.js', body)
    if not any(option.startswith('-sASYNCIFY=') for option in found):
        raise SystemExit('cmake/emscripten.cmake: midas_web_target has no -sASYNCIFY setting any more')
    options = [option.replace('${runtime_methods}', 'FS,callMain,ENV,IDBFS') for option in found
               if option != '-sASSERTIONS=1']
    return ['-O2', '-g2'] + options


def missing_names(headers):
    declared = set()
    for header in sorted(headers.glob('*.h')):
        declared.update(re.findall(r'\bSDL_[A-Za-z0-9_]*', header.read_bytes().decode('utf-8', 'replace')))
    listed = [line for line in NAMES.read_bytes().decode('utf-8').split() if line.startswith('SDL_')]
    return [name for name in listed if name not in declared], len(listed)


def pause_report(out):
    """What web_asyncify.py makes of the probe's link: the functions that
    are called through a pointer and can reach a pause by direct calls."""
    sys.path.insert(0, str(ROOT / 'scripts/port'))
    import web_asyncify
    wat = out / 'probe.wat'
    run([EMSDK / 'bin/wasm-dis', out / 'probe.wasm', '-o', wat])
    runtime = web_asyncify.load(wat, out / 'probe.mjs')
    wat.unlink()
    pointer = runtime.pointer_called()
    lines = [f'{len(runtime.calls)} functions, {len(runtime.reaching)} reach a pause by direct calls, '
             f'{len(pointer)} of those are called through a pointer', '']
    for function in pointer:
        lines.append(f'{function}: ' + ' > '.join(runtime.chain(function)))
        lines.append('    waits: ' + '; '.join(runtime.waits(function)))
    write_text(out / 'asyncify.txt', '\n'.join(lines) + '\n')
    print('asyncify: ' + lines[0])


def sleep_sites(source, out):
    """Every line of SDL3's sources that pauses for the page, with the
    lines before it, where its condition is."""
    found = []
    for path in sorted((source / 'src').rglob('*.[ch]')):
        lines = path.read_bytes().decode('utf-8', 'replace').splitlines()
        for at, line in enumerate(lines):
            if re.search(r'\bemscripten_sleep\s*\(|EM_ASYNC_JS|emscripten_wget', line):
                found.append(f'{path.relative_to(source)}:{at + 1}')
                found.extend('    ' + text for text in lines[max(0, at - 4):at + 1])
    write_text(out / 'sleeps.txt', '\n'.join(found) + '\n')
    print(f'sleeps: {sum(1 for line in found if not line.startswith("    "))} places in SDL3 pause for the page')


def internals(library, out):
    symbols = subprocess.run([str(EMSDK / 'bin/llvm-nm'), '--defined-only', str(library)], check=True,
                             capture_output=True, text=True).stdout
    defined = {line.split()[-1] for line in symbols.splitlines() if line.strip() and not line.endswith(':')}
    write_text(out / 'internals.txt', ''.join(f'{name}: {"defined" if name in defined else "absent"}\n'
                                              for name in INTERNALS))
    return [name for name in INTERNALS if name in defined]


def sdl_from_source(out):
    """SDL3's release built as a static library without threads, as the
    game's browser build is linked; made once and kept under OUT/prefix."""
    prefix = out / 'prefix'
    source = Path('/tmp/sdl3') / f'SDL3-{SDL_VERSION}'
    archive = Path('/work/downloads') / SDL_ARCHIVE
    if sha256(archive) != SDL_SHA256:
        raise SystemExit(f'{archive} is not the pinned SDL3 {SDL_VERSION}')
    with tarfile.open(archive) as packed:
        packed.extractall(source.parent, filter='data')
    if not (prefix / 'lib/libSDL3.a').is_file():
        run(['emcmake', 'cmake', '-S', source, '-B', '/tmp/sdl3-build', '-DCMAKE_BUILD_TYPE=Release',
             '-DSDL_SHARED=OFF', '-DSDL_STATIC=ON', '-DSDL_TESTS=OFF', '-DSDL_EXAMPLES=OFF',
             '-DSDL_PTHREADS=OFF', f'-DCMAKE_INSTALL_PREFIX={prefix}'])
        run(['cmake', '--build', '/tmp/sdl3-build', '--parallel', '4'])
        run(['cmake', '--install', '/tmp/sdl3-build'])
    return source, prefix


def web_inside(variant):
    out = Path('/work/web') / variant
    out.mkdir(parents=True, exist_ok=True)
    command = ['emcc', ROOT / 'scripts/port/sdl3_probe/probe_web.c', '-o', out / 'probe.mjs'] + link_options()
    if variant == 'port':
        run(['embuilder', 'build', 'sdl3'])
        ports = EMSDK / 'emscripten/cache/ports/sdl3'
        source = next(path for path in ports.iterdir() if path.is_dir())
        headers, library = SYSROOT / 'include/SDL3', SYSROOT / 'lib/wasm32-emscripten/libSDL3.a'
        command.append('--use-port=sdl3')
    else:
        source, prefix = sdl_from_source(out)
        headers, library = prefix / 'include/SDL3', prefix / 'lib/libSDL3.a'
        command += ['-I', prefix / 'include', library]
    for name in internals(library, out):
        command.append(f'-DPROBE_HAS_{name}=1')
    run(command)
    shutil.copyfile(PROBE / 'probe_web.html', out / 'index.html')
    pause_report(out)
    sleep_sites(source, out)
    missing, listed = missing_names(headers)
    write_text(out / 'names_missing.txt', ''.join(name + '\n' for name in missing))
    print(f'names: {len(missing)} of {listed} listed names are not declared by {variant} SDL3 headers')
    print(f'probe: {(out / "probe.wasm").stat().st_size} bytes of wasm in {out}')
    return 0


def web_outside(variant):
    if variant == 'source':
        fetch()
    image = json.loads((ROOT / 'scripts/port/web_toolchain.json').read_bytes())['image']
    (WORK / 'web').mkdir(parents=True, exist_ok=True)
    # Its own cache volume: the game's holds the pinned SDL2 port and is left as it is.
    return subprocess.run(['docker', 'run', '--rm', '--network=bridge',
                           '--mount', f'type=bind,source={ROOT},target=/src,readonly',
                           '--mount', f'type=bind,source={WORK},target=/work',
                           '--mount', 'type=volume,source=midas-sdl3-probe-6.0.13,'
                                      'target=/emsdk/upstream/emscripten/cache',
                           '-w', '/src', image, 'python3', 'scripts/port/sdl3_probe.py', 'web',
                           '--sdl', variant, '--inside']).returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('names', help='write the list of SDL names upstream uses')
    commands.add_parser('fetch', help="download and check SDL3's release archive")
    web = commands.add_parser('web', help='build the browser probe')
    web.add_argument('--sdl', choices=('port', 'source'), default='port')
    web.add_argument('--inside', action='store_true', help=argparse.SUPPRESS)
    options = parser.parse_args()
    if options.command == 'names':
        return names()
    if options.command == 'fetch':
        fetch()
        return 0
    return web_inside(options.sdl) if options.inside else web_outside(options.sdl)


if __name__ == '__main__':
    sys.exit(main())
