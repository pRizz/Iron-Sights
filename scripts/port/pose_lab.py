"""Build and run Pose Lab (FORK-113), the development build for placing the
first-person gun, hands and arms. scripts/port/pose_lab.md is the guide.

    python scripts/port/pose_lab.py build     # build_win/pose-lab, in the goldeneye image
    python scripts/port/pose_lab.py run       # open the lab's window
    python scripts/port/pose_lab.py png       # the run folder's pictures as PNG
    python scripts/port/pose_lab.py selftest  # a hidden run that checks the lab itself

The lab is the game configured with -DGE_POSE_LAB=ON in its own tree,
`build_win/pose-lab` of this checkout, so the player's executable in
`build_win` is never touched and the lab can be built while a game runs. It
takes the main tree's build options, without Sentry: a lab never reports.

`run` plays it in `build_win/pose-lab-run` with its own settings, on the
review gallery's still scene, silent and without game input: the mouse and
keyboard belong to the panel. The folder keeps the export file
(pose-lab-export.json), the pictures (pose_*.bmp) and the log between runs;
the executable copy in it is removed when the window closes. Windows only
for now; the ROM is `baserom.u.z64` in this checkout or the main one.
"""
import argparse
import os
from pathlib import Path
import shlex
import shutil
import struct
import subprocess
import sys
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import worktree_build  # noqa: E402  the container, the main tree's options, the commit stamp

ROOT = Path(__file__).resolve().parents[2]
TREE = 'build_win/pose-lab'
RUN = 'build_win/pose-lab-run'
SELFTEST = 'build_win/pose-lab-selftest'
EXPORT = 'pose-lab-export.json'
ROM = 'baserom.u.z64'
SKIPPED_OPTIONS = ('MIDAS_SENTRY_INCLUDE_DIR', 'MIDAS_SENTRY_DSN')
# The gallery's still fixture, shown at the display's pace. The render thread
# is off: the panel draws on the thread that owns the GL context.
SETTINGS = ('[display]\nfullscreen=window\nvsync=1\nmaxfps=60\ntickhz=60\n'
    'msaa=1\nrender_thread=0\nwidescreen=1\nhfov_wide=90\nlow_res=0\nfiltering=bilinear\nfilter_2d=1\n'
    'aim_mode=1\nsight_on_screen=0\nammo_on_screen=0\nalways_crosshair=0\nweapon_hud=0\nalways_health=0\n'
    'mission_timer=0\nhit_markers=0\ndamage_indicators=0\nobjective_notifications=0\nmission_hints=0\nhip_arms=0\n'
    'music_volume=0\nsfx_volume=0\n[input]\nmouse=0\n')


def lab_options(main_cache):
    """The lab tree's CMake options: the main tree's, without Sentry, with the lab on and without
    the RetroAchievements client, which a main tree may have since RA-005 and CMakeLists.txt
    refuses a lab (FORK-136)."""
    options = {key: value for key, value in worktree_build.mirrored_options(main_cache).items()
               if key not in SKIPPED_OPTIONS}
    options.update({name: 'OFF' for name in worktree_build.OPTIONAL})
    options['GE_POSE_LAB'] = 'ON'
    return options


def container_command(options, configure):
    """The shell line run in the container; output goes to the tree's build.log."""
    steps = []
    if configure:
        defines = ' '.join(shlex.quote(f'-D{key}={value}') for key, value in sorted(options.items()))
        steps.append(f'cmake -S . -B {TREE} {defines}')
    steps.append(f'cmake --build {TREE} -j"$(nproc)"')
    return f'mkdir -p {TREE} && (' + ' && '.join(steps) + f') > {TREE}/build.log 2>&1'


def lab_environment(base, rom, run):
    """The game's environment for a lab run: no inherited GE_ variable."""
    env = {key: value for key, value in base.items() if not key.startswith('GE_')}
    env.update(GE_ROM=str(rom), GE_WINDOW='1600x900', GE_NOINPUT='1', GE_SEED='1',
               GE_STAGE='runway', GE_STAGE_AFTER='1', GE_SKIPINTRO='1', GE_CHEATS='invuln,invis,guns',
               GE_ICON_CACHE_DIR=str(run/'icon-cache'), GE_POSE_LAB='1', GE_POSE_LAB_FILE=EXPORT,
               SDL_AUDIODRIVER='dummy')
    return env


def find_rom(root, main):
    for folder in (root, main):
        if (folder/ROM).is_file():
            return folder/ROM
    return None


def bmp_to_png(data):
    """A 24-bit uncompressed BMP as PNG bytes."""
    if len(data) < 54 or data[:2] != b'BM':
        raise ValueError('not a BMP')
    offset = struct.unpack_from('<I', data, 10)[0]
    width, height, planes, bits, compression = struct.unpack_from('<iiHHI', data, 18)
    if planes != 1 or bits != 24 or compression or width <= 0 or height == 0:
        raise ValueError('not a 24-bit uncompressed BMP')
    stride = (width*3+3) & ~3
    if offset+stride*abs(height) > len(data):
        raise ValueError('truncated BMP')
    rows = [data[offset+y*stride:offset+y*stride+width*3] for y in range(abs(height))]
    if height > 0:
        rows.reverse()
    raw = bytearray()
    for row in rows:
        rgb = bytearray(row)
        rgb[0::3], rgb[2::3] = row[2::3], row[0::3]
        raw += b'\0'+rgb

    def chunk(kind, body):
        return struct.pack('>I', len(body))+kind+body+struct.pack('>I', zlib.crc32(kind+body))
    header = struct.pack('>IIBBBBB', width, abs(height), 8, 2, 0, 0, 0)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', header)+chunk(b'IDAT', zlib.compress(bytes(raw), 9))+chunk(b'IEND', b'')


def build(root, main):
    tree = root/TREE
    main_cache = main/'build_win'/'CMakeCache.txt'
    if not main_cache.is_file():
        print('no main build tree to take options from:', main_cache, file=sys.stderr)
        return 1
    options = lab_options(worktree_build.parse_cache(main_cache.read_text(encoding='utf-8')))
    cache_path = tree/'CMakeCache.txt'
    tree_cache = worktree_build.parse_cache(cache_path.read_text(encoding='utf-8')) if cache_path.is_file() else None
    configure = worktree_build.needs_configure(options, tree_cache)
    identity = worktree_build.host_identity(root)
    print(f'building Pose Lab at {identity["MIDAS_HOST_COMMIT"][:9]}'
          f'{" (dirty)" if identity["MIDAS_HOST_DIRTY"] == "1" else ""} in {tree}{"; configuring" if configure else ""}')
    (root/'build_win').mkdir(exist_ok=True)
    main_build = main/'build_win' if root != main else None
    result = subprocess.run(worktree_build.docker_args(root, main_build, identity, container_command(options, configure)))
    log = tree/'build.log'
    if result.returncode != 0 or not (tree/worktree_build.GAME).is_file():
        lines = log.read_text(encoding='utf-8', errors='replace').splitlines() if log.is_file() else []
        print('\n'.join(lines[-30:]), file=sys.stderr)
        print('build failed; see', log, file=sys.stderr)
        return 1
    print('built', tree/worktree_build.GAME)
    return 0


def play(root, main, folder, extra_env, hidden=False, timeout=None):
    """Run the lab in FOLDER with a copy of its executable, removed afterwards. Returns its exit
    status, or None when it could not start."""
    exe = root/TREE/worktree_build.GAME
    if not exe.is_file():
        print('no lab executable; run: python scripts/port/pose_lab.py build', file=sys.stderr)
        return None
    rom = find_rom(root, main)
    if rom is None:
        print(f'no {ROM} in {root} or {main}', file=sys.stderr)
        return None
    folder.mkdir(parents=True, exist_ok=True)
    copies = [exe, *exe.parent.glob('*.dll')]
    for source in copies:
        shutil.copy2(source, folder/source.name)
    if not (folder/'midas.ini').is_file():
        (folder/'midas.ini').write_text(SETTINGS, encoding='utf-8')
    env = lab_environment(os.environ, rom, folder)
    env.update(extra_env)
    flags, startup = 0, None
    if hidden and os.name == 'nt':
        flags = subprocess.CREATE_NO_WINDOW
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 0
    try:
        with (folder/'pose-lab.log').open('wb') as log:
            return subprocess.run([str(folder/exe.name)], cwd=folder, env=env, stdout=log, stderr=subprocess.STDOUT,
                                  creationflags=flags, startupinfo=startup, timeout=timeout).returncode
    except subprocess.TimeoutExpired:
        print('the lab did not finish in', timeout, 'seconds', file=sys.stderr)
        return 124
    finally:
        for source in copies:
            (folder/source.name).unlink(missing_ok=True)


def run(root, main, extra_env):
    print('Pose Lab is opening; its export goes to', root/RUN/EXPORT)
    status = play(root, main, root/RUN, extra_env)
    return 1 if status is None else status


def selftest(root, main):
    """A hidden run of the lab's own check (GE_POSE_LAB_SELFTEST), in a folder of its own."""
    folder = root/SELFTEST
    if folder.is_dir():
        shutil.rmtree(folder)
    status = play(root, main, folder, {'GE_POSE_LAB_SELFTEST': '1'}, hidden=True, timeout=180)
    if status is None:
        return 1
    log = (folder/'pose-lab.log').read_text(encoding='utf-8', errors='replace')
    verdict = [line for line in log.splitlines()
               if 'pose-lab: selftest PASS' in line or 'pose-lab: selftest FAIL' in line]
    pictures = sorted(folder.glob('pose_*.bmp'))
    problems = []
    if status != 0 or not verdict or 'selftest PASS' not in verdict[-1]:
        problems.append(f'exit status {status}; {verdict[-1] if verdict else "no verdict in the log"}')
    turned = [picture for picture in pictures if '_orbit_' in picture.name]
    if len(pictures) != 4 or len(turned) != 1:
        problems.append(f'{len(pictures)} pictures with {len(turned)} from the orbit camera, not 4 with 1')
    else:
        if pictures[0].read_bytes() == pictures[1].read_bytes():
            problems.append('the changed hip fit drew the same picture as the game\'s own')
        if turned[0].read_bytes() == pictures[2].read_bytes():
            problems.append('the orbit camera drew the same picture as the player\'s view')
    for name in ('pose-lab-panel.bmp', *[picture.name for picture in pictures]):
        (folder/name).with_suffix('.png').write_bytes(bmp_to_png((folder/name).read_bytes()))
    if problems:
        print('Pose Lab selftest FAILED:', '; '.join(problems), '- see', folder, file=sys.stderr)
        return 1
    print('Pose Lab selftest PASS; pictures in', folder)
    return 0


def png(root):
    folder = root/RUN
    written = 0
    for picture in sorted(folder.glob('pose_*.bmp')):
        target = picture.with_suffix('.png')
        if target.is_file() and target.stat().st_mtime >= picture.stat().st_mtime:
            continue
        target.write_bytes(bmp_to_png(picture.read_bytes()))
        print('wrote', target)
        written += 1
    print(f'{written} converted in {folder}')
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('build', help='build the lab executable in build_win/pose-lab')
    runner = commands.add_parser('run', help='open the lab')
    runner.add_argument('--env', action='append', default=[], metavar='NAME=VALUE',
                        help='an extra variable for the game, such as GE_POSE_LAB_SCALE=1.5')
    commands.add_parser('png', help="convert the run folder's pose_*.bmp pictures to PNG")
    commands.add_parser('selftest', help="a hidden run of the lab's own check; pictures go to build_win/pose-lab-selftest")
    args = parser.parse_args()
    main_root = worktree_build.main_checkout(ROOT).resolve()
    if args.command == 'png':
        return png(ROOT)
    if os.name != 'nt':
        parser.error('the lab builds and runs the Windows game; on another system configure a video '
                     'tree with -DGE_POSE_LAB=ON and start it with GE_POSE_LAB=1')
    if args.command == 'build':
        return build(ROOT, main_root)
    if args.command == 'selftest':
        return selftest(ROOT, main_root)
    extra = {}
    for pair in args.env:
        name, separator, value = pair.partition('=')
        if not separator or not name:
            parser.error('--env takes NAME=VALUE')
        extra[name] = value
    return run(ROOT, main_root, extra)


if __name__ == '__main__':
    sys.exit(main())
