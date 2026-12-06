"""The macOS platform check's settings case (MAC-003 Task 10): a midas.ini written on Windows,
carried to a Mac, is read there. Kept apart from macos_platform_cases.py, which would otherwise pass
its length; macos_platform.CASES registers the case.

The file has Windows' line ends, a key bind of two keys named as SDL names them on Windows (`Left
Alt`, and `Left Windows` for the key a Mac calls Command), a second bind named the Mac's way (`Left
Option,Right Command`, what the game writes once SDL's video has started), a Windows path for the
ROM, and three display settings changed from their defaults whose values the game logs on its `ge:
video: config:` line. video.c reads the file before SDL's video starts, when the Mac's SDL knows
`Left Alt` and `Left GUI` but not `Left Option`, `Left Command` or `Left Windows`: before MAC-003
Task 10 the game did not read the last three.
"""
from pathlib import Path
import re
import sys
from typing import TYPE_CHECKING

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)
from macos_platform_cases import PLAYER_FOLDER, make_bundle  # noqa: E402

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
