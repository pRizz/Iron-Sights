"""Run the ROM setup window (FORK-131) in a built game, with no player.

    python scripts/port/rom_setup_audit.py                 # this checkout's build_win game
    python scripts/port/rom_setup_audit.py --exe PATH --rom PATH --keep
    python3 scripts/port/rom_setup_audit.py --rom PATH     # on a Mac: build/mac/video's game

Each case starts an isolated copy of the game with an empty Data folder and a
GE_ROMSETUP_SCRIPT (port/src/port_rom_setup.cpp) that gives the window files,
keys and clicks, and saves its picture. The window is hidden unless --visible
(GE_WINDOW_HIDDEN), and the game is silent.

Without a ROM it checks the window opens and draws, that each kind of refused
file gets its own words, that keys and clicks reach the buttons, that nothing
is copied into Data, and that an automated run (GE_NOMSGBOX) gets no window.
With a ROM (--rom, GE_ROM or baserom.u.z64 in the repository root) it also
checks that an offered ROM loads and is copied into Data byte for byte, that
the next start finds the copy, that a byte-swapped ROM is taken, and that a
ROM which cannot be copied still plays from where it is.

A script's files, keys and clicks go through SDL's event queue, as a player's
do. On Windows two more cases start the game with no script, as a player
does, and post its window the messages Windows sends: a dropped file
(WM_DROPFILES) and the close button. The drag itself and the system's file
picker are not driven, and want a person.

On a Mac each run's root (GE_DATA_ROOT), HOME and icon cache are its own
folder, so the player's are never read or written, and a hidden run stays
out of the Dock. One more case there starts the game with no script and asks
it to quit as the system does (SIGTERM, which SDL reads as the quit request
Cmd+Q sends). No file is dropped on a Mac's window by the audit.

The pictures and logs go to build_win/rom-setup-audit (build/mac/rom-setup-audit
on a Mac) and are removed at the end unless --keep. See scripts/port/rom_setup.md.
"""
import argparse
import os
import shutil
import signal
import struct
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
MAC = sys.platform == 'darwin'
DEFAULT_EXE = REPO/'build'/'mac'/'video'/'IronSights' if MAC else REPO/'build_win'/'IronSights.exe'
DEFAULT_OUT = REPO/'build'/'mac'/'rom-setup-audit' if MAC else REPO/'build_win'/'rom-setup-audit'
RUN_TIMEOUT_S = 180
NO_ROM_EXIT = 3  # romdata.c's exit when no ROM was given
ROM_NAME = 'My GoldenEye 007.z64'
FRAMES = '90'
# render_thread=0: set when a game ended by its frame limit with the render thread on often hung
# or crashed in exit (6 starts of 8); FORK-132 fixed that, and the line stays, as in the hand
# gallery's fixture.
INI = '[display]\nfullscreen=window\nvsync=0\nmaxfps=0\nrender_thread=0\n'
# The window's own units (port_rom_setup.h): the middle of the Quit button.
QUIT_CLICK = '625,362'
WINDOW_TITLE = 'Iron Sights - Add your ROM'
GWL_EXSTYLE = -20
WS_EX_ACCEPTFILES = 0x10
WM_CLOSE = 0x0010
WM_DROPFILES = 0x0233
GHND = 0x0042
LIVE_WAIT_S = 20
VIDEO_DRIVER = ''  # --video-driver


def log(message):
    print('rom-setup:', message, flush=True)


def find_rom(maybe_given):
    for candidate in (maybe_given, os.environ.get('GE_ROM'), REPO/'baserom.u.z64'):
        if candidate and Path(candidate).is_file():
            return Path(candidate)
    return None


def run_env(script, frames, visible, folder):
    env = dict(os.environ)
    for name in ('GE_ROM', 'GE_FRAMES', 'GE_NOMSGBOX', 'GE_ROMSETUP_SCRIPT', 'SDL_VIDEODRIVER'):
        env.pop(name, None)
    if VIDEO_DRIVER:
        env['SDL_VIDEODRIVER'] = VIDEO_DRIVER
    if MAC:
        # No run on a Mac reads or writes the player's folder (native_64bit_rules.md): the game's
        # root, with its Data and midas.ini, is the run's own folder, and so is HOME.
        env.update(HOME=str(folder/'home'), GE_DATA_ROOT=str(folder))
        env.setdefault('SDL_VIDEODRIVER', 'cocoa')
        if not visible:
            env['SDL_MAC_BACKGROUND_APP'] = '1'  # a window never shown, and no Dock icon
    env.update(SDL_AUDIODRIVER='dummy', GE_NOINPUT='1', GE_NOINISAVE='1', GE_SEED='1', GE_FIXEDTICK='1',
               GE_NOSLEEP='1', GE_WINDOW='640x480', GE_ICON_CACHE_DIR=str(folder/'icons'), GE_NOMSGBOX='1')
    if script is not None:
        env['GE_ROMSETUP_SCRIPT'] = ';'.join(script)
    if frames:
        env['GE_FRAMES'] = frames
    if not visible:
        env['GE_WINDOW_HIDDEN'] = '1'
    return env


def prepare(folder, options):
    """A fresh install's folder: the game, its DLLs and an empty Data."""
    shutil.rmtree(folder, ignore_errors=True)
    (folder/'Data').mkdir(parents=True)
    (folder/'files').mkdir()
    (folder/'icons').mkdir()
    (folder/'home').mkdir()
    shutil.copy2(options.exe, folder/options.exe.name)
    for dll in options.exe.parent.glob('*.dll'):
        shutil.copy2(dll, folder/dll.name)
    (folder/'midas.ini').write_text(INI, encoding='utf-8')
    shutil.copy2(REPO/'tools'/'shaders_base.txt', folder/'Data'/'shaders_base.txt')


def play(folder, options, script, frames=None):
    """Start the game in FOLDER; returns (exit code, everything it logged)."""
    copy = folder/options.exe.name
    with open(folder/'stdout.txt', 'a', encoding='utf-8') as out:
        try:
            code = subprocess.run([str(copy)], cwd=folder, env=run_env(script, frames, options.visible, folder),
                                  stdout=out, stderr=subprocess.STDOUT, timeout=RUN_TIMEOUT_S).returncode
        except subprocess.TimeoutExpired:
            code = 'timeout'
    text = (folder/'stdout.txt').read_text(encoding='utf-8', errors='replace')
    direct = folder/'Data'/'Logs'/'ge_direct.log'  # the Windows game's own log
    if direct.is_file():
        text += direct.read_text(encoding='utf-8', errors='replace')
    return code, text


def read_bmp(path):
    """(width, height, the count of distinct pixel values) of a 32-bit BMP SDL saved."""
    data = path.read_bytes()
    offset, = struct.unpack_from('<I', data, 10)
    width, height, _planes, bits = struct.unpack_from('<iiHH', data, 18)
    step = bits//8
    row = (width*step+3)//4*4
    pixels = set()
    for y in range(abs(height)):
        line = data[offset+y*row:offset+y*row+width*step]
        pixels.update(line[x:x+3] for x in range(0, len(line), step))
    return width, abs(height), len(pixels)


class Checks:
    def __init__(self):
        self.failures = 0

    def expect(self, condition, what):
        if condition:
            log(f'  ok: {what}')
        else:
            self.failures += 1
            log(f'  FAIL: {what}')

    def lines(self, text, wanted, what):
        """WANTED, in order, each inside a later line of TEXT than the one before."""
        at = 0
        for want in wanted:
            found = text.find(want, at)
            if found < 0:
                self.failures += 1
                log(f'  FAIL: {what}: the log lacks, after the lines before it: {want}')
                return
            at = found+len(want)
        log(f'  ok: {what}')


def data_files(folder):
    """The files in the run's Data folder a ROM scan would see."""
    return sorted(path.name for path in (folder/'Data').iterdir() if path.is_file() and path.name != 'shaders_base.txt')


def case_refusals(folder, options, checks):
    log('refused files, keys and clicks (no ROM)')
    prepare(folder, options)
    files = folder/'files'
    (files/'packed.zip').write_bytes(b'PK\x03\x04'+bytes(64))
    (files/'notes.txt').write_bytes(b'not a ROM at all\n')
    (files/'other cart.z64').write_bytes(b'\x80\x37\x12\x40'+bytes(4096))
    (files/'a folder').mkdir()
    script = [f'shot={folder/"first.bmp"}', f'offer={files/"packed.zip"}', f'shot={folder/"refused.bmp"}',
              f'offer={files/"notes.txt"}', f'offer={files/"other cart.z64"}', f'offer={files/"a folder"}',
              f'offer={files/"gone.z64"}', 'key=enter', 'key=tab', 'key=enter', 'key=backtab', 'key=left',
              f'shot={folder/"focus.bmp"}', f'click={QUIT_CLICK}', 'shot=never-reached.bmp']
    code, text = play(folder, options, script)
    checks.expect(code == NO_ROM_EXIT, f'the game exits {NO_ROM_EXIT} when the window is quit (got {code})')
    checks.lines(text, [
        'ge: rom setup: window open',
        'packed.zip: refused, it is an archive',
        'notes.txt: refused, it is not a Nintendo 64 ROM',
        'other cart.z64: refused, it is not the stock GoldenEye 007 (U) cartridge',
        'a folder: refused, it is a folder',
        'gone.z64: refused, it could not be opened',
        'script: would open the file picker',   # Enter on the first button
        'script: would open ',                  # Tab, Enter: Open Data Folder
        f'script: click={QUIT_CLICK}',
        'the ROM setup window was closed with no ROM',
    ], 'each refusal, key and click is logged in order')
    checks.expect('never-reached' not in text.split(f'click={QUIT_CLICK}')[-1], 'the click on Quit ends the script')
    checks.expect(data_files(folder) == [], f'nothing was copied into Data ({data_files(folder)})')
    pictures = {}
    for name in ('first', 'refused', 'focus'):
        path = folder/f'{name}.bmp'
        if not path.is_file():
            checks.expect(False, f'{name}.bmp was saved')
            continue
        width, height, colours = read_bmp(path)
        pictures[name] = path.read_bytes()
        # 720 x 470 units, times the display's scaling and rounded
        checks.expect(width >= 720 and abs(width*470-height*720) <= 720, f'{name}.bmp is the window\'s shape ({width} x {height})')
        checks.expect(colours > 40, f'{name}.bmp has drawn text ({colours} colours)')
    if len(pictures) == 3:
        checks.expect(pictures['first'] != pictures['refused'], 'a refusal changes the picture')
        checks.expect(pictures['refused'] != pictures['focus'], 'moving the focus changes the picture')


def find_window(pid):
    """The handle of PID's top-level window with the setup window's title, or None. Windows only."""
    import ctypes
    from ctypes import wintypes
    user32 = ctypes.windll.user32
    found = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def visit(handle, _unused):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(handle, ctypes.byref(owner))
        title = ctypes.create_unicode_buffer(200)
        user32.GetWindowTextW(handle, title, 200)
        if owner.value == pid and title.value == WINDOW_TITLE:
            found.append(handle)
        return True

    user32.EnumWindows(visit, 0)
    return found[0] if found else None


def post(window, message, wparam=0):
    import ctypes
    from ctypes import wintypes
    send = ctypes.windll.user32.PostMessageW
    send.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    return bool(send(window, message, wparam, 0))


def drop_on(window, path):
    """Posts WINDOW the message Windows sends for a file dropped on it (WM_DROPFILES)."""
    import ctypes
    from ctypes import wintypes
    kernel32 = ctypes.windll.kernel32
    kernel32.GlobalAlloc.restype = wintypes.HGLOBAL
    kernel32.GlobalAlloc.argtypes = [wintypes.UINT, ctypes.c_size_t]
    kernel32.GlobalLock.restype = ctypes.c_void_p
    kernel32.GlobalLock.argtypes = [wintypes.HGLOBAL]
    kernel32.GlobalUnlock.argtypes = [wintypes.HGLOBAL]
    names = (str(path)+'\0\0').encode('utf-16-le')
    head = struct.pack('<IiiII', 20, 0, 0, 0, 1)  # DROPFILES: the names' offset, a point, fNC, fWide
    block = kernel32.GlobalAlloc(GHND, len(head)+len(names))
    ctypes.memmove(kernel32.GlobalLock(block), head+names, len(head)+len(names))
    kernel32.GlobalUnlock(block)
    return post(window, WM_DROPFILES, block)  # the window frees the block (DragFinish)


class LiveWindow:
    """The game started with no script, as a player starts it, its window hidden unless --visible."""

    def __init__(self, folder, options):
        env = run_env(None, None, options.visible, folder)
        del env['GE_NOMSGBOX']  # with it, as with GE_FRAMES, the game shows no window
        self.out = open(folder/'stdout.txt', 'a', encoding='utf-8')
        self.process = subprocess.Popen([str(folder/options.exe.name)], cwd=folder, env=env,
                                        stdout=self.out, stderr=subprocess.STDOUT)
        self.window = None
        deadline = time.monotonic()+LIVE_WAIT_S
        while self.window is None and time.monotonic() < deadline and self.process.poll() is None:
            self.window = find_window(self.process.pid)
            time.sleep(0.05)

    def wait_until(self, done, seconds=LIVE_WAIT_S):
        deadline = time.monotonic()+seconds
        while time.monotonic() < deadline and self.process.poll() is None:
            if done():
                return True
            time.sleep(0.05)
        return done()

    def end(self, seconds):
        """The exit code, waiting SECONDS for it; the game is stopped when it has none by then."""
        try:
            return self.process.wait(timeout=seconds)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait()
            return 'stopped'
        finally:
            self.out.close()


def case_live_window(folder, options, checks):
    import ctypes
    log('the window as a player gets it: a file dropped on it by Windows, and its close button (no ROM)')
    prepare(folder, options)
    packed = folder/'files'/'packed.zip'
    packed.write_bytes(b'PK\x03\x04'+bytes(64))
    user32 = ctypes.windll.user32
    live = LiveWindow(folder, options)
    checks.expect(live.window is not None, f'a window titled "{WINDOW_TITLE}" is up')
    if live.window is not None:
        # SDL2 asked for WM_DROPFILES (WS_EX_ACCEPTFILES). SDL3 registers an OLE drop target, which
        # Windows keeps as this window property, and still reads a posted WM_DROPFILES (below).
        style = user32.GetWindowLongW(live.window, GWL_EXSTYLE)
        user32.GetPropW.restype = ctypes.c_void_p
        user32.GetPropW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p]
        ole_target = user32.GetPropW(live.window, 'OleDropTargetInterface')
        checks.expect(bool(style & WS_EX_ACCEPTFILES) or bool(ole_target),
                      'Windows will give it dropped files (WS_EX_ACCEPTFILES or an OLE drop target)')
        checks.expect(bool(user32.IsWindowVisible(live.window)) == options.visible, 'it is shown only in a --visible run')
        drop_on(live.window, packed)
        time.sleep(1.5)
        checks.expect(live.process.poll() is None, 'a refused file leaves the window waiting')
        post(live.window, WM_CLOSE)
    code = live.end(LIVE_WAIT_S)
    text = (folder/'stdout.txt').read_text(encoding='utf-8', errors='replace')
    checks.expect(code == NO_ROM_EXIT, f'closing it exits {NO_ROM_EXIT} (got {code})')
    checks.lines(text, ['packed.zip: refused, it is an archive', 'the ROM setup window was closed with no ROM'],
                 'the dropped file was refused, then the window closed')


def case_live_drop(folder, options, rom, checks):
    log('a ROM dropped on the window by Windows is copied into Data and the game goes on')
    prepare(folder, options)
    given = folder/'files'/ROM_NAME
    shutil.copy2(rom, given)
    kept = folder/'Data'/ROM_NAME
    live = LiveWindow(folder, options)
    checks.expect(live.window is not None, f'a window titled "{WINDOW_TITLE}" is up')
    if live.window is not None:
        drop_on(live.window, given)
        checks.expect(live.wait_until(kept.is_file), 'the copy appears in Data')
        checks.expect(live.wait_until(lambda: find_window(live.process.pid) is None), 'the setup window closes')
        time.sleep(3)
        checks.expect(live.process.poll() is None, 'the game is still running three seconds later')
    # a game with no frame limit plays until it is stopped
    code = live.end(0)
    text = (folder/'stdout.txt').read_text(encoding='utf-8', errors='replace')
    checks.expect(code == 'stopped', f'the audit stops it (got {code})')
    checks.expect(kept.is_file() and kept.read_bytes() == rom.read_bytes(), 'the copy in Data is the ROM, byte for byte')
    checks.lines(text, ['(the ROM setup window)', 'ge: rom setup: kept as'], 'the ROM loaded from the window and was kept')


def case_live_quit(folder, options, checks):
    log('the window as a player gets it on a Mac: it waits, and the system\'s request to quit closes it (no ROM)')
    prepare(folder, options)
    env = run_env(None, None, options.visible, folder)
    del env['GE_NOMSGBOX']  # with it, as with GE_FRAMES, the game shows no window
    out = folder/'stdout.txt'

    def logged(want):
        return out.is_file() and want in out.read_text(encoding='utf-8', errors='replace')

    with open(out, 'a', encoding='utf-8') as sink:
        process = subprocess.Popen([str(folder/options.exe.name)], cwd=folder, env=env, stdout=sink, stderr=subprocess.STDOUT)
        deadline = time.monotonic()+LIVE_WAIT_S
        while not logged('ge: rom setup: window open') and time.monotonic() < deadline and process.poll() is None:
            time.sleep(0.05)
        checks.expect(logged('ge: rom setup: window open'), 'the window opens with no script')
        time.sleep(1.5)
        checks.expect(process.poll() is None, 'it waits for the player')
        process.send_signal(signal.SIGTERM)  # SDL reads it as the quit request Cmd+Q and the Dock's Quit send
        try:
            code = process.wait(timeout=LIVE_WAIT_S)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            code = 'stopped'
    checks.expect(code == NO_ROM_EXIT, f'the request to quit exits {NO_ROM_EXIT} (got {code})')
    checks.expect(logged('the ROM setup window was closed with no ROM'), 'the log says the window was closed')


def case_automated(folder, options, checks):
    log('an automated run gets no window (no ROM)')
    prepare(folder, options)
    code, text = play(folder, options, None)
    checks.expect(code == NO_ROM_EXIT, f'the game exits {NO_ROM_EXIT} (got {code})')
    checks.expect('rom setup: window open' not in text, 'no window was opened')
    checks.expect('No GoldenEye 007 ROM found' in text, 'the message is still logged')


def case_accept(folder, options, rom, checks):
    log('an offered ROM loads, is copied into Data, and is found by the next start')
    prepare(folder, options)
    given = folder/'files'/ROM_NAME
    shutil.copy2(rom, given)
    code, text = play(folder, options, [f'offer={given}', 'quit'], FRAMES)
    kept = folder/'Data'/ROM_NAME
    checks.expect(code == 0, f'the game runs its frames and exits 0 (got {code})')
    checks.lines(text, ['ge: rom setup: window open', '(the ROM setup window)', 'ge: rom setup: kept as'],
                 'the ROM loads from the window and is kept')
    checks.expect(kept.is_file() and kept.read_bytes() == rom.read_bytes(), 'the copy in Data is the ROM, byte for byte')
    checks.expect(data_files(folder) == [ROM_NAME], f'Data holds the copy alone ({data_files(folder)})')
    (folder/'stdout.txt').unlink()
    shutil.rmtree(folder/'Data'/'Logs', ignore_errors=True)
    code, text = play(folder, options, None, FRAMES)
    checks.expect(code == 0, f'the next start exits 0 (got {code})')
    checks.expect('Data scan)' in text and 'rom setup: window open' not in text, 'the next start finds the copy, with no window')


def case_byte_swapped(folder, options, rom, checks):
    log('a byte-swapped (.v64) ROM is taken, and a file of the same name in Data is not replaced')
    prepare(folder, options)
    data = bytearray(rom.read_bytes())
    data[0::2], data[1::2] = data[1::2], data[0::2]
    given = folder/'files'/'swapped.v64'
    given.write_bytes(data)
    (folder/'Data'/'swapped.v64').write_bytes(b'something of the player\'s own')
    code, text = play(folder, options, [f'offer={given}'], FRAMES)
    checks.expect(code == 0, f'the game exits 0 (got {code})')
    checks.expect('.v64 byte-swapped, normalised' in text, 'the loader read it as a .v64')
    checks.expect((folder/'Data'/'swapped.v64').read_bytes() == b'something of the player\'s own', 'the file already in Data is untouched')
    kept = folder/'Data'/'swapped (2).v64'
    checks.expect(kept.is_file() and kept.read_bytes() == bytes(data), 'the copy took the next name, as given')


def case_copy_fails(folder, options, rom, checks):
    log('a ROM that cannot be copied still plays')
    prepare(folder, options)
    given = folder/'files'/ROM_NAME
    shutil.copy2(rom, given)
    # The copy's working name is taken by a folder, and one with a file in it: the copy clears its
    # working name first, and where remove() takes an empty folder away (macOS, Linux) that would free it.
    (folder/'Data'/(ROM_NAME+'.part')).mkdir()
    (folder/'Data'/(ROM_NAME+'.part')/'in the way').write_bytes(b'')
    code, text = play(folder, options, [f'offer={given}'], FRAMES)
    checks.expect(code == 0, f'the game exits 0 (got {code})')
    checks.expect('could not copy the ROM into' in text, 'the failed copy is logged')
    checks.expect(data_files(folder) == [], f'no file was left in Data ({data_files(folder)})')


def parse_options(argv):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('--exe', type=Path, default=DEFAULT_EXE, help='the game to run')
    parser.add_argument('--rom', help='a stock GoldenEye 007 (U) ROM, for the cases that load one')
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT, help='the folder for the runs')
    parser.add_argument('--keep', action='store_true', help='keep the pictures and logs')
    parser.add_argument('--visible', action='store_true', help='show the window (the owner has freed the machine)')
    parser.add_argument('--video-driver', default='', help='SDL_VIDEODRIVER for the runs: dummy on a machine with '
                        'no display, where the scripted window still draws; the cases that play are then left out')
    return parser.parse_args(argv)


def main(argv=None):
    global VIDEO_DRIVER
    options = parse_options(argv)
    VIDEO_DRIVER = options.video_driver
    options.exe = options.exe.resolve()
    if not options.exe.is_file():
        raise SystemExit(f'rom-setup: no game at {options.exe}')
    out = options.out.resolve()
    checks = Checks()
    maybe_rom = None if VIDEO_DRIVER else find_rom(options.rom)  # the game itself needs a real display
    cases = [('refusals', case_refusals, False), ('automated', case_automated, False), ('accept', case_accept, True),
             ('byte-swapped', case_byte_swapped, True), ('copy-fails', case_copy_fails, True)]
    if os.name == 'nt' and not VIDEO_DRIVER:
        cases[1:1] = [('live-window', case_live_window, False)]
        cases.append(('live-drop', case_live_drop, True))
    if MAC and not VIDEO_DRIVER:
        cases[1:1] = [('live-quit', case_live_quit, False)]
    skipped = []
    try:
        for name, run, needs_rom in cases:
            if needs_rom and maybe_rom is None:
                skipped.append(name)
                continue
            folder = out/name
            try:
                if needs_rom:
                    run(folder, options, maybe_rom, checks)
                else:
                    run(folder, options, checks)
            finally:
                (folder/options.exe.name).unlink(missing_ok=True)  # audit executables never outlive their run
                if not options.keep:
                    shutil.rmtree(folder, ignore_errors=True)
                else:
                    # a ROM's copies are never kept, whatever else is
                    for path in folder.rglob('*'):
                        if path.is_file() and path.suffix.lower() in ('.z64', '.v64', '.n64'):
                            path.unlink()
    finally:
        if not options.keep:
            shutil.rmtree(out, ignore_errors=True)
    if skipped:
        log(f'SKIPPED, {"no display" if VIDEO_DRIVER else "no ROM (--rom, GE_ROM or baserom.u.z64)"}: {", ".join(skipped)}')
    if checks.failures:
        log(f'FAIL: {checks.failures} check(s)')
        return 1
    log('PASS' + (' (the cases without a ROM only)' if skipped else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main())
