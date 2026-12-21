"""RetroAchievements end to end, against a stand-in server on this machine
(FORK-136, RA-001; scripts/port/retro_achievements_plan.md).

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
casual mode and under one User-Agent, with the token in no log.

Nothing here reaches RetroAchievements, and the set is nothing like a real
one. A release build ignores GE_RA_TEST_HOST: only a GE_RA_TEST build reads
it, and only for an address on 127.0.0.1. Needs the ROM (GE_ROM, or
baserom.u.z64 in the repository root or the main checkout's).
"""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from urllib.parse import parse_qs, urlsplit

REPO = Path(__file__).resolve().parents[2]
USER = 'tester'
TOKEN = 'StubTokenNotARealOne0123'
PASSWORD = 'Stub-pass.word_not!real?9'
AGENT = re.compile(r'^IronSights/\d+(-g[0-9a-f]+)? \((Windows|Linux)\) rcheevos/\d+\.\d+')
GAME_SET = {
    'Success': True, 'GameId': 4242, 'Title': 'Stub Game', 'ConsoleId': 2,
    'ImageIconUrl': 'http://127.0.0.1/Images/000001.png', 'RichPresenceGameId': 4242, 'RichPresencePatch': '',
    'Sets': [{
        'AchievementSetId': 4243, 'GameId': 4242, 'Title': None, 'Type': 'core',
        'ImageIconUrl': 'http://127.0.0.1/Images/000001.png', 'Leaderboards': [],
        'Achievements': [
            {'ID': 7001, 'Title': 'Reads The Heap', 'Description': 'd', 'Flags': 3, 'Points': 5,
             'MemAddr': '0xH300000=3', 'Author': 'a', 'BadgeName': '00001', 'Created': 1, 'Modified': 1},
            {'ID': 7002, 'Title': 'Third Frame', 'Description': 'd', 'Flags': 3, 'Points': 2,
             'MemAddr': '1=1.3.', 'Author': 'a', 'BadgeName': '00002', 'Created': 1, 'Modified': 1},
            {'ID': 7003, 'Title': 'From The Map', 'Description': 'd', 'Flags': 3, 'Points': 1,
             'MemAddr': '0xH02a8fc=255.5.', 'Author': 'a', 'BadgeName': '00003', 'Created': 1, 'Modified': 1}]}]}


def answer(form):
    """The stand-in server's answer to one request's form fields."""
    api = form.get('r', '')
    if api == 'login2':
        if form.get('u') == USER and (form.get('t') == TOKEN or form.get('p') == PASSWORD):
            return {'Success': True, 'User': USER, 'Token': TOKEN, 'Score': 100, 'SoftcoreScore': 25, 'Messages': 0}
        return {'Success': False, 'Status': 401, 'Code': 'invalid_credentials', 'Error': 'Invalid credentials'}
    if api == 'achievementsets':
        return GAME_SET
    if api == 'awardachievement':
        return {'Success': True, 'Score': 100, 'SoftcoreScore': 27, 'AchievementID': int(form.get('a', '0')),
                'AchievementsRemaining': 1}
    return {'Success': True}


def problems(requests, log, by_password, token=TOKEN, password=PASSWORD):
    """What is wrong with a run: REQUESTS as (form, user agent) in order, LOG the game's output,
    BY_PASSWORD whether the run logged in by the typed password or by the stored token."""
    found = []
    by_api = {}
    for form, _agent in requests:
        by_api.setdefault(form.get('r', ''), form)
    if 'TEST BUILD: requests go to http://127.0.0.1:' not in log:
        return ['the game was not built with -DGE_RETROACHIEVEMENTS=ON -DGE_RA_TEST=ON, or never started its client']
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
    agents = sorted({agent for _form, agent in requests})
    if len(agents) != 1 or not AGENT.match(agents[0]):
        found.append(f'requests did not share one well-formed User-Agent: {agents}')
    for line in ('3 achievements, 0 unlocked, 1 unsupported', 'ge: ra: unlocked: Third Frame (2 points)',
                 'ge: ra: unlocked: From The Map (1 points)'):
        if line not in log:
            found.append(f'the log lacks "{line}"')
    for name, secret in (('token', token), ('password', password)):
        if secret in log:
            found.append(f'the {name} is in the log')
    return found


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        body = self.rfile.read(int(self.headers.get('Content-Length') or 0)).decode('utf-8', 'replace')
        self._answer(body)

    def do_GET(self):
        self._answer(urlsplit(self.path).query)

    def _answer(self, query):
        form = {key: values[0] for key, values in parse_qs(query).items()}
        with self.server.lock:
            self.server.requests.append((form, self.headers.get('User-Agent', '')))
        data = json.dumps(answer(form)).encode('utf-8')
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


def run_game(exe, rom, folder, host, seconds, visible, by_password, done):
    """Run a copy of EXE in FOLDER until DONE() or SECONDS pass; returns what it logged."""
    copy = folder/exe.name
    shutil.copy2(exe, copy)
    for dll in exe.parent.glob('*.dll'):
        shutil.copy2(dll, folder/dll.name)
    (folder/'midas.ini').write_bytes(b'')
    env = dict(os.environ)
    env.update(GE_ROM=str(rom), GE_RA_TEST_HOST=host, GE_NOMSGBOX='1', GE_NOUPDATE='1', GE_NOINPUT='1',
               GE_FRAMES='2000000000', SDL_AUDIODRIVER='dummy')
    if by_password:
        env.update(GE_CONSOLE='1', GE_CONCMD=f'ra login {USER}', MIDAS_RA_TEST_PASSWORD=PASSWORD)
    if not visible:
        env['GE_WINDOW_HIDDEN'] = '1'
    log = folder/('password.txt' if by_password else 'token.txt')
    try:
        with open(log, 'w', encoding='utf-8') as out:
            process = subprocess.Popen([str(copy)], cwd=folder, env=env, stdout=out, stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic()+seconds
                while time.monotonic() < deadline and process.poll() is None and not done():
                    time.sleep(0.25)
                time.sleep(1.0)  # let the last answer reach the game and its log
            finally:
                process.kill()  # this run's own process
                process.wait()
    finally:
        copy.unlink(missing_ok=True)  # an audit's executable never outlives its run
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
    args = parser.parse_args()
    exe = args.exe.resolve()
    if not exe.is_file():
        parser.error(f'no such executable: {exe}')
    rom = find_rom()
    server = start_server()
    host = f'http://127.0.0.1:{server.server_address[1]}'
    folder = Path(tempfile.mkdtemp(prefix='midas-ra-stub-'))
    try:
        def awarded():
            with server.lock:
                return any(form.get('r') == 'awardachievement' for form, _agent in server.requests)

        found = []
        for by_password in (True, False):
            with server.lock:
                server.requests.clear()
            log = run_game(exe, rom, folder, host, args.seconds, args.visible, by_password, awarded)
            with server.lock:
                requests = list(server.requests)
            how = 'password' if by_password else 'token'
            print(f'ra-stub: {how} login: {len(requests)} requests:',
                  ' '.join(form.get('r', '?') for form, _agent in requests))
            for line in log.splitlines():
                if line.startswith(('ge: ra:', 'ra:')):
                    print('   ', line)
            found += [f'{how} login: {line}' for line in problems(requests, log, by_password)+leaked(folder)]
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
