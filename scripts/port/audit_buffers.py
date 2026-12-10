"""Inventory tracked buffer-sensitive code; candidates are not confirmed defects.

Run from any directory. Reports stay local under build_win/buffer-audit. Supply
Cppcheck XML to summarize the separately executed compiler-configuration scan.
--leaks turns on LeakSanitizer with the checked-in lsan_suppressions.txt.
--video runs the mission smoke on a GE_VIDEO executable offscreen (on macOS in a hidden Cocoa window),
as lp64_play.py run --video does.
"""
import argparse
from collections import Counter
import contextlib
from concurrent.futures import ThreadPoolExecutor
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import os
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
EXTENSIONS = {'.c', '.cpp', '.cc', '.h', '.hpp', '.inl', '.s', '.ts', '.tsx',
              '.js', '.mjs', '.py', '.sh', '.ps1', '.cs', '.glsl', '.html'}
PATTERNS = {
    'unbounded_text': re.compile(r'\b(?:strcpy|strcat|sprintf|vsprintf|gets)\s*\('),
    'memory_copy': re.compile(r'\b(?:memcpy|memmove|memset|bcopy)\s*\('),
    'allocation': re.compile(r'\b(?:malloc|calloc|realloc|alloca|portAllocHigh|dynAllocate\w*|mempAlloc\w*)\s*\('),
    'binary_io': re.compile(r'\b(?:fread|fwrite|read|readFile|writeFile|DataView|Uint\d+Array)\s*\('),
    'fixed_array': re.compile(r'\b\w+\s*\[\s*(?:\d+|[A-Z][A-Z_0-9]*)\s*\]'),
}
MISSIONS = ('dam', 'facility', 'runway', 'surface', 'bunker1', 'silo', 'frigate',
            'surface2', 'bunker2', 'statue', 'archives', 'streets', 'depot',
            'train', 'jungle', 'control', 'caverns', 'cradle', 'aztec', 'egypt')
LSAN_SUPPRESSIONS = ROOT/'scripts/port/lsan_suppressions.txt'
SANITIZER_ERRORS = ('runtime error:', 'ERROR: AddressSanitizer', 'ERROR: LeakSanitizer')
# TV-004 Task 3: the in-process icon stage's first line; on tvOS it takes a run with no icon cache.
ICON_STAGE_LINE = 'ge: icons: preparing in process'
# A pool too small at 64 bits, a converter's refusal (LP64-004) or any other `ge: lp64:` line outside
# the boot check's informational list fails a mission whatever its exit status. The markers, the list
# and the rule are the boot check's own (lp64_boot.py), loaded by path as lp64_oracle.py loads this
# file, so the two tools cannot drift apart. A 32-bit game prints none of these lines; the oracle
# build's `ge: lp64: oracle:` lines are informational here and judged by lp64_oracle.py's totals.
_lp64_boot_spec = importlib.util.spec_from_file_location('lp64_boot', Path(__file__).with_name('lp64_boot.py'))
lp64_boot = importlib.util.module_from_spec(_lp64_boot_spec)
_lp64_boot_spec.loader.exec_module(lp64_boot)
# The mission smoke's one executable copy (run_copies.py), loaded by path for the same reason.
_run_copies_spec = importlib.util.spec_from_file_location('run_copies', Path(__file__).with_name('run_copies.py'))
_run_copies = importlib.util.module_from_spec(_run_copies_spec)
_run_copies_spec.loader.exec_module(_run_copies)
SharedExecutable = _run_copies.SharedExecutable
# Where a bundled macOS game keeps its settings, under its HOME (macos_platform_cases.PLAYER_FOLDER).
PLAYER_FOLDER = Path('Library/Application Support/Iron Sights')
REFUSAL_MARKERS = lp64_boot.REFUSAL_MARKERS
# The smoke with video takes the play runs' offscreen variables, run folder, wall-clock limit and
# picture rule (LP64-006 Task 10), imported so the two tools cannot drift apart. They sit beside
# this file, the first entry of sys.path both when it runs and when lp64_oracle.py loads it.
import lp64_play_run
import tvos_sim
from lp64_play_cases import Case
from lp64_play_judge import VIDEO_UP, pictures_drawn
VIDEO_DISPLAY = lp64_play_run.Display(video=True)
# In the tvOS simulator, which draws in software at about 2 s a mission frame, a mission with video
# runs with the render thread on, so the game keeps time and draws what it can; with it off (the
# game's choice at the tools' tick rate) every frame is drawn and the smoke would take hours. Owner's
# choice, 2026-12-08 (scripts/port/apple_tv_tv_002.md, decision 1 and Task 5).
SIMULATOR_VIDEO_VARIABLES = {'GE_RENDERTHREAD': '1'}


def sanitizer_env(leaks):
    """detect_leaks=0 keeps the original buffer-only samples; leaks adds LSan."""
    if not leaks:
        return dict(ASAN_OPTIONS='detect_leaks=0')
    return dict(ASAN_OPTIONS='detect_leaks=1',
                LSAN_OPTIONS=f'suppressions={LSAN_SUPPRESSIONS}:print_suppressions=1')


def domain(name):
    if name.startswith(('port/fast3d/glad/', 'port/fast3d/third_party/')):
        return 'runtime-vendor'
    if name.startswith(('assets/', 'port/generated/')):
        return 'generated-assets'
    if name.startswith('port/fast3d/'):
        return 'renderer-desktop'
    if name.startswith('port/web/'):
        return 'web-native-bridge'
    if name.startswith('port/'):
        return 'platform-fork'
    if name.startswith(('src/libultra/', 'src/libultrare/')):
        return 'inherited-audio-library'
    if name.startswith(('src/', 'include/')):
        return 'inherited-engine'
    if name.startswith('web/src/'):
        return 'web-application'
    return 'tooling-and-other'


def source_record(name, raw):
    text = raw.decode('utf-8', errors='replace')
    sites = []
    for line, value in enumerate(text.splitlines(), 1):
        for kind, pattern in PATTERNS.items():
            if pattern.search(value):
                sites.append({'line': line, 'kind': kind})
    return {'path': name, 'domain': domain(name), 'lines': len(text.splitlines()),
            'sha256': hashlib.sha256(raw).hexdigest(), 'sites': sites}


def checker_report(path):
    errors = ET.parse(path).getroot().findall('./errors/error')
    records = []
    for error in errors:
        record = dict(error.attrib)
        record['locations'] = [dict(location.attrib) for location in error.findall('location')]
        records.append(record)
    return {'diagnostics': records, 'ids': dict(Counter(e['id'] for e in records)),
            'severities': dict(Counter(e['severity'] for e in records))}


def video_problem(text):
    """Why the log TEXT of a mission run with video fails the video rule (the GL line and at least
    lp64_play_cases.Case's 30 pictures), or None when it passes."""
    if not VIDEO_UP.search(text):
        return 'missing line: ge: video: window + GL context up'
    pictures = pictures_drawn(text)
    if pictures is None or pictures < Case.pictures:
        return f'{pictures or 0} pictures drawn, expected at least {Case.pictures}'
    return None


def mission_verdict(status, text, frames, timeout=None, video=False):
    """(passed, reason) for one mission's log TEXT and exit STATUS (None: it passed TIMEOUT): the
    stage launched, FRAMES frames ran, no sanitizer report, 64-bit refusal or (VIDEO) video
    problem, and the run was not taken over by the in-process icon stage, which plays its own
    stage before the title on tvOS and still prints the launch and the frame limit (TV-004 Task
    3). The device smoke (tvos_build.py device-smoke) judges its logs by the same rule."""
    refusal = next(iter(lp64_boot.failing_lp64_lines(text.splitlines())), None)
    maybe_video_problem = video_problem(text) if video else None
    maybe_icon_stage = 'icon stage took the run' if ICON_STAGE_LINE in text else None
    passed = (status == 0 and 'GE_STAGE direct launch:' in text
              and f'frame limit reached: frames={frames}' in text
              and not any(error in text for error in SANITIZER_ERRORS)
              and refusal is None and maybe_video_problem is None and maybe_icon_stage is None)
    maybe_timeout = f'timed out after {timeout:.0f} s' if status is None and timeout is not None else None
    return passed, (None if passed else maybe_timeout or refusal or maybe_video_problem or maybe_icon_stage)


def in_place_settings(folder):
    """For a game run where it is (--in-place), inside an app bundle: the bundled game reads its
    settings from the player's folder under the run's HOME (MAC-003), not from the midas.ini
    folder_environment wrote beside the run, so the same file goes there too."""
    root = folder/'home'/PLAYER_FOLDER
    root.mkdir(parents=True, exist_ok=True)
    shutil.copy2(folder/'midas.ini', root/'midas.ini')


def mission_smoke(executable, rom, output, frames, jobs, leaks=False, fixed_tick=False, video=False,
                  visible=False, in_place=False):
    """Every child owns its executable/runtime directory. FIXED_TICK runs one game field a frame
    with the 64-bit census lines, for lp64_census.py. VIDEO runs a GE_VIDEO executable offscreen with
    lp64_play_run's variables, HOME, icon cache and windowed midas.ini in the child's folder, limited
    to lp64_play_run.timeout_seconds(frames) instead of the headless 120 s, and requires the video
    rule (video_problem); in the tvOS simulator with the render thread on (SIMULATOR_VIDEO_VARIABLES).
    IN_PLACE runs EXECUTABLE where it is, unlinked (MAC-004 Task 6: a game
    inside a bundle finds its library there), each mission keeping its HOME, icon cache and log in a
    folder of its own."""
    executable, rom = executable.resolve(strict=True), rom.resolve(strict=True)
    output.parent.mkdir(parents=True, exist_ok=True)

    def check(stage):
        with tempfile.TemporaryDirectory(prefix='midas-buffer-') as temporary:
            folder = Path(temporary)
            child = executable if in_place else shared.place(folder)
            env = {key: value for key, value in os.environ.items() if not key.startswith('GE_')}
            env.update(GE_ROM=str(rom), GE_STAGE=stage, GE_STAGE_AFTER='1',
                       GE_FRAMES=str(frames), GE_SEED='1', GE_CHEATS='invuln,invis',
                       GE_NOINISAVE='1', **sanitizer_env(leaks))
            if fixed_tick:
                # The same game fields at any speed: an emulated 32-bit run and a native 64-bit one,
                # compared by lp64_census.py, otherwise reach different points in their frames. The
                # census lines are a 64-bit build's (a 32-bit build prints none). Without the flag a
                # slow or long frame advances several fields, so a run covers more game time.
                env.update(GE_FIXEDTICK='1', GE_LP64_CENSUS='1')
            timeout = 300 if leaks else 120
            if video:
                env.update(lp64_play_run.VIDEO_VARIABLES)
                if tvos_sim.where():
                    env.update(SIMULATOR_VIDEO_VARIABLES)
                if visible:
                    # One pass a person can watch (MAC-002 Task 9): on macOS the window is shown.
                    for name in lp64_play_run.HIDDEN_VARIABLES:
                        env.pop(name, None)
                env = lp64_play_run.folder_environment(env, folder, VIDEO_DISPLAY)
                if in_place:
                    in_place_settings(folder)
                timeout = lp64_play_run.timeout_seconds(frames)
            log_path = output.parent / (stage + '.log')
            status = None
            with log_path.open('w', encoding='utf-8') as log:
                try:
                    status = tvos_sim.run_child(child, cwd=folder, env=env, stdout=log,
                                                stderr=subprocess.STDOUT, timeout=timeout).returncode
                except subprocess.TimeoutExpired:
                    # A headless mission still stops the smoke at its limit, as before; one with video
                    # fails alone, naming its limit, and the other missions carry on.
                    if not video:
                        raise
            text = log_path.read_text(errors='replace')
            status = tvos_sim.status(status, text)
            refusal = next(iter(lp64_boot.failing_lp64_lines(text.splitlines())), None)
            maybe_video_problem = video_problem(text) if video else None
            passed, reason = mission_verdict(status, text, frames, timeout, video)
            verdict = ': PASS' if passed else ': FAIL' + (f' ({reason})' if reason else '')
            print(stage + verdict, flush=True)
            record = dict(stage=stage, exit=status, passed=passed, refusal=refusal, log=str(log_path))
            if video:
                record.update(pictures=pictures_drawn(text), video_problem=maybe_video_problem)
            return record

    # One copy made before any mission starts, linked into each mission's folder (run_copies.py): a copy
    # made per mission inside the pool raced with the other missions' starts (Text file busy).
    with (contextlib.nullcontext() if in_place else SharedExecutable(executable)) as shared, \
            ThreadPoolExecutor(max_workers=jobs) as pool:
        results = list(pool.map(check, MISSIONS))
    output.write_text(json.dumps(results, indent=2) + '\n', encoding='utf-8')
    return 0 if all(record['passed'] for record in results) else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT/'build_win/buffer-audit/inventory.json')
    parser.add_argument('--cppcheck', type=Path)
    parser.add_argument('--mission-smoke', type=Path, help='An already built headless executable')
    parser.add_argument('--rom', type=Path)
    parser.add_argument('--frames', type=int, default=900)
    parser.add_argument('--jobs', type=int, choices=range(1, 9), default=4)
    parser.add_argument('--leaks', action='store_true', help='Mission smoke with LeakSanitizer enabled')
    parser.add_argument('--fixed-tick', action='store_true',
                        help='Mission smoke at one game field a frame with the 64-bit census lines '
                             '(GE_FIXEDTICK=1, GE_LP64_CENSUS=1), for lp64_census.py')
    parser.add_argument('--video', action='store_true',
                        help='Mission smoke on a GE_VIDEO executable, offscreen (on macOS in a hidden window) as '
                             'lp64_play.py run --video')
    parser.add_argument('--in-place', action='store_true',
                        help='Mission smoke with the executable run where it is, not a copy: one inside an '
                             'app bundle (MAC-004), which finds its library and reads its settings there')
    parser.add_argument('--visible', action='store_true',
                        help='With --video on macOS: show each mission\'s window instead of keeping it hidden '
                             '(use --jobs 1; elsewhere it changes nothing)')
    options = parser.parse_args()
    tvos_sim.announce()
    if options.visible and not options.video:
        parser.error('--visible needs --video: a headless build has no window')
    if options.mission_smoke:
        if not options.rom or not 600 <= options.frames <= 36000:
            parser.error('--mission-smoke needs --rom and 600..36000 frames')
        return mission_smoke(options.mission_smoke, options.rom, options.output,
                             options.frames, options.jobs, options.leaks, options.fixed_tick, options.video,
                             options.visible, options.in_place)
    names = subprocess.check_output(['git', '-C', str(ROOT), 'ls-files', '-z']).decode().split('\0')
    sources = [source_record(name, (ROOT/name).read_bytes()) for name in names
               if Path(name).suffix.lower() in EXTENSIONS and (ROOT/name).is_file()]
    summary = {}
    for record in sources:
        group = summary.setdefault(record['domain'], {'files': 0, 'lines': 0, 'sites': Counter()})
        group['files'] += 1
        group['lines'] += record['lines']
        group['sites'].update(site['kind'] for site in record['sites'])
    report = {'revision': subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD']).decode().strip(),
              'policy': 'Lexical candidates, including comments and tests; no safety verdict is inferred.',
              'domains': summary, 'sources': sources}
    if options.cppcheck:
        report['cppcheck'] = checker_report(options.cppcheck)
    options.output.parent.mkdir(parents=True, exist_ok=True)
    options.output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({'domains': summary, 'report': str(options.output)}, indent=2))


if __name__ == '__main__':
    raise SystemExit(main())
