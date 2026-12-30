#!/usr/bin/env python3
"""Render the hand, arm and weapon review gallery, and compare two of them.

    python scripts/port/hand_gallery.py review [--ref COMMIT]     # before and after, then the changes
    python scripts/port/hand_gallery.py generate [--executable EXE] [--out DIR]
    python scripts/port/hand_gallery.py compare BEFORE AFTER [--expect-none]

Everything lands in build/hand-gallery, which Git ignores: the pictures are rendered from the
builder's own ROM and stay local. See scripts/port/hand_gallery.md. No Python packages required."""
import argparse
import concurrent.futures
import hashlib
import html
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zlib

from pe_machine import AMD64, pe_machine  # the before build matches the after game's width
ROOT = Path(__file__).resolve().parents[2]
# Where the tool writes its galleries, capture logs and before build. Git ignores build/*.
HOME = Path('build/hand-gallery')
RECIPE = dict(version=1, width=960, height=540, seed=1, tick_hz=60, fov=90,
              background='#30343c', samples_per_case=2, independent_passes=2,
              stock_reference='Original models in the same fork camera/ADS pose; upstream has no ADS.')
WARDROBES = ('blue', 'boiler', 'jungle', 'snow', 'tuxedo', 'connery')
WEAPONS = ((4, 'pp7', 'PP7 pistol'), (8, 'ak47', 'AK47 / KF7'), (7, 'klobb', 'Klobb'))
# hip_arms is a regular hip pose with Hip-Fire Arms (FORK-075) on; stock cells
# and the PP7, which has native hands, match their regular cells. The original
# 72 regular/ADS cases keep their order and game timeline; the 36 hip_arms
# cases follow (joyPortHandGallery uses the same order).
MODES = ('regular', 'ads', 'hip_arms')
CASES = len(WARDROBES) * len(WEAPONS) * len(MODES) * 2
ICON_NAMES = [None, 'unarmed', 'knife', 'throwing_knife', 'pp7', 'pp7_silenced', 'dd44',
              'klobb', 'kf7', 'zmg', 'd5k', 'd5k_silenced', 'phantom', 'ar33', 'rcp90',
              'shotgun', 'automatic_shotgun', 'sniper_rifle', 'cougar_magnum', 'golden_gun',
              'silver_pp7', 'gold_pp7', 'laser', 'watch_laser', 'grenade_launcher', 'rocket_launcher',
              'grenade', 'timed_mine', 'proximity_mine', 'remote_mine', None, 'taser']
ICON_NAMES += ['unarmed_' + name for name in WARDROBES]
ICON_NAMES += ['tank', 'rifle_butt']
ICON_COUNT = sum(name is not None for name in ICON_NAMES[1:])
# The fixture's settings. maxfps=0 with GE_NOSLEEP lets a capture run as fast
# as it renders; GE_FIXEDTICK keeps its game time one field per frame.
FIXTURE_INI = ('[display]\nfullscreen=window\nvsync=0\nmaxfps=0\ntickhz=60\n'
    'msaa=1\nrender_thread=0\nwidescreen=1\nhfov_wide=90\nlow_res=0\nfiltering=bilinear\nfilter_2d=1\n'
    'aim_mode=1\nsight_on_screen=0\nammo_on_screen=0\nalways_crosshair=0\nweapon_hud=0\nalways_health=0\n'
    'mission_timer=0\nhit_markers=0\ndamage_indicators=0\nobjective_notifications=0\nmission_hints=0\nhip_arms=0\n'
    'music_volume=0\nsfx_volume=0\n[input]\nmouse=1\n')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def git(*args, root=ROOT):
    return subprocess.check_output(['git', '-C', str(root), *args], stderr=subprocess.PIPE)


def cases():
    return [dict(id=i, wardrobe=wardrobe, weapon=weapon, weapon_id=item, label=label,
                 mode=mode, variant=variant,
                 file=f'images/{wardrobe}/{weapon}-{mode}-{variant}.png')
            for i, (wardrobe, item, weapon, label, mode, variant) in enumerate(
                (w, item, key, label, mode, variant)
                for modes in (MODES[:2], MODES[2:]) for w in WARDROBES for item, key, label in WEAPONS
                for mode in modes for variant in ('stock', 'fork'))]


def png_chunk(kind, payload):
    return struct.pack('>I', len(payload)) + kind + payload + struct.pack('>I', zlib.crc32(kind + payload))


def png_encode(width, height, pixels, channels):
    if channels not in (3, 4) or len(pixels) != width * height * channels:
        raise ValueError('Invalid pixel dimensions')
    stride = width * channels
    raw = b''.join(b'\0' + pixels[y:y+stride] for y in range(0, len(pixels), stride))
    return (b'\x89PNG\r\n\x1a\n' + png_chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8,
            2 if channels == 3 else 6, 0, 0, 0)) + png_chunk(b'IDAT', zlib.compress(raw, 9)) + png_chunk(b'IEND', b''))


def png_decode(data):
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('Not a PNG')
    at, packed, header, ended = 8, bytearray(), None, False
    while at < len(data):
        if at + 12 > len(data):
            raise ValueError('Truncated PNG')
        size = struct.unpack_from('>I', data, at)[0]
        kind, payload = data[at+4:at+8], data[at+8:at+8+size]
        if at+12+size > len(data) or zlib.crc32(kind+payload) != struct.unpack_from('>I', data, at+8+size)[0]:
            raise ValueError('PNG checksum/length mismatch')
        if kind == b'IHDR':
            header = struct.unpack('>IIBBBBB', payload)
        elif kind == b'IDAT':
            packed.extend(payload)
        elif kind == b'IEND':
            ended = True
        else:
            raise ValueError('Unexpected PNG chunk')
        at += size+12
    if not ended or not header:
        raise ValueError('Incomplete PNG')
    width, height, depth, color, compression, filtering, interlace = header
    if not (0 < width <= 4096 and 0 < height <= 4096 and depth == 8 and color in (2, 6)
            and compression == filtering == interlace == 0):
        raise ValueError('Unsupported gallery PNG')
    channels = 3 if color == 2 else 4
    stride = width*channels+1
    decoder = zlib.decompressobj()
    raw = decoder.decompress(packed, stride*height+1)
    if len(raw) != stride*height or not decoder.eof or decoder.unused_data:
        raise ValueError('Invalid PNG data size')
    if any(raw[y] for y in range(0, len(raw), stride)):
        raise ValueError('Gallery PNG must use the canonical unfiltered encoding')
    return width, height, channels, b''.join(raw[y+1:y+stride] for y in range(0, len(raw), stride))


def bmp_pixels(path):
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b'BM':
        raise ValueError('Invalid capture: ' + str(path))
    offset = struct.unpack_from('<I', data, 10)[0]
    width, height, planes, bits, compression = struct.unpack_from('<iiHHI', data, 18)
    if width != RECIPE['width'] or abs(height) != RECIPE['height'] or planes != 1 or bits != 24 or compression:
        raise ValueError('Unexpected capture format/dimensions: ' + str(path))
    stride = (width*3+3)&~3
    if offset + stride*abs(height) > len(data):
        raise ValueError('Truncated capture')
    rows = [data[offset+y*stride:offset+y*stride+width*3] for y in range(abs(height))]
    bgr = b''.join(reversed(rows) if height > 0 else rows)
    rgb = bytearray(len(bgr))
    rgb[0::3], rgb[1::3], rgb[2::3] = bgr[2::3], bgr[1::3], bgr[0::3]
    return bytes(rgb)


def asset(path, width, height, channels, raw, root):
    target = root/path
    target.parent.mkdir(parents=True, exist_ok=True)
    data = png_encode(width, height, raw, channels)
    target.write_bytes(data)
    return dict(file=path, width=width, height=height, channels=channels,
                sha256=digest(data), pixels_sha256=digest(raw))


def hidden_window_variables(platform=sys.platform):
    """What keeps a capture's window off the screen. A Mac's game makes its window and never shows
    it, and stays a background app. Windows hides it through the process's start-up flags instead."""
    return {'GE_WINDOW_HIDDEN': '1', 'SDL_MAC_BACKGROUND_APP': '1'} if platform == 'darwin' else {}


def run_game(exe, rom, directory, cache, name, gallery=False, hidden=False):
    env = {k: v for k, v in os.environ.items() if not k.startswith('GE_')}
    env.update(GE_ROM=str(rom), GE_WINDOW='960x540', GE_NOINPUT='1', GE_SEED='1',
               GE_STAGE='runway', GE_STAGE_AFTER='1', GE_SKIPINTRO='1',
               GE_CHEATS='invuln,invis,guns', GE_ICON_CACHE_DIR=str(cache),
               GE_FRAMES='100000000' if gallery else '5',
               # Silent: the uncapped capture would otherwise play the level's
               # music and effects at many times speed on the real device.
               SDL_AUDIODRIVER='dummy')
    if gallery:
        # Unpaced: the frame cap counts the pump's retraces, which outrun the
        # game's frames, so only the timeout below bounds a stuck capture. The
        # cap was 1,000,000 until UPS-004 (FORK-148): the game with upstream
        # 1.1.0 merged pumps about twice as many retraces while it loads, and
        # on an M4 Max a capture reached the cap at 84 of its 108 views.
        env.update(GE_HAND_GALLERY='1', GE_FIXEDTICK='1', GE_NOSLEEP='1')
    else:
        env['GE_ICON_CACHE_FORCE'] = '1'
    if hidden:
        env.update(hidden_window_variables())
    flags = subprocess.CREATE_NO_WINDOW if os.name == 'nt' else 0
    startup = None
    if os.name == 'nt':
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 0
    # Keep streams separate: console printf and capture diagnostics can run
    # concurrently, and a shared file corrupts otherwise atomic stderr lines.
    engine = directory.parent/(name+'.engine.log')
    with (directory.parent/(name+'.stdout.log')).open('wb') as output, engine.open('wb') as errors:
        process = subprocess.Popen([str(exe)], cwd=directory, env=env, stdout=output, stderr=errors,
                                   creationflags=flags, startupinfo=startup)
        start, checked = time.monotonic(), set()
        try:
            while process.poll() is None:
                if time.monotonic()-start > 600:
                    raise ValueError('Capture timeout; see '+str(directory.parent))
                if gallery and engine.exists():
                    partial = engine.read_text(encoding='utf-8', errors='replace')
                    captures, pending = {}, None
                    for line in partial.splitlines():
                        match = re.search(r'hand-gallery capture case=(\d+) sample=(\d+)', line)
                        if match:
                            pending = tuple(map(int, match.groups()))
                        match = re.search(r'gfx: wrote (shot_\d+\.bmp)', line)
                        if match and pending:
                            captures[pending] = directory/match[1];pending = None
                    for case_id in range(CASES):
                        if case_id not in checked and (case_id, 1) in captures and (case_id, 2) in captures:
                            if bmp_pixels(captures[case_id, 1]) != bmp_pixels(captures[case_id, 2]):
                                raise ValueError('Non-deterministic repeated pose: '+cases()[case_id]['file'])
                            checked.add(case_id)
                            if len(checked) % 12 == 0:
                                print(f'  {name}: {len(checked)}/{CASES} cases verified', flush=True)
                time.sleep(.25)
            if process.returncode:
                raise ValueError(f'Game capture exited {process.returncode}; see {directory.parent}')
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    process.kill();process.wait()
    return engine.read_text(encoding='utf-8', errors='replace')


def capture_pass(log, directory):
    captured, pending = {}, None
    for line in log.splitlines():
        match = re.search(r'hand-gallery capture case=(\d+) sample=(\d+) item=(\d+) wardrobe=(\d+) ads=(\d+) stock=(\d+) hip=(\d+)', line)
        if match:
            if pending:
                raise ValueError('A gallery capture was skipped')
            case_id, sample, item, wardrobe, aiming, stock, hip = map(int, match.groups())
            case = cases()[case_id]
            if (item, wardrobe, aiming, stock, hip) != (case['weapon_id'], WARDROBES.index(case['wardrobe']),
                    int(case['mode']=='ads'), int(case['variant']=='stock'), int(case['mode']=='hip_arms')):
                raise ValueError('Capture does not match its matrix coordinates')
            pending = case_id, sample
        match = re.search(r'gfx: wrote (shot_\d+\.bmp)', line)
        if match and pending:
            if pending in captured:
                raise ValueError('Duplicate capture')
            captured[pending] = bmp_pixels(directory/match[1])
            pending = None
    if pending or len(captured) != 2*CASES or f'hand-gallery complete cases={CASES} samples={2*CASES}' not in log:
        raise ValueError(f'Incomplete {CASES}-case gallery; inspect local capture logs')
    for case in cases():
        if captured[case['id'], 1] != captured[case['id'], 2]:
            raise ValueError('Non-deterministic repeated pose: ' + case['file'])
    return {case['id']: captured[case['id'], 1] for case in cases()}


def cache_icons(path, root, source=ROOT):
    """The icon cache at PATH as PNGs under ROOT; SOURCE is the checkout its game was built from."""
    data = path.read_bytes()
    if data[:8] != b'MIDASICO' or len(data) < 32:
        raise ValueError('Invalid icon cache')
    version, rom, width, height, count, crc = struct.unpack_from('<6I', data, 8)
    if (width, height, count) != (512, 160, len(ICON_NAMES)) or crc != zlib.crc32(data[32:]):
        raise ValueError('Invalid icon cache dimensions/checksum')
    expected = int(re.search(r'PORT_ICON_CACHE_VERSION\s+(\d+)', (source/'port/include/port_icon_cache_format.h').read_text())[1])
    if version != expected:
        raise ValueError('Icon cache version is stale')
    result, at = [], 32
    for slot in range(count):
        if at+4 > len(data):
            raise ValueError('Truncated icon cache')
        size = struct.unpack_from('<I', data, at)[0]
        at += 4
        if size != (0 if slot == 30 else width*height*4) or at+size > len(data):
            raise ValueError('Bad icon cache slot')
        if slot and ICON_NAMES[slot]:
            result.append(dict(id=slot, name=ICON_NAMES[slot], **asset(
                f'images/icons/{slot:02d}-{ICON_NAMES[slot]}.png', width, height, 4, data[at:at+size], root)))
        at += size
    if at != len(data) or len(result) != ICON_COUNT:
        raise ValueError('Incomplete icon coverage')
    return result


def page(manifest):
    template = (ROOT/'scripts/port/hand_gallery_template.html').read_text(encoding='utf-8')
    payload = json.dumps(manifest, sort_keys=True, ensure_ascii=True, separators=(',', ':')).replace('</', '<\\/')
    return template.replace('@@MANIFEST@@', payload)


CHANGES_PAGE = 'changes.html'


def check_gallery(directory):
    """A generated gallery's manifest, after checking its coverage, pictures and page against it."""
    directory = Path(directory)
    def read(name):
        return (directory/name).read_bytes()
    manifest = json.loads(read('manifest.json'))
    if manifest.get('schema') != 3 or manifest.get('recipe') != RECIPE:
        raise ValueError(f"{directory} was made by another version of this tool; generate it again")
    if not manifest.get('repeat_verified') or not manifest.get('independent_pass_verified'):
        raise ValueError('Unverified render determinism')
    if [{k: row[k] for k in case} for row, case in zip(manifest['cases'], cases())] != cases() or len(manifest['cases']) != CASES:
        raise ValueError('Matrix coordinates/coverage changed')
    if [(row['id'], row['name']) for row in manifest['icons']] != [(i, name) for i, name in enumerate(ICON_NAMES) if i and name]:
        raise ValueError('Icon coverage changed')
    for row in manifest['cases']:
        if (row['width'], row['height'], row['channels']) != (RECIPE['width'], RECIPE['height'], 3):
            raise ValueError('Wrong matrix capture dimensions')
    for row in manifest['icons']:
        if row['file'] != f"images/icons/{row['id']:02d}-{row['name']}.png" or (row['width'], row['height'], row['channels']) != (512, 160, 4):
            raise ValueError('Wrong icon path/dimensions')
    expected_files = {'index.html', 'manifest.json'}
    for row in manifest['cases'] + manifest['icons']:
        name = row['file']
        path = PurePosixPath(name)
        if path.is_absolute() or '..' in path.parts or '\\' in name or not name.startswith('images/') or path.suffix != '.png':
            raise ValueError('Unsafe gallery image path')
        data = read(name)
        width, height, channels, pixels = png_decode(data)
        if (width, height, channels) != (row['width'], row['height'], row['channels']) or digest(data) != row['sha256'] or digest(pixels) != row['pixels_sha256']:
            raise ValueError('Gallery image mismatch: '+name)
        expected_files.add(name)
    if read('index.html').decode('utf-8') != page(manifest):
        raise ValueError('Generated HTML does not match template/manifest')
    # compare writes its changes page into the after gallery.
    found = {p.relative_to(directory).as_posix() for p in directory.rglob('*') if p.is_file()} - {CHANGES_PAGE}
    if found != expected_files:
        raise ValueError('Unexpected/missing gallery files: '+str(sorted(found ^ expected_files)))
    return manifest


CHANGES_STYLE = ('body{margin:24px;background:#16181d;color:#e8eaf0;font:15px system-ui,sans-serif}'
                 'section{margin:0 0 32px}h2{font-size:15px;font-weight:600}'
                 '.pair{display:flex;gap:12px;flex-wrap:wrap}figure{margin:0;flex:1 1 420px}'
                 'img{display:block;max-width:100%;background:#30343c}figcaption{color:#9aa0ae;margin-top:4px}')


def picture_link(target, folder):
    """How a page in FOLDER names the picture TARGET: relative, or a file URL across drives."""
    try:
        return Path(os.path.relpath(target, folder)).as_posix()
    except ValueError:
        return Path(target).resolve().as_uri()


def changes_page(before, after, changed, total):
    sections = ''.join(
        f'<section><h2>{html.escape(name)}</h2><div class="pair">'
        f'<figure><img src="{html.escape(picture_link(before/name, after))}" alt="Before"><figcaption>Before</figcaption></figure>'
        f'<figure><img src="{html.escape(name)}" alt="After"><figcaption>After</figcaption></figure>'
        '</div></section>\n' for name in changed)
    summary = f'{len(changed)} of {total} cells changed.' if changed else f'No cell changed ({total} compared).'
    return ('<!doctype html>\n<html lang="en"><head><meta charset="utf-8"><title>Hand gallery changes</title>'
            f'<style>{CHANGES_STYLE}</style></head><body>\n<h1>Hand gallery changes</h1>\n<p>{summary}</p>\n'
            f'{sections}</body></html>\n')


def compare(before, after):
    """The cells whose pixels differ between two galleries from one renderer, in the matrix's order.
    Writes AFTER/changes.html, each changed cell before and after."""
    before, after = Path(before), Path(after)
    old, new = check_gallery(before), check_gallery(after)
    if old['renderer'] != new['renderer']:
        raise ValueError(f"The galleries come from different renderers ({old['renderer'].get('renderer')} and "
                         f"{new['renderer'].get('renderer')}). Two machines' pictures differ a little in every "
                         'cell, so compare two galleries made on one machine')
    was = {row['file']: row['pixels_sha256'] for row in old['cases']+old['icons']}
    now = {row['file']: row['pixels_sha256'] for row in new['cases']+new['icons']}
    changed = [name for name in now if was[name] != now[name]]
    (after/CHANGES_PAGE).write_text(changes_page(before, after, changed, len(now)), encoding='utf-8', newline='\n')
    print(f'Changed cells: {len(changed)} of {len(now)}', flush=True)
    for name in changed:
        print('  '+name)
    print('Changes page: '+str(after/CHANGES_PAGE), flush=True)
    return changed


def default_tree(root):
    """The video build tree and game name `generate` builds and captures when given no executable."""
    if os.name == 'nt':
        return root/'build_win', 'IronSights.exe'
    return root/('build/mac/video' if sys.platform == 'darwin' else 'build_pc_video'), 'IronSights'


def build(root, work):
    tree, game = default_tree(root)
    if os.name == 'nt':
        player = str((root/'build_win/IronSights.exe').resolve()).replace("'", "''")
        check = subprocess.run(['powershell', '-NoProfile', '-Command',
            "$active = @(Get-Process IronSights -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq '"+player+"' }); if ($active.Count) { exit 1 }"],
            capture_output=True, timeout=30)
        if check.returncode:
            raise ValueError('Player executable is running or could not be checked. Build separately and use generate --executable <isolated exe>.')
    configured = git('config', '--get', 'midas.galleryBuild', root=root).decode().strip() if subprocess.run(
        ['git', '-C', str(root), 'config', '--get', 'midas.galleryBuild'], capture_output=True).returncode == 0 else ''
    if configured:
        command = json.loads(configured)
    elif os.name == 'nt':
        command = ['docker', 'run', '--rm', '-v', str(root.as_posix())+':/home/dev/project',
                   '-w', '/home/dev/project', 'goldeneye-ups', 'cmake', '--build', 'build_win', '-j8']
    else:
        command = ['cmake', '--build', str(tree), '-j8']
    if not isinstance(command, list) or not command or not all(isinstance(x, str) for x in command):
        raise ValueError('midas.galleryBuild must be a JSON argv array')
    print('Building current rendering inputs...', flush=True)
    with (work/'build.log').open('wb') as log:
        subprocess.run(command, cwd=root, stdout=log, stderr=log, check=True, timeout=1200)
    return tree/game


def rom_path(root):
    """The builder's own ROM: the file GE_ROM names, else baserom.u.z64 in the repository root."""
    named = os.environ.get('GE_ROM')
    rom = Path(named) if named else root/'baserom.u.z64'
    if not rom.is_file():
        raise ValueError('Rendering needs your own ROM: set GE_ROM to it, or put baserom.u.z64 in the repository root')
    return rom


def destination_for(root, out):
    """Where `generate` writes: OUT, else the ignored build/hand-gallery/current."""
    return Path(out) if out else root/HOME/'current'


def replaceable(destination):
    """Raises unless DESTINATION is absent, empty or an earlier gallery: generate replaces it whole."""
    if destination.is_dir() and any(destination.iterdir()) and not (destination/'manifest.json').is_file():
        raise ValueError(f'{destination} is not a gallery; it has not been replaced')


def generate(root=ROOT, executable=None, out=None, source=None):
    """Renders the gallery with EXECUTABLE (default: this checkout's video build, rebuilt first) into
    OUT and returns that folder. SOURCE is the checkout an executable from another commit was built
    from (default: this one)."""
    rom = rom_path(root)
    destination = destination_for(root, out).resolve()
    replaceable(destination)
    (root/HOME).mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix='work-', dir=root/HOME))
    print('Local capture logs: '+str(work), flush=True)
    exe = Path(executable).resolve(strict=True) if executable else build(root, work)
    # The icon run and both render passes are independent game processes, so
    # they run side by side, each in its own folder with its own icon cache.
    games = {}
    for name in ('icons', 'pass-1', 'pass-2'):
        game = work/('game-'+name)
        game.mkdir()
        shutil.copy2(exe, game/exe.name)
        for dll in exe.parent.glob('*.dll'):
            shutil.copy2(dll, game/dll.name)
        (game/'midas.ini').write_text(FIXTURE_INI, encoding='utf-8')
        games[name] = game
    output = work/'published'
    output.mkdir()
    try:
        print(f'Rendering all {ICON_COUNT} native icons and capturing {CASES} cases (two samples each) '
              'in two independent passes, side by side...', flush=True)
        with concurrent.futures.ThreadPoolExecutor(max_workers=len(games)) as pool:
            runs = {name: pool.submit(run_game, game/exe.name, rom, game, work/('cache-'+name), name, name != 'icons', True)
                    for name, game in games.items()}
            log = runs['pass-1'].result()
            log2 = runs['pass-2'].result()
            runs['icons'].result()
        icons = cache_icons(next((work/'cache-icons').glob('*.cache')), output, Path(source) if source else root)
        first = capture_pass(log, games['pass-1'])
        second = capture_pass(log2, games['pass-2'])
        for case in cases():
            if first[case['id']] != second[case['id']]:
                raise ValueError('Independent render passes differ: '+case['file'])
        rows = [dict(case, **asset(case['file'], RECIPE['width'], RECIPE['height'], 3,
                                 first[case['id']], output)) for case in cases()]
        renderer = {}
        for line in (log + (work/'pass-1.stdout.log').read_text(errors='replace')).splitlines():
            match = re.search(r'\bGL:\s*(version|vendor|renderer):\s*(.*)', line, re.I)
            if match:
                renderer[match[1].lower()] = match[2].strip()
        if set(renderer) != {'version', 'vendor', 'renderer'}:
            raise ValueError('Renderer identity missing from capture logs')
        manifest = dict(schema=3, recipe=RECIPE, rom_sha256=digest(rom.read_bytes()), renderer=renderer,
                        repeat_verified=True, independent_pass_verified=True, cases=rows, icons=icons)
        (output/'manifest.json').write_text(json.dumps(manifest, indent=2, sort_keys=True)+'\n', encoding='utf-8', newline='\n')
        (output/'index.html').write_text(page(manifest), encoding='utf-8', newline='\n')
        check_gallery(output)
        # Publish only after both complete passes and the icon repeat checks succeed.
        if destination.exists():
            shutil.rmtree(destination)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(output), str(destination))
    finally:
        for game in games.values():
            (game/exe.name).unlink(missing_ok=True)
    # The raw captures are hundreds of megabytes; a failed run keeps them for its logs.
    shutil.rmtree(work)
    print(f'Gallery ready: {destination / "index.html"}', flush=True)
    return destination


def tree_options(cache):
    """The CMake arguments that give another tree the generator, build type and GE_ options of the
    tree whose CMakeCache.txt text is CACHE. Compilers, SDKs and library paths are left for CMake
    to find again, and its internal entries are not options."""
    generator, options = [], []
    for line in cache.splitlines():
        match = re.match(r'([A-Za-z0-9_]+):([A-Z]+)=(.*)', line)
        if not match:
            continue
        key, kind, value = match.groups()
        if key == 'CMAKE_GENERATOR':
            generator = ['-G', value]
        elif kind in ('BOOL', 'STRING') and (key == 'CMAKE_BUILD_TYPE' or key.startswith('GE_')):
            options.append(f'-D{key}={value}')
    return generator + options


def before_build(root, commit, after_exe):
    """(executable, source folder) of COMMIT built in its own tree, as AFTER_EXE's tree is built.
    Windows builds it with the benchmark suite's stock.py, in the project's container."""
    sys.path.insert(0, str(root/'scripts/port/bench'))
    import stock
    if os.name == 'nt':
        arch = 'x64' if pe_machine(after_exe) == AMD64 else 'x86'
        subprocess.run([sys.executable, str(root/'scripts/port/bench/stock.py'), '--ref', commit,
                        '--name', 'gallery-before', '--arch', arch], cwd=root, check=True, timeout=3600)
        tree = root/'build_win/bench-gallery-before'
        return tree/'build'/after_exe.name, tree/'src'
    work = root/HOME/'before-build'
    source, tree, marker = work/'src', work/'build', work/'src'/stock.REF_MARKER
    if not marker.is_file() or marker.read_text(encoding='utf-8').strip() != commit:
        shutil.rmtree(work, ignore_errors=True)
        work.mkdir(parents=True)
        stock.export_source(commit, source)
        stock.copy_ignored_assets(source)
    options = tree_options((after_exe.parent/'CMakeCache.txt').read_text(encoding='utf-8'))
    try:
        with (work/'build.log').open('wb') as log:
            subprocess.run(['cmake', '-S', str(source), '-B', str(tree), *options], stdout=log, stderr=log,
                           check=True, timeout=900)
            subprocess.run(['cmake', '--build', str(tree), '-j8'], stdout=log, stderr=log, check=True, timeout=3600)
    except subprocess.CalledProcessError as error:
        raise ValueError(f"{commit[:9]} does not build here; see {work/'build.log'}. Build it another way and "
                         'use generate --executable and compare') from error
    return tree/after_exe.name, source


def review(root=ROOT, ref='HEAD', executable=None):
    """Renders the gallery from REF and from this checkout as it stands, on this machine, and
    returns the cells that changed. With the default REF that is what uncommitted work changes."""
    commit = git('rev-parse', '--verify', ref+'^{commit}', root=root).decode().strip()
    home = root/HOME
    home.mkdir(parents=True, exist_ok=True)
    after_exe = Path(executable).resolve(strict=True) if executable else build(root, home)
    print(f'Building {commit[:9]} for the before pictures...', flush=True)
    before_exe, source = before_build(root, commit, after_exe)
    before = generate(root, before_exe, home/'before', source)
    after = generate(root, after_exe, home/'after')
    return compare(before, after)


def install_hook(root=ROOT):
    result = subprocess.run(['git', '-C', str(root), 'config', '--get', 'core.hooksPath'], capture_output=True, text=True)
    if result.returncode == 0 and result.stdout.strip() != '.githooks':
        raise ValueError('Existing core.hooksPath is configured; integrate the repository hooks there instead of replacing it')
    native = root/'.git/hooks/pre-commit'
    if result.returncode and native.exists():
        raise ValueError('An existing pre-commit hook needs integration; it has not been overwritten')
    # The hooks read their Python from this setting; its name dates from the gallery gate.
    subprocess.run(['git', '-C', str(root), 'config', 'midas.galleryPython', sys.executable], check=True)
    subprocess.run(['git', '-C', str(root), 'config', 'core.hooksPath', '.githooks'], check=True)
    print('Installed the repository hooks for this clone.')


def main(argv=None, root=ROOT):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('command', choices=('generate', 'compare', 'review', 'install-hook', 'pre-commit'))
    parser.add_argument('galleries', nargs='*', type=Path, help='compare: the BEFORE and AFTER gallery folders')
    parser.add_argument('--executable', type=Path, help='generate, review: an already built game to capture; nothing is rebuilt')
    parser.add_argument('--out', type=Path, help='generate: the folder to write (default: build/hand-gallery/current)')
    parser.add_argument('--ref', default='HEAD', help='review: the commit the before pictures are built from (default: HEAD)')
    parser.add_argument('--expect-none', action='store_true', help='compare, review: exit 1 when any cell changed')
    args = parser.parse_args(argv)
    if args.command == 'pre-commit':
        # The gate's hook ended with this call. A clone's worktrees share one checkout's hook file
        # (core.hooksPath), so a hook from before the gate was retired can still run against this tool.
        print('Hand gallery: nothing gates a commit since 2026-12-20 (scripts/port/hand_gallery.md).')
        return 0
    if len(args.galleries) != (2 if args.command == 'compare' else 0):
        parser.error('compare takes the BEFORE and AFTER gallery folders; no other command takes folders')
    try:
        changed = []
        if args.command == 'generate':
            generate(root, args.executable, args.out)
        elif args.command == 'compare':
            changed = compare(*args.galleries)
        elif args.command == 'review':
            changed = review(root, args.ref, args.executable)
        else:
            install_hook(root)
    except (ValueError, OSError, KeyError, IndexError, StopIteration, subprocess.SubprocessError) as error:
        print('Hand gallery: '+str(error), file=sys.stderr)
        return 1
    return 1 if args.expect_none and changed else 0


if __name__ == '__main__':
    sys.exit(main())
