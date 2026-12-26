"""Build and run Rumble Lab (FORK-129), the macOS development build for
tuning Reload Feel live. scripts/port/rumble_lab.md is the guide.

    python scripts/port/rumble_lab.py build            # build/mac/rumble-lab
    python scripts/port/rumble_lab.py run [--refresh]  # open the lab's window
    python scripts/port/rumble_lab.py selftest         # a hidden run of one Replay

The lab is the game configured with -DGE_RUMBLE_LAB=ON in its own tree,
`build/mac/rumble-lab`, taking the options of this checkout's
`build/mac/video` tree, so the ordinary game is never touched. A lab never
reports to Sentry and is never shipped: the packaging tools refuse it.

`run` plays it from `build/mac/rumble-lab-run`, which starts as a copy of
the player's settings and saves (`~/Library/Application Support/Iron
Sights`) and is kept between runs; `--refresh` copies them again. The copy
keeps Rumble and Reload Feel on, player 1 on the controller alone (no
keyboard, mouse or mouselook in play: they belong to the panel) and the
panel's GL thread (render_thread=0). The player's own folder is only read.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import worktree_build  # noqa: E402  the main checkout, for the ROM

ROOT = Path(__file__).resolve().parents[2]
VIDEO = 'build/mac/video'
TREE = 'build/mac/rumble-lab'
RUN = 'build/mac/rumble-lab-run'
SELFTEST = 'build/mac/rumble-lab-selftest'
EXECUTABLE = 'IronSights'
PLAYER_FOLDER = Path.home()/'Library/Application Support/Iron Sights'
ROMS = ('GoldenEye 007 (U) [!].z64', 'baserom.u.z64')
MIRRORED = ('CMAKE_BUILD_TYPE', 'SDL2_MACOS_ROOT', 'CMAKE_OSX_DEPLOYMENT_TARGET')
TRUE = ('ON', 'TRUE', 'YES', 'Y', '1')
# What the lab's copy of the settings must hold, by section.
LAB_KEYS = {'display': {'render_thread': '0'},
            'input': {'rumble': '1', 'reload_feel': '1', 'p1_view': 'pad',
                      'p1_hybrid': '0', 'mouse': '0'}}


def read_cache(tree):
    """A tree's CMakeCache.txt as name -> value, without INTERNAL entries."""
    cache = {}
    for line in (tree/'CMakeCache.txt').read_text(encoding='utf-8', errors='replace').splitlines():
        name, separator, value = line.partition('=')
        if not separator or line.startswith(('#', '//')):
            continue
        key, _, kind = name.partition(':')
        if kind != 'INTERNAL':
            cache[key] = value.strip()
    return cache


def lab_options(video_cache):
    """The lab tree's CMake options: the video tree's GE_ options, build type
    and SDL root, with the lab on. Refuses a Pose Lab tree: the labs share
    the panel's hooks and are built apart."""
    if video_cache.get('GE_POSE_LAB', 'OFF').upper() in TRUE:
        raise ValueError(f'{VIDEO} is a Pose Lab tree: Rumble Lab needs an ordinary video tree')
    options = {key: value for key, value in video_cache.items()
               if key.startswith('GE_') or key in MIRRORED}
    # A video tree may have the RetroAchievements client (a release tree does since RA-005);
    # CMakeLists.txt refuses it a lab (FORK-136).
    options.update({name: 'OFF' for name in worktree_build.OPTIONAL})
    options['GE_RUMBLE_LAB'] = 'ON'
    return options


def configure_command(options):
    defines = [f'-D{key}={value}' for key, value in sorted(options.items())]
    return ['cmake', '-S', ROOT, '-B', ROOT/TREE, '-G', 'Ninja', *defines]


def lab_settings(text):
    """TEXT, a midas.ini, with LAB_KEYS set and every other line kept."""
    lines = text.splitlines()
    for section, keys in LAB_KEYS.items():
        header = f'[{section}]'
        if header not in lines:
            lines += [header]
        start = lines.index(header)+1
        end = next((i for i in range(start, len(lines)) if lines[i].startswith('[')), len(lines))
        body = [line for line in lines[start:end] if line.partition('=')[0].strip() not in keys]
        body += [f'{key}={value}' for key, value in keys.items()]
        lines[start:end] = body
    return '\n'.join(lines)+'\n'


def prepare_run(run, player_folder, refresh):
    """Make RUN the lab's data folder: a copy of PLAYER_FOLDER's settings and
    saves on the first run or with REFRESH, then the lab's settings."""
    ini = run/'midas.ini'
    if refresh or not ini.is_file():
        run.mkdir(parents=True, exist_ok=True)
        source = player_folder/'midas.ini'
        ini.write_text(source.read_text(encoding='utf-8') if source.is_file() else '', encoding='utf-8')
        saves = player_folder/'Data/Saves'
        if saves.is_dir():
            shutil.rmtree(run/'Data/Saves', ignore_errors=True)
            shutil.copytree(saves, run/'Data/Saves')
    ini.write_text(lab_settings(ini.read_text(encoding='utf-8')), encoding='utf-8')


def lab_environment(base, rom, run):
    """The game's environment for a lab run: no inherited GE_ variable."""
    env = {key: value for key, value in base.items() if not key.startswith('GE_')}
    env.update(GE_ROM=str(rom), GE_DATA_ROOT=str(Path(run).resolve()), GE_RUMBLE_LAB='1')
    return env


def selftest_settings():
    """The self-test's own midas.ini: the lab's keys, the music off so the
    click is the loudest thing on the strip."""
    return lab_settings('[display]\nmusic_volume=0\n')


def selftest_environment(base, rom, folder):
    """A hidden, silent lab run in play, which replays the click once,
    logs the strip and exits (rumble_lab_ui.cpp selftest)."""
    env = lab_environment(base, rom, folder)
    env.update(GE_RUMBLE_LAB_SELFTEST='1', GE_WINDOW_HIDDEN='1', SDL_AUDIODRIVER='dummy',
               GE_STAGE='runway', GE_STAGE_AFTER='1', GE_SKIPINTRO='1', GE_SEED='1')
    return env


def selftest_verdict(log):
    """PASS or FAIL from the game's log; None when it never judged."""
    for line in reversed(log.splitlines()):
        if 'ge: rumble-lab: selftest ' in line:
            return line.rsplit(' ', 1)[-1]
    return None


def find_rom(folders):
    for folder in folders:
        for name in ROMS:
            if (folder/name).is_file():
                return folder/name
    return None


def build():
    video = ROOT/VIDEO
    if not (video/'CMakeCache.txt').is_file():
        sys.exit(f'{video} is not configured: build the Mac video tree first (macos_plan.md)')
    subprocess.run(configure_command(lab_options(read_cache(video))), check=True)
    subprocess.run(['cmake', '--build', ROOT/TREE], check=True)


def run(refresh, rom_arg):
    game = ROOT/TREE/EXECUTABLE
    if not game.is_file():
        sys.exit(f'{game} is missing: run `rumble_lab.py build` first')
    rom = Path(rom_arg) if rom_arg else find_rom((ROOT, worktree_build.main_checkout(ROOT)))
    if rom is None or not rom.is_file():
        sys.exit('no ROM found: pass --rom')
    folder = ROOT/RUN
    prepare_run(folder, PLAYER_FOLDER, refresh)
    env = lab_environment(os.environ, rom.resolve(), folder)
    with open(folder/'game.log', 'w', encoding='utf-8') as log:
        result = subprocess.run([game], cwd=folder, env=env, stdout=log, stderr=subprocess.STDOUT)
    print(f'log: {folder/"game.log"}')
    return result.returncode


def selftest(rom_arg):
    game = ROOT/TREE/EXECUTABLE
    if not game.is_file():
        sys.exit(f'{game} is missing: run `rumble_lab.py build` first')
    rom = Path(rom_arg) if rom_arg else find_rom((ROOT, worktree_build.main_checkout(ROOT)))
    if rom is None or not rom.is_file():
        sys.exit('no ROM found: pass --rom')
    folder = ROOT/SELFTEST
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    (folder/'midas.ini').write_text(selftest_settings(), encoding='utf-8')
    env = selftest_environment(os.environ, rom.resolve(), folder)
    log_path = folder/'game.log'
    with open(log_path, 'w', encoding='utf-8') as log:
        try:
            status = subprocess.run([game], cwd=folder, env=env, stdout=log, stderr=subprocess.STDOUT,
                                    timeout=300).returncode
        except subprocess.TimeoutExpired:
            status = None
    text = log_path.read_text(encoding='utf-8', errors='replace')
    verdict = selftest_verdict(text)
    strip = [line for line in text.splitlines() if 'rumble-lab: strip' in line]
    print(strip[-1] if strip else 'no strip line')
    if status != 0 or verdict != 'PASS':
        print(f'Rumble Lab selftest FAILED (exit {status}, verdict {verdict}) - see {log_path}', file=sys.stderr)
        return 1
    print('Rumble Lab selftest PASS')
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('build')
    run_parser = commands.add_parser('run')
    run_parser.add_argument('--refresh', action='store_true', help="copy the player's settings and saves again")
    run_parser.add_argument('--rom', help='the ROM (default: the checkout or the main checkout)')
    selftest_parser = commands.add_parser('selftest')
    selftest_parser.add_argument('--rom', help='the ROM (default: the checkout or the main checkout)')
    args = parser.parse_args(argv)
    if args.command == 'build':
        build()
        return 0
    if args.command == 'selftest':
        return selftest(args.rom)
    return run(args.refresh, args.rom)


if __name__ == '__main__':
    sys.exit(main())
