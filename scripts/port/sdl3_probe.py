#!/usr/bin/env python3
"""Build the SDL3 probes of UPS-000 (scripts/port/upstream_1_1_0_ups_000.md).

Upstream 1.1.0 needs SDL3 and supports it on Windows and Linux only. The
probes are small programs, none of them the game, that ask whether SDL3 can
do on the browser, the Mac and Apple TV what the fork's SDL2 code does there
today. This builds them; scripts/port/sdl3_probe/ holds their sources.

    python scripts/port/sdl3_probe.py names
    python scripts/port/sdl3_probe.py fetch
    python scripts/port/sdl3_probe.py web [--sdl port|source]
    python scripts/port/sdl3_probe.py serve [--minutes N]
    python scripts/port/sdl3_probe.py mac [--sitting [hdr]]
    python scripts/port/sdl3_probe.py tvos [--gles cmake|define] [--scene none|sdl|own] [--sitting] [--device UDID]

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

`serve` puts the built probes on this machine's network address for a set
time (two hours unless told otherwise), so that a tablet or another browser
can open them: over http, and over https with a throwaway certificate when
`openssl` is there. The page sends each line it prints back, and they are
printed here and kept in build/sdl3-probe/sitting, one file a device.

`mac` and `tvos` are run on a Mac (sdl3_probe_apple.py has their reference):
each builds the fetched release as the fork's SDL2 is built there, unpatched,
then builds its probe and runs it, the Mac's with its window never shown and
Apple TV's in the tvOS simulator. `--sitting` is the run a person works: a
window on the Mac, and on Apple TV the probe left running in the simulator
with Xcode's Device Hub opened to show it, or on the Apple TV whose UDID
`--device` gives.
Everything is written under build/sdl3-probe, which Git ignores.
"""
import argparse
import functools
import hashlib
import http.server
import json
import re
import shutil
import socket
import ssl
import subprocess
import sys
import tarfile
import threading
import time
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
REPORT_BYTES = 600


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


def lan_address():
    """This machine's address on the network its default route uses. No packet is sent."""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.connect(('192.0.2.1', 9))
        return probe.getsockname()[0]


def certificate(address):
    """A throwaway self-signed certificate for this address: an https page is a
    secure context, which a browser may ask of the gamepad API."""
    key, cert = WORK / 'serve/key.pem', WORK / f'serve/cert-{address}.pem'
    if not cert.exists():
        cert.parent.mkdir(parents=True, exist_ok=True)
        run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '7', '-keyout', key,
             '-out', cert, '-subj', '/CN=sdl3-probe', '-addext', 'extendedKeyUsage=serverAuth',
             '-addext', f'subjectAltName=IP:{address}'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return key, cert


class ProbeHandler(http.server.SimpleHTTPRequestHandler):
    """Serves the built probes and keeps the lines their pages send back."""
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map,
                      '.mjs': 'text/javascript', '.js': 'text/javascript', '.wasm': 'application/wasm'}
    seen = set()
    lock = threading.Lock()

    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()

    def log_message(self, format, *args):
        client = self.client_address[0]
        with self.lock:
            if client not in self.seen:
                self.seen.add(client)
                print(f'serve: first request from {client}', flush=True)

    def do_POST(self):
        parts = self.path.split('?')[0].strip('/').split('/')
        length = int(self.headers.get('Content-Length') or 0)
        if len(parts) != 2 or parts[1] != 'report' or not parts[0].isalnum() or not 0 < length <= REPORT_BYTES:
            self.close_connection = True
            self.send_error(400)
            return
        text = self.rfile.read(length).decode('utf-8', 'replace')
        line = ''.join(char if ' ' <= char <= '~' else ' ' for char in text)
        client = self.client_address[0]
        with self.lock:
            report = WORK / f'sitting/{client}-{parts[0]}.txt'
            report.parent.mkdir(parents=True, exist_ok=True)
            with report.open('ab') as out:
                out.write((line + '\n').encode('ascii'))
            print(f'{client} {parts[0]}: {line}', flush=True)
        self.send_response(204)
        self.end_headers()


class ProbeServer(http.server.ThreadingHTTPServer):
    """A refused certificate or a plain request on the https port is a line, not a traceback."""

    def handle_error(self, request, client_address):
        error = sys.exc_info()[1]
        if not isinstance(error, (ssl.SSLError, ConnectionError)):
            return super().handle_error(request, client_address)
        print(f'serve: {client_address[0]}: {getattr(error, "reason", None) or type(error).__name__}', flush=True)


def serve(address, port, minutes):
    built = [folder for folder in sorted((WORK / 'web').glob('*')) if (folder / 'probe.wasm').exists()]
    if not built:
        sys.exit('nothing to serve: run `sdl3_probe.py web` first')
    for folder in built:
        shutil.copyfile(PROBE / 'probe_web.html', folder / 'index.html')
    handler = functools.partial(ProbeHandler, directory=str(WORK / 'web'))
    servers = [ProbeServer((host, port), handler) for host in ('127.0.0.1', address)]
    places = [f'http://localhost:{port}', f'http://{address}:{port}']
    if shutil.which('openssl'):
        key, cert = certificate(address)
        secure = ProbeServer((address, port + 1), handler)
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(cert, key)
        # The handshake is left to each connection's own thread, so that a
        # connection a browser opens and never uses cannot hold up the rest.
        secure.socket = context.wrap_socket(secure.socket, server_side=True, do_handshake_on_connect=False)
        servers.append(secure)
        places.append(f'https://{address}:{port + 1}')
    for server in servers:
        threading.Thread(target=server.serve_forever, daemon=True).start()
    for place in places:
        print('serve: ' + ', '.join(f'{place}/{folder.name}/' for folder in built), flush=True)
    print(f'serve: for {minutes} minutes; reports are kept in {WORK / "sitting"}', flush=True)
    try:
        time.sleep(minutes * 60)
    except KeyboardInterrupt:
        pass
    for server in servers:
        server.shutdown()
    print('serve: stopped', flush=True)
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('names', help='write the list of SDL names upstream uses')
    commands.add_parser('fetch', help="download and check SDL3's release archive")
    web = commands.add_parser('web', help='build the browser probe')
    web.add_argument('--sdl', choices=('port', 'source'), default='port')
    web.add_argument('--inside', action='store_true', help=argparse.SUPPRESS)
    served = commands.add_parser('serve', help='serve the built probes on the network for a sitting')
    served.add_argument('--address', help="this machine's address on the network (found if not given)")
    served.add_argument('--port', type=int, default=8765, help='http port; https is the next one')
    served.add_argument('--minutes', type=int, default=120)
    mac = commands.add_parser('mac', help='build the Mac probe and run it hidden')
    mac.add_argument('--sitting', nargs='?', const='all', choices=('all', 'hdr'),
                     help="the owner's sitting: a window opens; `hdr` is its brightness step alone")
    tvos = commands.add_parser('tvos', help='build the Apple TV probe and run it in the simulator')
    tvos.add_argument('--gles', choices=('cmake', 'define'), default='cmake',
                      help="SDL3's CMake build as released, or with its OpenGL ES code compiled in")
    tvos.add_argument('--scene', choices=('none', 'sdl', 'own'), default='none',
                      help="the app's scene manifest: none, SDL3's delegate, or the app's own")
    tvos.add_argument('--sitting', action='store_true', help="the owner's sitting, left running")
    tvos.add_argument('--device', help="a simulator's name or UDID, or an Apple TV's UDID for a sitting there")
    tvos.add_argument('--minutes', type=float, default=10, help="how long a sitting's run is left up")
    tvos.add_argument('--build-only', action='store_true', help='build SDL3 and the app, run nothing')
    options = parser.parse_args()
    if options.command == 'names':
        return names()
    if options.command == 'fetch':
        fetch()
        return 0
    if options.command == 'serve':
        return serve(options.address or lan_address(), options.port, options.minutes)
    if options.command in ('mac', 'tvos'):
        import sdl3_probe_apple  # beside this file; its imports need a Mac's tools only when run
        if options.command == 'mac':
            return sdl3_probe_apple.mac(fetch(), SDL_VERSION, WORK / 'mac', options.sitting, missing_names)
        return sdl3_probe_apple.tvos(fetch(), SDL_VERSION, WORK / 'tvos', options)
    return web_inside(options.sdl) if options.inside else web_outside(options.sdl)


if __name__ == '__main__':
    sys.exit(main())
