"""Build this checkout's Windows game in its own build tree, and optionally
install it as the main checkout's player executable (FORK-102).

Every checkout builds into its own `build_win`: a linked worktree into the
worktree's folder, the main checkout into the main one. Make compares file
times, not contents or checkouts, so two checkouts sharing one tree link each
other's newer objects; on 2026-11-29 a Reload Speed object from another
session's branch made weapon switches and fire delays vanish in play.

    python scripts/port/worktree_build.py              # build build_win here
    python scripts/port/worktree_build.py --install    # and install it
    python scripts/port/worktree_build.py --define GE_RA_TEST=ON

A worktree's tree is configured with the main tree's CMake options (build
type, toolchain, GE_*, SDL3 root, Sentry), so both build the same game; a
path inside the main `build_win` (the Sentry headers) is read through a
read-only mount. The container's Git cannot open a linked worktree, so the
host reads the commit, branch, build number and dirty flag and passes them to
build_info.py (MIDAS_HOST_*), and About / Build Info names the real commit.

--define NAME=VALUE (repeatable) sets one of the switches the main tree does
not carry (OPTIONAL: RetroAchievements and its test and study builds,
FORK-136). A build that does not name one gets it as the releases have it
(RELEASED: the client on since RA-005, the test and study switches off), so
a tree never keeps a test switch by accident, and --install then says which
the installed game was built with. --define GE_RETROACHIEVEMENTS=OFF builds
the game without the client.

A tree last built from another checkout, or from an unrecorded one, is built
with --clean-first; `midas-build-source.txt` in the tree records the checkout.

--install copies the executable and the files the build places beside it into
the main `build_win`, leaving settings, saves, packs and the Sentry runtime
alone. It refuses while a game runs from there. Windows only; the build runs
in the goldeneye-ups image (README: Building; the branch's name, FORK-148).
"""
import argparse
import filecmp
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
CONTAINER_ROOT = '/home/dev/project'
CONTAINER_BUILD = CONTAINER_ROOT + '/build_win'
MAIN_MOUNT = '/home/dev/main-build'
SOURCE_MARKER = 'midas-build-source.txt'
MIRRORED = ('CMAKE_BUILD_TYPE', 'CMAKE_TOOLCHAIN_FILE', 'CMAKE_C_FLAGS', 'CMAKE_CXX_FLAGS',
            'SDL3_MINGW_ROOT', 'MIDAS_SENTRY_INCLUDE_DIR', 'MIDAS_SENTRY_DSN')
# What the build writes beside the game (CMakeLists.txt's POST_BUILD copies and link map).
INSTALLED = ('IronSights.exe', 'ProjectMidas.map', 'SDL3.dll', 'gamecontrollerdb.txt',
             'gamecontrollerdefault.txt', 'midas_ini_help.txt', 'Data/shaders_base.txt')
GAME = 'IronSights.exe'
# Switches --define may set; a build that does not name one gets the releases' value for it.
OPTIONAL = ('GE_RETROACHIEVEMENTS', 'GE_RA_TEST', 'GE_RA_STUDY')
# What the release trees are configured with (windows-release.yml, linux_build.py,
# macos_build.py): the client since RA-005; any switch not here is OFF.
RELEASED = {'GE_RETROACHIEVEMENTS': 'ON'}


def git(root, *args):
    return subprocess.run(['git', '-C', str(root), *args], capture_output=True, text=True,
                          check=True).stdout.strip()


def main_checkout(root):
    """The main checkout of ROOT's repository: ROOT itself unless ROOT is a linked worktree."""
    return Path(git(root, 'rev-parse', '--path-format=absolute', '--git-common-dir')).parent


def parse_cache(text):
    """CMakeCache.txt's KEY:TYPE=VALUE entries as {KEY: VALUE}."""
    entries = {}
    for line in text.splitlines():
        if not line or line[0] in '#/' or '=' not in line or ':' not in line.split('=', 1)[0]:
            continue
        key, value = line.split('=', 1)
        entries[key.split(':', 1)[0]] = value
    return entries


def mirrored_options(main_cache):
    """The main tree's options a worktree's tree takes, with paths inside the main build_win
    moved to its read-only mount."""
    options = {}
    for key, value in main_cache.items():
        if key not in MIRRORED and not key.startswith('GE_'):
            continue
        if value == CONTAINER_BUILD or value.startswith(CONTAINER_BUILD + '/'):
            value = MAIN_MOUNT + value[len(CONTAINER_BUILD):]
        options[key] = value
    return options


def with_defines(options, defines):
    """OPTIONS with every OPTIONAL switch set: to its --define value, else as the releases have
    it (RELEASED, or OFF). A --define of anything else is refused (ValueError)."""
    result = dict(options)
    result.update({name: RELEASED.get(name, 'OFF') for name in OPTIONAL})
    for define in defines:
        name, separator, value = define.partition('=')
        if name not in OPTIONAL or not separator or not value:
            raise ValueError(f'--define takes NAME=VALUE for one of {", ".join(OPTIONAL)}: {define}')
        result[name] = value
    return result


def needs_configure(options, tree_cache):
    """Whether the tree lacks a cache or holds other values for the mirrored options."""
    return tree_cache is None or any(tree_cache.get(key) != value for key, value in options.items())


def needs_clean(tree_has_cache, recorded_source, root):
    """Whether objects in the tree may come from another checkout."""
    return tree_has_cache and recorded_source != str(root)


def host_identity(root):
    """build_info.py's MIDAS_HOST_* variables, read by the host's Git."""
    shallow = git(root, 'rev-parse', '--is-shallow-repository') == 'true'
    return {'MIDAS_HOST_COMMIT': git(root, 'rev-parse', 'HEAD'),
            'MIDAS_HOST_BRANCH': git(root, 'branch', '--show-current'),
            'MIDAS_HOST_BUILD_NUMBER': '0' if shallow else git(root, 'rev-list', '--count', 'HEAD'),
            'MIDAS_HOST_DIRTY': '1' if git(root, 'status', '--porcelain', '--untracked-files=normal') else '0'}


def container_command(options, configure, clean):
    """The shell line run in the container; output goes to build_win/build.log."""
    steps = []
    if configure:
        defines = ' '.join(shlex.quote(f'-D{key}={value}') for key, value in sorted(options.items()))
        steps.append(f'cmake -S . -B build_win {defines}')
    steps.append('cmake --build build_win -j"$(nproc)"' + (' --clean-first' if clean else ''))
    return '(' + ' && '.join(steps) + ') > build_win/build.log 2>&1'


def docker_args(root, main_build, identity, command):
    args = ['docker', 'run', '--rm', '-v', f'{root.as_posix()}:{CONTAINER_ROOT}']
    if main_build:
        args += ['-v', f'{main_build.as_posix()}:{MAIN_MOUNT}:ro']
    for key, value in sorted(identity.items()):
        args += ['-e', f'{key}={value}']
    return args + ['-w', CONTAINER_ROOT, 'goldeneye-ups', 'bash', '-lc', command]


def install_plan(source, destination):
    """The INSTALLED files that SOURCE has and DESTINATION lacks or holds otherwise."""
    # filecmp remembers a verdict by each file's size and time: a file replaced by one of the
    # same size within the clock's step would keep its old one.
    filecmp.clear_cache()
    return [name for name in INSTALLED if (source/name).is_file()
            and not ((destination/name).is_file() and filecmp.cmp(source/name, destination/name, shallow=False))]


def running_games(folder):
    """Paths of running IronSights processes started from FOLDER (Windows)."""
    script = 'Get-Process IronSights -ErrorAction SilentlyContinue | ForEach-Object { $_.Path }'
    output = subprocess.run(['powershell', '-NoProfile', '-Command', script], capture_output=True,
                            text=True).stdout
    paths = [line.strip() for line in output.splitlines() if line.strip()]
    return [path for path in paths if Path(path).parent.resolve() == folder.resolve()]


def install(source, destination, names):
    for name in names:
        target = destination/name
        target.parent.mkdir(parents=True, exist_ok=True)
        temporary = target.with_name(target.name + '.installing')
        shutil.copy2(source/name, temporary)
        os.replace(temporary, target)
        print('installed', target)


def build(root, main, defines=()):
    tree = root/'build_win'
    if tree.is_dir() and not any(tree.iterdir()):
        tree.rmdir()  # an old bind-mount point, which the container cannot write
    cache_path, marker = tree/'CMakeCache.txt', tree/SOURCE_MARKER
    tree_cache = parse_cache(cache_path.read_text(encoding='utf-8')) if cache_path.is_file() else None
    main_build = None
    options = {}
    if root != main:
        main_build = main/'build_win'
        main_cache = main_build/'CMakeCache.txt'
        if not main_cache.is_file():
            print('no main build tree to take options from:', main_cache, file=sys.stderr)
            return 1
        options = with_defines(mirrored_options(parse_cache(main_cache.read_text(encoding='utf-8'))), defines)
    elif defines:
        print('--define is for a linked worktree: configure the main tree with cmake itself', file=sys.stderr)
        return 1
    configure = root != main and needs_configure(options, tree_cache)
    recorded = marker.read_text(encoding='utf-8').strip() if marker.is_file() else None
    clean = needs_clean(tree_cache is not None, recorded, root)
    identity = host_identity(root)
    print(f'building {identity["MIDAS_HOST_COMMIT"][:9]}'
          f'{" (dirty)" if identity["MIDAS_HOST_DIRTY"] == "1" else ""} in {tree}'
          f'{"".join(f"; {name}={options[name]}" for name in OPTIONAL if options.get(name, "OFF") != "OFF")}'
          f'{"; configuring" if configure else ""}{"; from clean, the tree was built from " + (recorded or "an unrecorded checkout") if clean else ""}')
    tree.mkdir(exist_ok=True)
    if marker.is_file():
        marker.unlink()  # a failed build leaves the tree unrecorded, so the next one is clean
    result = subprocess.run(docker_args(root, main_build, identity, container_command(options, configure, clean)))
    log = tree/'build.log'
    if result.returncode != 0 or not (tree/GAME).is_file():
        lines = log.read_text(encoding='utf-8', errors='replace').splitlines() if log.is_file() else []
        print('\n'.join(lines[-30:]), file=sys.stderr)
        print('build failed; see', log, file=sys.stderr)
        return 1
    marker.write_text(str(root) + '\n', encoding='utf-8')
    print('built', tree/GAME)
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--install', action='store_true',
                        help="copy the game into the main checkout's build_win (not while it runs)")
    parser.add_argument('--define', action='append', default=[], metavar='NAME=VALUE',
                        help='set a switch the main tree does not carry: ' + ', '.join(OPTIONAL))
    args = parser.parse_args()
    try:
        with_defines({}, args.define)
    except ValueError as error:
        parser.error(str(error))
    main = main_checkout(ROOT).resolve()
    if args.install and os.name != 'nt':
        parser.error('--install installs the Windows game and runs on Windows only')
    if build(ROOT, main, args.define) != 0:
        return 1
    if not args.install:
        return 0
    if ROOT == main:
        print('this is the main checkout: its build_win is the installed game')
        return 0
    destination = main/'build_win'
    running = running_games(destination)
    if running:
        print('not installed: a game is running from', destination, '-', ', '.join(running), file=sys.stderr)
        return 1
    names = install_plan(ROOT/'build_win', destination)
    install(ROOT/'build_win', destination, names)
    if args.define:
        print('the installed game was built with', ' '.join(args.define))
    if not names:
        print('the installed game already matches this build')
    return 0


if __name__ == '__main__':
    sys.exit(main())
