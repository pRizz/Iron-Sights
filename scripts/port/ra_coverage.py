"""RetroAchievements coverage against the real set (FORK-136, RA-002;
scripts/port/retro_achievements_plan.md), and what the set's logic costs a
frame (RA-003).

    python scripts/port/ra_coverage.py --exe build_win/IronSights.exe
    python scripts/port/ra_coverage.py --exe build_win/IronSights.exe --stage 33 --frames 3600

Runs a study build (`worktree_build.py --define GE_RETROACHIEVEMENTS=ON
--define GE_RA_STUDY=ON`) once, hidden and silent, in its own folder, with
GE_RA_STUDY_REPORT=1: the game logs in to RetroAchievements with the
owner's stored login, loads the set for its ROM, writes `ra report`'s file
and is stopped. The file is copied to --out (default: build_win/ra-study in
this checkout, which Git ignores) and the run's folder is deleted.

The run loads the set in rcheevos' spectator mode: it starts no session on
RetroAchievements and can send no unlock, whatever the set's logic meets.
With --stage the game goes straight into that mission (GE_STAGE's number),
and --frames is how many frames the set's logic runs before the report is
written; the run then prints what rc_client_do_frame cost a frame. --shots
keeps pictures of the run, and GE_JOYPORT_AUTO in the environment presses a
control in it (`achievement_challenges:1500` at the 1500th pad read).

This is the one hidden run that reaches RetroAchievements, and it uses the
owner's account: run it only as the owner, or when the owner has said a
session may. It needs the login the owner made in the game (`ra login`),
which it copies into the run's folder as bytes, never reads or prints, and
deletes with the folder. The report lists what RetroAchievements' set
reads: it stays on this machine and is never committed.

On a Mac (RA-MAC) --login has no default and names the login file of the
development tree the owner logged in from
(build/mac/<tree>/Data/RetroAchievements/login.ini): a bundled game keeps
its login in the player's folder, which no automated run reads. The report
goes to build/mac/ra-study, and the run is hidden, out of the Dock and kept
to its own folder as the stand-in server's are.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ra_stub_server  # noqa: E402 (the ROM lookup)

REPO = Path(__file__).resolve().parents[2]
LOGIN = Path('Data')/'RetroAchievements'/'login.ini'
REPORT = Path('Data')/'RetroAchievements'/'coverage.txt'
WRITTEN = 'ge: ra: study report written'
SHOWN = ('ge: ra: STUDY RUN', 'ge: ra: client ready', 'ge: ra: login failed',
         'ge: ra: game "', 'ge: ra: the game was not loaded', 'ge: ra: no HTTPS',
         "ge: ra: study: the set's logic", 'ge: ra: study: records', 'ge: ra: met, not sent', 'ge: ra: unlocked',
         'ge: ra: server warning', 'ge: ra: rich presence', 'ge: ra: achievements paused', 'ge: ra: challenge',
         WRITTEN)


def main_build(repo=REPO):
    """The folder the owner plays from: the main checkout's build_win."""
    main = repo.parents[2] if repo.parent.name == 'worktrees' else repo
    return main/'build_win'


def default_out(platform=sys.platform):
    """Where the report is kept: a Mac's run output lives under build/mac, never build_win."""
    return REPO/'build'/'mac'/'ra-study' if platform == 'darwin' else REPO/'build_win'/'ra-study'


def default_login(platform=sys.platform):
    """The login a run copies when --login names none. A Mac has no such default: a bundled
    game keeps its login in the player's folder, which no automated run reads, so --login names
    a development tree's own (build/mac/<tree>/Data/RetroAchievements/login.ini)."""
    return None if platform == 'darwin' else main_build()/LOGIN


def summary(report_text):
    """The report's lines that carry no reference: the client, the game and the counts."""
    return [line for line in report_text.splitlines() if line.startswith(('client:', 'game:', 'achievements:'))]


def run(exe, rom, login, folder, seconds, visible, stage=None, frames=None, shots=None):
    """Run a copy of EXE in FOLDER until its report is written or SECONDS pass; returns its log.
    STAGE starts that mission (GE_STAGE) and FRAMES is how long the set's logic runs first.
    SHOTS leaves every SHOTS-th frame's picture in FOLDER (GE_SHOT)."""
    copy = folder/exe.name
    shutil.copy2(exe, copy)
    for dll in exe.parent.glob('*.dll'):
        shutil.copy2(dll, folder/dll.name)
    (folder/LOGIN).parent.mkdir(parents=True)
    shutil.copyfile(login, folder/LOGIN)
    (folder/'midas.ini').write_bytes(b'')
    env = dict(os.environ)
    env.update(GE_ROM=str(rom), GE_RA_STUDY_REPORT='1', GE_NOMSGBOX='1', GE_NOUPDATE='1', GE_NOINPUT='1',
               GE_FRAMES='2000000000', SDL_AUDIODRIVER='dummy')
    if stage is not None:
        env['GE_STAGE'] = str(stage)
    if frames is not None:
        env['GE_RA_STUDY_FRAMES'] = str(frames)
    if shots is not None:
        env['GE_SHOT'] = str(shots)
    env = ra_stub_server.launch_environment(env, folder, visible)
    log = folder/'log.txt'
    try:
        with open(log, 'w', encoding='utf-8') as out:
            process = subprocess.Popen([str(copy)], cwd=folder, env=env, stdout=out, stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic()+seconds
                while time.monotonic() < deadline and process.poll() is None:
                    if WRITTEN in log.read_text(encoding='utf-8', errors='replace'):
                        break
                    time.sleep(0.5)
            finally:
                process.kill()  # this run's own process
                process.wait()
    finally:
        copy.unlink(missing_ok=True)  # an audit's executable never outlives its run
    return log.read_text(encoding='utf-8', errors='replace')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--exe', type=Path, required=True, help='a game built with GE_RA_STUDY=ON')
    parser.add_argument('--login', type=Path, default=default_login(),
                        help="the owner's login file (default: the main checkout's build_win; a Mac has no "
                             "default and takes a development tree's own)")
    parser.add_argument('--out', type=Path, default=default_out(),
                        help='where the report is kept (default: build_win/ra-study, or build/mac/ra-study on '
                             'a Mac; ignored by Git)')
    parser.add_argument('--seconds', type=float, default=120.0, help='the longest the game runs (default 120)')
    parser.add_argument('--stage', type=int, help="a mission to play the frames in, by GE_STAGE's number (33 is Dam)")
    parser.add_argument('--frames', type=int,
                        help="frames of the set's logic before the report is written (default 60)")
    parser.add_argument('--shots', type=int, metavar='N',
                        help="keep every Nth frame's picture in OUT/shots, to see the pop-ups and challenge "
                             "marks the real set gives; they show the set's text, so they stay local too")
    parser.add_argument('--visible', action='store_true', help='show the game window (hidden by default)')
    args = parser.parse_args()
    exe = args.exe.resolve()
    if not exe.is_file():
        parser.error(f'no such executable: {exe}')
    if args.login is None:
        parser.error("on a Mac --login names the login file of the tree the owner logged in from: "
                     "build/mac/<tree>/Data/RetroAchievements/login.ini")
    if not args.login.is_file():
        parser.error(f'no stored login at {args.login}: log in once in the game (ra login <username>)')
    rom = ra_stub_server.find_rom()
    folder = Path(tempfile.mkdtemp(prefix='midas-ra-coverage-'))
    try:
        log = run(exe, rom, args.login, folder, args.seconds, args.visible, args.stage, args.frames, args.shots)
        if args.shots is not None:
            shots = args.out/'shots'
            shutil.rmtree(shots, ignore_errors=True)  # the last run's
            shots.mkdir(parents=True)
            for shot in sorted(folder.glob('shot_*.bmp')):
                shutil.move(str(shot), str(shots/shot.name))
            print('ra-coverage: pictures kept in', shots, '(local only)')
        for line in log.splitlines():
            if line.startswith(SHOWN):
                print('   ', line)
        written = folder/REPORT
        if WRITTEN not in log or not written.is_file():
            print('ra-coverage: FAIL: no report was written (is this a GE_RA_STUDY build, and is the login still good?)')
            return 1
        args.out.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(written, args.out/'coverage.txt')
        for line in summary(written.read_text(encoding='utf-8', errors='replace')):
            print('   ', line)
        print('ra-coverage: report kept at', args.out/'coverage.txt', '(local only: never commit or share it)')
        return 0
    finally:
        shutil.rmtree(folder, ignore_errors=True)  # with the copy of the login


if __name__ == '__main__':
    sys.exit(main())
