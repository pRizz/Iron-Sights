"""RetroAchievements end to end, against a stand-in server on this machine
(FORK-136, RA-001 to RA-004; scripts/port/retro_achievements_plan.md).

    python scripts/port/ra_stub_server.py --exe build_win/IronSights.exe

Runs a game built with -DGE_RETROACHIEVEMENTS=ON -DGE_RA_TEST=ON
(`worktree_build.py --define GE_RETROACHIEVEMENTS=ON --define GE_RA_TEST=ON`)
in its own folder, hidden and silent, with a made-up login stored and
GE_RA_TEST_HOST naming this script's server on 127.0.0.1. The server answers
what rcheevos asks with a made-up set of three achievements: one reads an
address in the console's heap, which no build answers; one is true on its
third frame; and one reads the game's own memory through the memory map
(the low byte of the chosen difficulty, 0xFF until a mission is chosen, for
five frames: rcheevos holds back a condition that is true as the set loads).
The game runs twice in one folder. First with no login stored: `ra login` is given to the console and a made-up
password typed through the console's own keys, which must reach the server
and nothing else (no log, no file), and leave the name and token stored.
Then again, to log in by that stored token. Each run passes when the game
loads the set, unlocks the second achievement and tells the server, in
casual mode and under one User-Agent, with the token in no log, and queues
the unlock's pop-up. The token run goes on until the game's first ping,
half a minute after the set loads, which must carry the rich presence line
the made-up set's script gives.

Eleven more runs hold the fair-play pause (RA-003). One has Enemy X-Ray on in
its midas.ini: the session starts, the game says achievements are paused
and why, and nothing unlocks or is sent. One has Reinforcements at
Relentless there, which pauses the same way under its own name (owner
decision, 2026-12-23). Six have Allow Noclip on, ADS Aim Assist at Aimbot,
Reload Speed at Instant, Ammo Capacity at Unlimited, Ammo Pickups at 5x and
Damage Cooldown at 3x, which pause so too (the same day). Two have upstream
1.1.0's Train Patch and Cutscene Actions on (2026-12-31). One has the debug switch GE_INVIS set: the set loads
without a session, and nothing unlocks or is sent.

Each achievement's badge is at this server too (RA-004): three stand-in
pictures made here (plain colours as 8-bit RGBA, a palette and grey), one
answer that is no picture and one that is not found. The first run must
fetch each once, the missing one twice, under the same User-Agent, keep the
three pictures under Data/RetroAchievements/Badges and say 3 of 5 are
ready; every later run must find those three in the folder and ask for
none of them again.

Nothing here reaches RetroAchievements, and the set is nothing like a real
one. A release build ignores GE_RA_TEST_HOST: only a GE_RA_TEST build reads
it, and only for an address on 127.0.0.1. Needs the ROM (GE_ROM, or
baserom.u.z64 in the repository root or the main checkout's).

On a Mac (RA-MAC) the game is a development tree's
(`--exe build/mac/ra-test/IronSights`), and each run also stays out of the
Dock and has a home and a weapon icon cache inside its own folder
(run_environment), set last so that --env cannot undo them. No run on any
host is given a GE_DATA_ROOT, which would take the game's root from the run
folder (launch_environment). Off
Windows the two login runs also check that the login file is its owner's
alone (login_private). scripts/port/test_ra_stub_server.py tests both.

For an Apple TV build (RA-TV) run it under the simulator helper, with a tvOS
simulator tree's game:

    python3 scripts/port/tvos_sim.py run -- python3 scripts/port/ra_stub_server.py \
        --exe build/tvos/ra-test/IronSights

Each run's copy is then started in the simulator (tvos_sim.launch), its
root still the run folder, and its requests must name tvOS (agent_problems).
The simulator shares the Mac's loopback address, and App Transport Security
does not cover an address given as numbers, so the game reaches the server
here over plain HTTP as a host's run does.
"""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import time
from urllib.parse import parse_qs, urlsplit
import zlib

import tvos_sim

REPO = Path(__file__).resolve().parents[2]
USER = 'tester'
TOKEN = 'StubTokenNotARealOne0123'
PASSWORD = 'Stub-pass.word_not!real?9'
PRESENCE = 'In the stub game'
PAUSED = 'ge: ra: achievements paused'
AGENT = re.compile(r'^IronSights/\d+(-g[0-9a-f]+)? \((Windows|Linux|macOS|tvOS)\) rcheevos/\d+\.\d+')
GAME_SET = {
    'Success': True, 'GameId': 4242, 'Title': 'Stub Game', 'ConsoleId': 2,
    'ImageIconUrl': 'http://127.0.0.1/Images/000001.png', 'RichPresenceGameId': 4242,
    'RichPresencePatch': 'Display:\nIn the stub game\n',
    'Sets': [{
        'AchievementSetId': 4243, 'GameId': 4242, 'Title': None, 'Type': 'core',
        'ImageIconUrl': 'http://127.0.0.1/Images/000001.png', 'Leaderboards': [],
        'Achievements': [
            {'ID': 7001, 'Title': 'Reads The Heap', 'Description': 'd', 'Flags': 3, 'Points': 5,
             'MemAddr': '0xH300000=3', 'Author': 'a', 'BadgeName': '00001', 'Created': 1, 'Modified': 1},
            # a description long enough for the pop-up's four lines, as some of the real set's are
            {'ID': 7002, 'Title': 'Third Frame', 'Flags': 3, 'Points': 2,
             'Description': 'Play until the third frame of the game has gone by, however long that takes: '
                            'a description long enough to need three or four lines of the pop-up it is shown in',
             'MemAddr': '1=1.3.', 'Author': 'a', 'BadgeName': '00002', 'Created': 1, 'Modified': 1},
            {'ID': 7003, 'Title': 'From The Map', 'Description': 'Read the map', 'Flags': 3, 'Points': 1,
             'MemAddr': '0xH02a8fc=255.5.', 'Author': 'a', 'BadgeName': '00003', 'Created': 1, 'Modified': 1},
            # a challenge that is under way from the first frame and is never earned: its mark shows
            {'ID': 7004, 'Title': 'Under Way', 'Description': 'A challenge that never ends', 'Flags': 3, 'Points': 1,
             'MemAddr': '1=1_T:0=1', 'Author': 'a', 'BadgeName': '00004', 'Created': 1, 'Modified': 1},
            # the same, with a description that names a mission: it is under way everywhere and
            # has its mark only in Depot
            {'ID': 7005, 'Title': 'Depot Only', 'Description': 'Leave Depot without a scratch', 'Flags': 3,
             'Points': 1, 'MemAddr': '1=1_T:0=1', 'Author': 'a', 'BadgeName': '00005', 'Created': 1,
             'Modified': 1}]}]}


def png(colour_type, rows, palette=None):
    """A stand-in PNG of 8-bit samples: ROWS of bytes, each row its pixels' samples."""
    def chunk(name, data):
        return struct.pack('>I', len(data))+name+data+struct.pack('>I', zlib.crc32(name+data))
    width = len(rows[0])//{0: 1, 2: 3, 3: 1, 6: 4}[colour_type]
    data = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', width, len(rows), 8, colour_type, 0, 0, 0))
    if palette:
        data += chunk(b'PLTE', palette)
    return data+chunk(b'IDAT', zlib.compress(b''.join(b'\x00'+row for row in rows)))+chunk(b'IEND', b'')


def badge_answer(name):
    """What the stand-in server sends for badge NAME: (status, bytes)."""
    if name == '00001':  # RGBA: a red square with a clear corner
        return 200, png(6, [b''.join(bytes((200, 40, 40, 0 if x < 16 and y < 16 else 255)) for x in range(64))
                            for y in range(64)])
    if name == '00002':  # a palette of four colours, a quarter each: red and green above blue and yellow
        return 200, png(3, [bytes((x//16)+2*(y//16) for x in range(32)) for y in range(32)],
                        bytes((220, 40, 40, 30, 160, 60, 40, 80, 220, 240, 220, 40)))
    if name == '00003':
        return 200, b'this is not a picture'
    if name == '00004':  # grey, dark at the top left and light at the bottom right: the challenge's
        return 200, png(0, [bytes(2*x+2*y for x in range(64)) for y in range(64)])
    return 404, b'not found'


def answer(form, host=''):
    """The stand-in server's answer to one request's form fields. HOST is this server's
    address, where the set says each badge is."""
    api = form.get('r', '')
    if api == 'login2':
        if form.get('u') == USER and (form.get('t') == TOKEN or form.get('p') == PASSWORD):
            return {'Success': True, 'User': USER, 'Token': TOKEN, 'Score': 100, 'SoftcoreScore': 25, 'Messages': 0}
        return {'Success': False, 'Status': 401, 'Code': 'invalid_credentials', 'Error': 'Invalid credentials'}
    if api == 'achievementsets':
        game = json.loads(json.dumps(GAME_SET))
        for achievement in game['Sets'][0]['Achievements']:
            achievement['BadgeURL'] = f'{host}/Badge/{achievement["BadgeName"]}.png'
            achievement['BadgeLockedURL'] = f'{host}/Badge/{achievement["BadgeName"]}_lock.png'
        return game
    if api == 'awardachievement':
        return {'Success': True, 'Score': 100, 'SoftcoreScore': 27, 'AchievementID': int(form.get('a', '0')),
                'AchievementsRemaining': 1}
    return {'Success': True}


def agent_problems(agents, simulated):
    """What is wrong with AGENTS, the User-Agents a run's requests carried: they share one, in
    RetroAchievements' form, and a run in the tvOS simulator (SIMULATED) names tvOS, which an Apple
    TV build must say though it is an Apple build as a Mac's is (RA-TV)."""
    if len(agents) != 1 or not AGENT.match(agents[0]):
        return [f'requests did not share one well-formed User-Agent: {agents}']
    if simulated and '(tvOS)' not in agents[0]:
        return [f'a run in the tvOS simulator did not name tvOS in its User-Agent: {agents[0]}']
    return []


def problems(requests, log, by_password, token=TOKEN, password=PASSWORD):
    """What is wrong with a run: REQUESTS as (form, user agent) in order, LOG the game's output,
    BY_PASSWORD whether the run logged in by the typed password or by the stored token."""
    found = []
    by_api = {}
    for form, _agent in requests:
        by_api.setdefault(form.get('r', ''), form)
    if 'TEST BUILD: requests go to http://127.0.0.1:' not in log:
        return ['the game was not built with -DGE_RETROACHIEVEMENTS=ON -DGE_RA_TEST=ON, or never started its client']
    found += problems_badges(requests, log, by_password)
    for api in ('login2', 'achievementsets', 'startsession', 'awardachievement'):
        if api not in by_api:
            found.append(f'no {api} request reached the server')
    login = by_api.get('login2', {})
    if by_password and (login.get('p') != password or 't' in login):
        found.append('the typed password did not reach the server as it was typed')
    if not by_password and ('p' in login or login.get('t') != token):
        found.append('the stored login was not sent as its token')
    # The two awards are sent as they happen and answered in either order, so every one is read.
    awards = [form for form, _agent in requests if form.get('r') == 'awardachievement']
    for form in [by_api.get('startsession', {'h': '0'})] + awards:
        if form.get('h') != '0':
            found.append(f'{form.get("r")} was not sent in casual mode (h={form.get("h")})')
    if sorted(form.get('a') for form in awards) not in ([], ['7002', '7003']):
        found.append('the awards sent were not the two the build can answer, once each: '
                     f'{sorted(str(form.get("a")) for form in awards)}')
    if 'submitlbentry' in by_api:
        found.append('a leaderboard entry was sent')
    found += agent_problems(sorted({agent for _form, agent in requests}), bool(tvos_sim.where()))
    for line in ('5 achievements, 0 unlocked, 1 unsupported', 'ge: ra: unlocked: Third Frame (2 points)',
                 'ge: ra: challenge began: Under Way\n',
                 'ge: ra: challenge began: Depot Only (not shown: its description names another mission or difficulty)',
                 'ge: ra: unlocked: From The Map (1 points)', 'ge: ra: pop-up: unlock: Third Frame',
                 'ge: ra: pop-up: unlock: From The Map', 'ge: ra: rich presence: the set has a script'):
        if line not in log:
            found.append(f'the log lacks "{line}"')
    if 'ge: ra: achievements paused' in log:
        found.append('achievements were paused in a run with nothing to pause them')
    if not by_password and by_api.get('ping', {}).get('m') != PRESENCE:
        found.append(f'no ping carried the rich presence line (m={by_api.get("ping", {}).get("m")!r})')
    for name, secret in (('token', token), ('password', password)):
        if secret in log:
            found.append(f'the {name} is in the log')
    return found


def problems_badges(requests, log, first):
    """What is wrong with a run's badges (RA-004): FIRST is the run that finds no badge in the
    folder and fetches them all; a later run asks again only for the two that came to nothing."""
    found = []
    asked = sorted(form.get('badge') for form, _agent in requests if form.get('r') == 'badge')
    # the one that is no picture is asked for once; the one not found is asked for again
    failing = ['00003.png', '00005.png', '00005.png']
    expected = sorted(['00001.png', '00002.png', '00004.png']+failing) if first else failing
    if asked != expected:
        found.append(f'the badges asked for were {asked}, not {expected}')
    for line in ('ge: ra: badges: 5 to make ready', 'ge: ra: badge 00003 could not be decoded',
                 'ge: ra: badges: 3 of 5 ready'):
        if line not in log:
            found.append(f'the log lacks "{line}"')
    return found


def badges_settled(log):
    """Whether a login run's LOG shows its badges made ready: the awards can come first where frames
    are slow (the tvOS simulator draws about one a second), and a run ended then has fetched few."""
    return 'ge: ra: badges: 3 of 5 ready' in log


def pause_wait():
    """How many seconds a paused run goes on past the pause, for an unlock that should not come:
    five on a host, where they are 300 frames, and thirty in the tvOS simulator, where five would
    be about five frames."""
    return 30.0 if tvos_sim.where() else 5.0


def badge_files(folder):
    """What is wrong with the run folder's kept badges: the three pictures, as they were sent."""
    kept = folder/'Data'/'RetroAchievements'/'Badges'
    names = sorted(path.name for path in kept.glob('*')) if kept.is_dir() else []
    if names != ['00001.png', '00002.png', '00004.png']:
        return [f'the badges kept are {names}, not the three pictures']
    return [f'{name} was not kept as it was sent' for name in names
            if (kept/name).read_bytes() != badge_answer(name[:-4])[1]]


def problems_paused(requests, log, reason, session, token=TOKEN):
    """What is wrong with a run that fair play pauses for REASON: REQUESTS and LOG as for
    problems(), SESSION whether the run should have started a session (a setting's pause
    does; a debug switch loads the set in spectator mode and starts none)."""
    found = []
    apis = [form.get('r', '') for form, _agent in requests]
    if 'TEST BUILD: requests go to http://127.0.0.1:' not in log:
        return ['the game was not built with -DGE_RETROACHIEVEMENTS=ON -DGE_RA_TEST=ON, or never started its client']
    for api in ('login2', 'achievementsets'):
        if api not in apis:
            found.append(f'no {api} request reached the server')
    if session != ('startsession' in apis):
        found.append('a session was not started' if session else 'a session was started')
    if 'awardachievement' in apis:
        found.append('an achievement was awarded while achievements were paused')
    if f'ge: ra: achievements paused: {reason}' not in log:
        found.append(f'the log lacks "ge: ra: achievements paused: {reason}"')
    for line in ('ge: ra: unlocked:', 'ge: ra: met, not sent:', 'ge: ra: pop-up: unlock:'):
        if line in log:
            found.append(f'the log has "{line}" in a paused run')
    if token in log:
        found.append('the token is in the log')
    return found


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        body = self.rfile.read(int(self.headers.get('Content-Length') or 0)).decode('utf-8', 'replace')
        self._answer(body)

    def do_GET(self):
        path = urlsplit(self.path).path
        if path.startswith('/Badge/'):
            self._badge(path[len('/Badge/'):])
        else:
            self._answer(urlsplit(self.path).query)

    def _badge(self, name):
        with self.server.lock:
            self.server.requests.append(({'r': 'badge', 'badge': name}, self.headers.get('User-Agent', '')))
        status, data = badge_answer(name[:-4] if name.endswith('.png') else '')
        self.send_response(status)
        self.send_header('Content-Type', 'image/png' if status == 200 else 'text/plain')
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _answer(self, query):
        form = {key: values[0] for key, values in parse_qs(query).items()}
        with self.server.lock:
            self.server.requests.append((form, self.headers.get('User-Agent', '')))
        data = json.dumps(answer(form, f'http://127.0.0.1:{self.server.server_address[1]}')).encode('utf-8')
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def log_message(self, *_args):
        pass


def start_server():
    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    server.requests, server.lock = [], threading.Lock()
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


def find_rom():
    candidates = [os.environ.get('GE_ROM'), REPO/'baserom.u.z64']
    if REPO.parent.name == 'worktrees':  # a linked worktree: the main checkout's ROM
        candidates.append(REPO.parents[2]/'baserom.u.z64')
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return Path(candidate)
    raise SystemExit('ra-stub: no ROM; set GE_ROM or put baserom.u.z64 in the repository root')


# What a Mac's --env may not name (the macOS rules in native_64bit_rules.md): run_environment sets
# them, so that a run is hidden, out of the Dock and kept to its own folder.
REFUSED_ENV = ('SDL_VIDEODRIVER', 'GE_WINDOW_HIDDEN', 'SDL_MAC_BACKGROUND_APP', 'HOME', 'GE_ICON_CACHE_DIR')


def run_environment(folder, visible, platform=sys.platform):
    """What a run of the game in FOLDER adds to its environment on PLATFORM. Everywhere a run that
    is not VISIBLE makes its window and never shows it. On a Mac (RA-MAC) it also stays out of the
    Dock, and every run, visible or not, has a home and a weapon icon cache made inside FOLDER:
    no automated run on a Mac reads or writes the player's folder or the icon cache in the real
    home. The runs of one folder share them, as they share its login file."""
    env = {} if visible else {'GE_WINDOW_HIDDEN': '1'}
    if platform != 'darwin':
        return env
    home, icons = folder/'home', folder/'icons'
    home.mkdir(exist_ok=True)
    icons.mkdir(exist_ok=True)
    env.update(SDL_VIDEODRIVER='cocoa', HOME=str(home), GE_ICON_CACHE_DIR=str(icons))
    if not visible:
        env['SDL_MAC_BACKGROUND_APP'] = '1'
    return env


# An absolute GE_DATA_ROOT takes the game's root (port/src/main.c) from the run folder, where
# every check here reads and where a Mac's run must stay: no run is given one, on any host.
ROOT_ENV = 'GE_DATA_ROOT'


def refused_env(extra, platform=sys.platform):
    """The names in EXTRA, a run's --env, that a run on PLATFORM sets or clears itself."""
    own = REFUSED_ENV if platform == 'darwin' else ()
    return sorted(name for name in extra if name in own or name == ROOT_ENV)


def launch_environment(env, folder, visible, platform=sys.platform):
    """The environment a run of the game in FOLDER starts with: ENV without GE_DATA_ROOT, then
    run_environment's set, last, so that nothing a caller or the shell gave overrides it."""
    launched = {name: value for name, value in env.items() if name != ROOT_ENV}
    launched.update(run_environment(folder, visible, platform))
    return launched


def login_private(folder, platform=sys.platform):
    """What is wrong with who may read the login file a run left in FOLDER: off Windows the file
    is its owner's alone (0600) in a folder that is (0700), as port_ra_login.c makes them."""
    login = folder/'Data'/'RetroAchievements'/'login.ini'
    if platform == 'win32' or not login.is_file():
        return []
    found = []
    mode = login.stat().st_mode & 0o777
    if mode != 0o600:
        found.append(f'the login file can be read by others (mode {mode:o}, not 600)')
    mode = login.parent.stat().st_mode & 0o777
    if mode != 0o700:
        found.append(f"the login file's folder can be listed by others (mode {mode:o}, not 700)")
    return found


def run_game(exe, rom, folder, host, seconds, visible, how, done, ini=b'', switches=None, extra=None):
    """Run a copy of EXE in FOLDER until DONE(the log so far) or SECONDS pass; returns what it
    logged. HOW names the run ('password' types the login, the others use the stored token),
    INI is its midas.ini, SWITCHES more of its environment and EXTRA the caller's own additions
    (--env). Pictures and sound the run wrote in FOLDER (GE_SHOT; GE_AUDIO_CAPTURE given a bare
    file name ending .wav) are moved to a folder of its name."""
    copy = folder/exe.name
    shutil.copy2(exe, copy)
    for dll in exe.parent.glob('*.dll'):
        shutil.copy2(dll, folder/dll.name)
    (folder/'midas.ini').write_bytes(ini)
    env = dict(os.environ)
    env.update(GE_ROM=str(rom), GE_RA_TEST_HOST=host, GE_NOMSGBOX='1', GE_NOUPDATE='1', GE_NOINPUT='1',
               GE_FRAMES='2000000000', SDL_AUDIODRIVER='dummy')
    if how == 'password':
        env.update(GE_CONSOLE='1', GE_CONCMD=f'ra login {USER}', MIDAS_RA_TEST_PASSWORD=PASSWORD)
    env.update(switches or {})
    env.update(extra or {})
    # Under tvos_sim.py (RA-TV) the copy runs in the tvOS simulator: started by simctl, given its
    # variables as simctl passes them and none of the Mac's window ones. Its root is still FOLDER,
    # the copy's own, so every check reads the same files.
    env = tvos_sim.environment(launch_environment(env, folder, visible), folder)
    if tvos_sim.where():
        # tvos_sim passes on what a harness set or changed; a GE_ROM the shell already named is
        # neither, and the game still needs it.
        env[tvos_sim.CHILD_PREFIX+'GE_ROM'] = str(rom)
    log = folder/f'{how}.txt'
    try:
        with open(log, 'w', encoding='utf-8') as out:
            process = subprocess.Popen(tvos_sim.launch(copy), cwd=folder, env=env, stdout=out,
                                       stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic()+seconds
                while time.monotonic() < deadline and process.poll() is None:
                    if done(log.read_text(encoding='utf-8', errors='replace')):
                        break
                    time.sleep(0.25)
                time.sleep(1.0)  # let the last answer reach the game and its log
            finally:
                process.kill()  # this run's own process
                process.wait()
    finally:
        tvos_sim.end(copy)  # in the simulator the game can outlive the simctl that started it
        copy.unlink(missing_ok=True)  # an audit's executable never outlives its run
    for shot in sorted(folder.glob('shot_*.bmp'))+sorted(folder.glob('*.wav')):
        (folder/how).mkdir(exist_ok=True)
        shot.replace(folder/how/shot.name)
    return log.read_text(encoding='utf-8', errors='replace')


def leaked(folder, token=TOKEN, password=PASSWORD):
    """What is wrong with the run folder's files: the token anywhere but the login file, the
    password anywhere at all, or a login file that is not the name and the token."""
    found = []
    for path in sorted(folder.rglob('*')):
        if not path.is_file():
            continue
        data, name = path.read_bytes(), str(path.relative_to(folder))
        if password.encode() in data:
            found.append(f'the password is in {name}')
        if token.encode() in data and path.name != 'login.ini':
            found.append(f'the token is in {name}')
    stored = folder/'Data'/'RetroAchievements'/'login.ini'
    text = stored.read_text(encoding='utf-8', errors='replace') if stored.is_file() else ''
    if f'username={USER}\n' not in text or f'token={token}\n' not in text:
        found.append('the login file does not hold the name and the token')
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--exe', type=Path, required=True, help='a game built with GE_RA_TEST=ON')
    parser.add_argument('--seconds', type=float, default=90.0, help='the longest the game runs (default 90)')
    parser.add_argument('--visible', action='store_true', help='show the game window (hidden by default)')
    parser.add_argument('--keep', action='store_true', help='keep the run folder, for its log')
    parser.add_argument('--env', action='append', default=[], metavar='NAME=VALUE',
                        help="more of each run's environment, for a look by eye: with --keep, GE_SHOT=120 "
                             "leaves every 120th frame's picture in a folder for each run")
    args = parser.parse_args()
    exe = args.exe.resolve()
    if not exe.is_file():
        parser.error(f'no such executable: {exe}')
    if any('=' not in item for item in args.env):
        parser.error('--env takes NAME=VALUE')
    extra = dict(item.split('=', 1) for item in args.env)
    if refused_env(extra):
        parser.error(f"--env cannot set {', '.join(refused_env(extra))}: each run sets or clears it itself")
    rom = find_rom()
    server = start_server()
    host = f'http://127.0.0.1:{server.server_address[1]}'
    folder = Path(tempfile.mkdtemp(prefix='midas-ra-stub-'))
    try:
        def asked(api, times=1):
            with server.lock:
                return sum(form.get('r') == api for form, _agent in server.requests) >= times

        def paused_a_while():
            """A run's end: a while past the pause (pause_wait), for an unlock that should not come."""
            began = []

            def done(log):
                if PAUSED in log and not began:
                    began.append(time.monotonic())
                return bool(began) and time.monotonic()-began[0] > pause_wait()
            return done

        runs = (
            ('password', lambda log: asked('awardachievement', 2) and badges_settled(log), {}, lambda requests, log:
             problems(requests, log, True)+leaked(folder)+login_private(folder)+badge_files(folder)),
            # the first ping comes half a minute after the set loads
            ('token', lambda log: asked('awardachievement', 2) and asked('ping') and badges_settled(log), {},
             lambda requests, log:
             problems(requests, log, False)+leaked(folder)+login_private(folder)+badge_files(folder)),
            ('setting', paused_a_while(), {'ini': b'[display]\nenemy_xray=1\n'}, lambda requests, log:
             problems_paused(requests, log, 'Enemy X-Ray', True)+leaked(folder)),
            ('reinforcements', paused_a_while(), {'ini': b'[display]\nreinforcements=2\n'}, lambda requests, log:
             problems_paused(requests, log, 'Reinforcements', True)+leaked(folder)),
            *((how, paused_a_while(), {'ini': f'[display]\n{key}={value}\n'.encode()}, lambda requests, log, name=name:
               problems_paused(requests, log, name, True)+leaked(folder)) for how, key, value, name in (
                   ('noclip', 'allow_noclip', 1, 'Allow Noclip'),
                   ('aimbot', 'ads_aim_assist', 4, 'ADS Aim Assist'), ('reload', 'reload_speed', 0, 'Reload Speed'),
                   ('capacity', 'ammo_capacity', 0, 'Ammo Capacity'), ('pickups', 'ammo_pickups', 5, 'Ammo Pickups'),
                   ('cooldown', 'damage_cooldown', 3, 'Damage Cooldown'),
                   ('train', 'fix_xenia_time', 1, 'Train Patch'))),
            ('cutscene', paused_a_while(), {'ini': b'[input]\ncutscene_actions=1\n'}, lambda requests, log:
             problems_paused(requests, log, 'Cutscene Actions', True)+leaked(folder)),
            ('switch', paused_a_while(), {'switches': {'GE_INVIS': '1'}}, lambda requests, log:
             problems_paused(requests, log, 'GE_INVIS', False)+leaked(folder)),
        )
        found = []
        for how, done, more, check in runs:
            with server.lock:
                server.requests.clear()
            log = run_game(exe, rom, folder, host, args.seconds, args.visible, how, done, extra=extra, **more)
            with server.lock:
                requests = list(server.requests)
            print(f'ra-stub: {how} run: {len(requests)} requests:',
                  ' '.join(form.get('r', '?') for form, _agent in requests))
            for line in log.splitlines():
                if line.startswith(('ge: ra:', 'ra:')):
                    print('   ', line)
            found += [f'{how} run: {line}' for line in check(requests, log)]
            if found:
                break
        for line in found:
            print('ra-stub: FAIL:', line)
        if not found:
            print('ra-stub: PASS')
        return 1 if found else 0
    finally:
        server.shutdown()
        if args.keep:
            print('ra-stub: kept', folder)
        else:
            shutil.rmtree(folder, ignore_errors=True)


if __name__ == '__main__':
    sys.exit(main())
