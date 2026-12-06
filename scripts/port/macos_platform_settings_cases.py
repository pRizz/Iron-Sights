"""The macOS platform check's settings case (MAC-003 Task 10): a midas.ini written on Windows,
carried to a Mac, is read there; and the two cases of a bundled game whose player's folder cannot
be used (the final review's fixes): one it cannot make, one it cannot name. Kept apart from
macos_platform_cases.py, which would otherwise pass its length; macos_platform.CASES registers them.

The file has Windows' line ends, a key bind of two keys named as SDL names them on Windows (`Left
Alt`, and `Left Windows` for the key a Mac calls Command), a second bind named the Mac's way (`Left
Option,Right Command`, what the game writes once SDL's video has started), a Windows path for the
ROM, and three display settings changed from their defaults whose values the game logs on its `ge:
video: config:` line. video.c reads the file before SDL's video starts, when the Mac's SDL knows
`Left Alt` and `Left GUI` but not `Left Option`, `Left Command` or `Left Windows`: before MAC-003
Task 10 the game did not read the last three.
"""
from dataclasses import replace
from pathlib import Path
import re
import sys
from typing import TYPE_CHECKING

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)
from macos_platform_cases import PLAYER_FOLDER, made_paths, make_bundle, root_of  # noqa: E402

if TYPE_CHECKING:
    from macos_platform import Context

WINDOWS_ROM = 'C:\\Games\\ge.z64'
# Each differs from video.c's default (msaa 2, low_res 0, filtering 3point).
DISPLAY_VALUES = (('msaa', '4'), ('low_res', '480'), ('filtering', 'bilinear'))
BIND_LINE = 'l=Left Alt,Left Windows'
MAC_BIND_LINE = 'a=Left Option,Right Command'
CONFIG_LINE = re.compile(r'^ge: video: config: .*$', re.MULTILINE)
UNKNOWN_KEY = re.compile(r'^ge: midas\.ini: unknown key name .*$', re.MULTILINE)
ROM_REFUSED = f'ge: romdata: {WINDOWS_ROM}: cannot open (midas.ini [data] rom=)'
ROM_FROM_DATA = re.compile(r'^ge: romdata: ROM = (.*) \(\./Data scan\) ', re.MULTILINE)
# The ROM's name in the case's Data folder: a link to the check's ROM, found by the folder's scan.
DATA_ROM = 'ge.z64'


def other_platform_ini() -> str:
    """The midas.ini a Windows game writes, as far as the case needs it: CRLF line ends, the window
    off fullscreen (lp64_play_run.WINDOWED_INI, so the run stays a hidden window), the three display
    values, the old [controls] section with the two binds, and [data] rom= naming a C: path."""
    lines = lp64_play_run.WINDOWED_INI.splitlines()
    lines += [f'{key}={value}' for key, value in DISPLAY_VALUES]
    lines += ['[controls]', BIND_LINE, MAC_BIND_LINE, '[data]', f'rom={WINDOWS_ROM}']
    return ''.join(f'{line}\r\n' for line in lines)


def settings_problems(log: str, data_rom: Path) -> list[str]:
    """What is wrong with a run's LOG when the game read that midas.ini: no key name may be unknown,
    the config line must hold the three display values, and the ROM line must refuse the C: path
    by name before the Data folder's scan finds DATA_ROM."""
    problems = [f'a key name was not read: {line}' for line in UNKNOWN_KEY.findall(log)]
    configs = CONFIG_LINE.findall(log)
    if not configs:
        problems.append('no line: ge: video: config:')
    else:
        problems += [f'the config line has no {key}={value}' for key, value in DISPLAY_VALUES
                     if f' {key}={value} ' not in f'{configs[-1]} ']
    if ROM_REFUSED not in log.splitlines():
        problems.append(f'no line: {ROM_REFUSED}')
    found = ROM_FROM_DATA.findall(log)
    if found[-1:] != [str(data_rom)]:
        problems.append(f'the ROM was not found in the Data folder as {data_rom} (found: {found or "none"})')
    return problems


def case_other_platform_ini(context: 'Context') -> list[str]:
    """(k) The stand-in bundle with a midas.ini written on Windows in its player's folder. The
    game tries GE_ROM before midas.ini's rom=, so the run leaves GE_ROM out: the C: path is then
    tried and refused by name, and the check's ROM, linked into the folder's Data, is found by the
    scan that follows."""
    program = make_bundle(context.executable, context.folder)
    home = context.folder/'home k'
    root = home/PLAYER_FOLDER
    (root/'Data').mkdir(parents=True)
    (root/'midas.ini').write_bytes(other_platform_ini().encode('ascii'))
    data_rom = root/'Data'/DATA_ROM
    if context.maybe_rom is not None:
        data_rom.symlink_to(context.maybe_rom)
    run = context.run(program, home, without=('GE_ROM',))
    return context.checked(run) + settings_problems(run.log, data_rom)


# The CASES entry macos_platform registers: (name, title, function, without_rom).
CASE = ('k', 'a midas.ini from Windows', case_other_platform_ini, False)


# The ends of the line main.c logs when a bundled game has no player's folder it can name.
UNNAMED_START = "ge: root: could not name the player's folder ("
# A HOME whose player's folder does not fit main.c's 1024-byte root: never made, so its parts
# need not be names the file system would take.
LONG_HOME_PARTS = 6
LONG_HOME_PART = 'x' * 200


def unmade_problems(log: str, root: Path) -> list[str]:
    """What is wrong with a run's LOG when the game could not make ROOT, its player's folder,
    because a file stands where a folder of its path should be: it must say so naming ROOT and the
    cause, and say it made nothing."""
    line = f'ge: root: could not make {root}/: Not a directory'
    problems = [] if line in log.splitlines() else [f'no line: {line}']
    return problems + [f'the game says it made {path}' for path in made_paths(log)]


def unnamed_problems(log: str, used: Path) -> list[str]:
    """What is wrong with a run's LOG when the game could not name its player's folder and should
    play on from USED, the executable's folder in the bundle: one line must give the cause and
    name USED, and the root must be USED."""
    expected = f'{used}/'
    lines = [line for line in log.splitlines() if line.startswith(UNNAMED_START)]
    problems = [] if any(line.endswith(f'); using {expected}') for line in lines) else [
        f'no line: {UNNAMED_START}...); using {expected}']
    root = root_of(log)
    return problems + ([] if root == expected else [f'root {root!r}, expected {expected!r}'])


def case_unmade_folder(context: 'Context') -> list[str]:
    """(l) The stand-in bundle whose HOME holds a file named Library: the game cannot make its
    player's folder, says so naming it, and stops at the no-ROM exit, even when the check has the
    ROM, having made no folder in HOME or beside the executable."""
    no_rom = replace(context, maybe_rom=None)
    program = make_bundle(no_rom.executable, no_rom.folder)
    home = no_rom.folder/'home l é'
    home.mkdir()
    library = home/'Library'
    library.write_text('a file, not a folder\n', encoding='ascii')
    run = no_rom.run(program, home)
    problems = no_rom.checked(run) + unmade_problems(run.log, home/PLAYER_FOLDER)
    if sorted(path.name for path in home.iterdir()) != ['Library'] or not library.is_file():
        problems.append('HOME holds more than the Library file, or Library is no longer a file')
    if sorted(path.name for path in program.parent.iterdir()) != [program.name]:
        problems.append(f'the game made something beside the executable in {program.parent}')
    return problems


def case_unnamed_folder(context: 'Context') -> list[str]:
    """(m) The stand-in bundle whose HOME is too long for the player's folder to fit: the game
    says it cannot name that folder, why, and the folder it uses instead, the executable's in the
    bundle, and plays on from there to the no-ROM exit, even when the check has the ROM."""
    no_rom = replace(context, maybe_rom=None)
    program = make_bundle(no_rom.executable, no_rom.folder)
    home = no_rom.folder/'home m'
    long_home = home.joinpath(*[LONG_HOME_PART] * LONG_HOME_PARTS)
    run = no_rom.run(program, long_home)
    problems = no_rom.checked(run) + unnamed_problems(run.log, program.parent)
    if home.exists():
        problems.append(f'the game made {home}')
    return problems


# The CASES entries for the player's folder the game cannot use.
FOLDER_CASES = (('l', 'a player\'s folder it cannot make', case_unmade_folder, True),
                ('m', 'a player\'s folder it cannot name', case_unnamed_folder, True))
