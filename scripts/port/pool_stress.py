#!/usr/bin/env python3
"""The pool stress test (FORK-146): every level with everything turned up, and how full each pool gets.

    python scripts/port/pool_stress.py                       every level and arena, about ten minutes
    python scripts/port/pool_stress.py archives streets      those only
    python scripts/port/pool_stress.py --exe build_win64/IronSights.exe --out build_win/pool-stress-64

The game reports how full its fixed pools get (port/include/port_pools.h). This plays each level
with the settings that add the most guards, effects and drawing (STRESS below) and ranks the pools
by their fullest moment. It fails when a pool passes 75% of its size, turns a request away, a frame
pool nears the blocks it may add, a drawn thing writes more than room is kept for, or a run crashes
or ends early. A pool that is meant to be fuller has a line in pool_stress_reviewed.txt.

Each level is played four ways (CASES): a tour of every room, a fight, a fight whose dead stay, and
a fight by four players in Co-Op, whose four views are each a whole frame. An arena is played
three ways: a fight by four players, Capture the Flag by four teams in the mirrored arena, and King
of the Hill.
Runs are hidden and silent, several at once, each in its own folder with its own copy of the game.
It needs the ROM, so CI runs only its tests (test_pool_stress.py). scripts/port/pool_stress.md is
the guide.
"""
import argparse
import dataclasses
import os
import re
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import late_load_audit as audit  # noqa: E402

REPO = Path(__file__).resolve().parents[2]
REVIEWED = Path(__file__).with_name('pool_stress_reviewed.txt')
LIMIT = 0.75
MAX_BLOCKS = 15   # PORT_DYN_MAX_BLOCKS (port_dyn.h): a frame pool's half may add this many
FIGHT_TICKS = 5400  # 90 seconds of the game
RUN_TIMEOUT_S = 240

# The settings that put more on screen or in memory, at their heaviest. pool_stress_settings.txt
# decides which are here, and pool_stress_settings.py fails when the two differ.
STRESS = {
    'reinforcements': 5,         # up to 80 guards alive and 240 extra slots
    'enemy_xray': 1, 'enemy_boxes': 1,  # each guard drawn twice more, and a box
    'explosive_rounds': 2, 'explosive_rounds_guards': 1, 'unlimited_explosions': 1,
    'mp_unlimited_explosions': 1,
    'shotgun_tracers': 1, 'decorative_pellets': 1, 'tracer_strength': 400, 'snow_impacts': 1,
    'glass_reflections': 1, 'mission_hints': 1, 'weapon_hud': 1, 'objective_notifications': 1,
    'weapon_hud_icons': 1, 'always_health': 1, 'debrief_hit_map': 1,
    'hit_markers': 1, 'kill_markers': 1, 'damage_indicators': 1, 'show_debug_pos': 1,
    'show_aim_assist_cone': 1, 'ads_aim_assist': 3,  # the cone is drawn only with the assist on
    'hit_sounds': 1, 'projectile_arc': 1, 'hip_arms': 1,
    'reload_speed': 0, 'ammo_capacity': 0,  # instant, unlimited: the gun hardly stops
    'dead_bodies_shootable': 1,
    'dead_bodies_kept': 0,       # Original gives the shared pools the least room; `bodies` keeps 500
}
MODES = {  # an arena's other ways (FORK-148, UPS-010)
    'versus': {},
    'flags': {'GE_MPSCENARIO': '13', 'GE_MPTEAMS': 'rbgy', 'GE_MPTEAMCOUNT': '4', 'GE_MPMIRROR': '1',
              'GE_MPCHEATS': 'highlight'},
    'hill': {'GE_MPSCENARIO': '11'},
}
WEAPONS = {'fight': '14', 'bodies': '24', 'coop': '14'}  # the RC-P90; the grenade launcher, whose arc is drawn


@dataclasses.dataclass(frozen=True)
class Case:
    level: str
    way: str

    @property
    def name(self):
        return f'{self.level}-{self.way}'


@dataclasses.dataclass
class Peak:
    used: int
    size: int
    case: str

    @property
    def share(self):
        return self.used/self.size if self.size else 0.0


@dataclasses.dataclass
class Result:
    """What one run's log says: each pool's fullest moment, and what went wrong."""
    peaks: dict
    problems: list


PEAK = re.compile(r'ge: (?:lp64: peak|pool peak) (.+) (\d+) of (\d+) bytes')
REFUSED = re.compile(r'ge: (?:lp64: )?pool "([^"]+)" exhausted')
GREW = re.compile(r'ge: (graphics buffer|vertex pool) grew: half \d has (\d+) added blocks')
STEP = re.compile(r'ge: (draw step ".*)')
CRASH = re.compile(r'(ge: EXCEPTION .*|ge: FATAL.*|Unknown GBI opcode.*|ge: graphics buffer overrun.*)')
GROWING = ('graphics buffer', 'vertex pool')  # judged by the blocks they add, not by a size that grows


def cases(levels):
    found = []
    for level in levels:
        ways = tuple(MODES) if level in audit.ARENAS else ('tour', 'fight', 'bodies', 'coop')
        found += [Case(level, way) for way in ways]
    return found


def read_log(text, case):
    """The Result of CASE's log TEXT."""
    peaks, problems = {}, []

    def note(pool, used, size):
        peak = Peak(used, size, case)
        if pool not in peaks or peak.share > peaks[pool].share:
            peaks[pool] = peak

    for pool, used, size in PEAK.findall(text):
        if pool not in GROWING:
            note(pool, int(used), int(size))
    for pool, blocks in GREW.findall(text):
        note(f'{pool} blocks', int(blocks), MAX_BLOCKS)
    for pool in dict.fromkeys(REFUSED.findall(text)):
        problems.append(f'{case}: {pool} turned a request away')
    for line in dict.fromkeys(STEP.findall(text)+CRASH.findall(text)):
        problems.append(f'{case}: {line.strip()}')
    return Result(peaks, problems)


def read_reviewed(text):
    """{pool: highest share allowed} from pool_stress_reviewed.txt's `POOL PERCENT%: why` lines."""
    allowed = {}
    for number, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        found = re.fullmatch(r'(.+?) (\d+)%: (\S.*)', line)
        if not found:
            raise ValueError(f'pool_stress_reviewed.txt:{number}: want `POOL PERCENT%: why`')
        allowed[found[1]] = int(found[2])/100
    return allowed


def judge(results, allowed):
    """The pools' fullest moments over RESULTS, fullest first, and every failure."""
    worst, failures = {}, []
    for result in results:
        failures += result.problems
        for pool, peak in result.peaks.items():
            if pool not in worst or peak.share > worst[pool].share:
                worst[pool] = peak
    ranked = sorted(worst.items(), key=lambda item: -item[1].share)
    for pool, peak in ranked:
        limit = allowed.get(pool, LIMIT)
        if peak.share > limit:
            failures.append(f'{pool} reached {peak.share:.0%} of its size, over {limit:.0%} ({peak.case})')
    return ranked, failures


def report(ranked, failures, runs):
    lines = ['| Pool | Fullest | Used | Size | Case |', '| --- | ---: | ---: | ---: | --- |']
    lines += [f'| {pool} | {peak.share:.0%} | {peak.used:,} | {peak.size:,} | {peak.case} |' for pool, peak in ranked]
    lines += ['', f'{runs} runs, {len(failures)} failures']+[f'- {failure}' for failure in failures]
    return '\n'.join(lines)


def ini_lines(case):
    settings = dict(STRESS)
    if case.way == 'bodies':
        settings['dead_bodies_kept'] = 2
    if case.way in MODES:
        settings['mp_overhead_names'] = 1  # upstream's, so not in STRESS
    display = ['fullscreen=window', 'vsync=0', 'maxfps=0', 'texture_pack=0', 'render_thread=1']
    return ['[display]', *display, *(f'{key}={value}' for key, value in settings.items())]


def run_env(case, rom, options):
    env = {name: value for name, value in os.environ.items() if not name.startswith('GE_')}
    env.update(GE_ROM=str(rom), GE_WINDOW='640x360', GE_NOINPUT='1', GE_SEED='1', GE_NOINISAVE='1',
               GE_NOMSGBOX='1', GE_FIXEDTICK='1', GE_NOSLEEP='1', GE_HITCHMS='0', SDL_AUDIODRIVER='dummy',
               GE_FRAMES='2000000000', GE_BENCH='frames.csv')
    env.update(audit.window_env(options))
    env.update(options.env)
    if case.way in MODES:
        env.update(GE_MP=case.level, GE_MPPLAYERS='4', GE_MPDRIVE='1', GE_BENCH_END=str(FIGHT_TICKS))
        env.update(MODES[case.way])
        return env
    env.update(GE_STAGE=case.level, GE_STAGE_AFTER='1', GE_SKIPINTRO='1', GE_CHEATS='invuln')
    if case.way == 'tour':
        env.update(GE_LOADTOUR='24,60')
    else:  # Bond stands and fires, so the guards come to him and die in view
        env.update(GE_DRIVE='3', GE_BENCH_WEAPON=WEAPONS[case.way], GE_BENCH_END=str(FIGHT_TICKS))
    if case.way == 'coop':
        env.update(GE_COOP='4', GE_MPDRIVE='1')
    return env


def take_snapshot(options):
    """Copy the game aside, so a build during the run cannot mix two games."""
    options.snapshot = options.out/'_exe'
    shutil.rmtree(options.snapshot, ignore_errors=True)
    options.snapshot.mkdir(parents=True)
    for source in (options.exe, *options.exe.parent.glob('*.dll')):
        shutil.copy2(source, options.snapshot/source.name)


def play(case, rom, options):
    """Run CASE in its own folder; its Result, with a crash or an early end among the problems."""
    folder = options.out/case.name
    shutil.rmtree(folder, ignore_errors=True)
    (folder/'Data').mkdir(parents=True)
    executable = folder/options.exe.name
    shutil.copy2(options.snapshot/options.exe.name, executable)
    for library in options.snapshot.glob('*.dll'):
        shutil.copy2(library, folder/library.name)
    shutil.copy2(REPO/'tools'/'shaders_base.txt', folder/'Data'/'shaders_base.txt')
    (folder/'midas.ini').write_text('\n'.join(ini_lines(case))+'\n', encoding='utf-8')
    log = folder/'log.txt'
    try:
        with open(log, 'w', encoding='utf-8') as out:
            code = subprocess.run([str(executable)], cwd=folder, env=run_env(case, rom, options), stdout=out,
                                  stderr=subprocess.STDOUT, timeout=RUN_TIMEOUT_S).returncode
    except subprocess.TimeoutExpired:
        code = f'no end in {RUN_TIMEOUT_S} s'
    text = log.read_text(encoding='utf-8', errors='replace')
    result = read_log(text, case.name)
    if code != 0:
        result.problems.append(f'{case.name}: the run ended with {code}')
    if 'room memory' not in result.peaks:
        result.problems.append(f'{case.name}: the level was never played')
    shutil.rmtree(folder) if not (result.problems or options.keep) else executable.unlink(missing_ok=True)
    return result


def parse(argv):
    parser = argparse.ArgumentParser(description=__doc__.split('\n', 1)[0])
    parser.add_argument('levels', nargs='*', help='levels or arenas (default: all)')
    parser.add_argument('--exe', type=Path, default=REPO/'build_win'/'IronSights.exe')
    parser.add_argument('--out', type=Path, default=REPO/'build_win'/'pool-stress')
    parser.add_argument('--jobs', type=int, default=4, help='runs at once')
    parser.add_argument('--env', action='append', default=[], metavar='NAME=VALUE', help='set for every run')
    parser.add_argument('--keep', action='store_true', help='keep every log (default: those of failed runs)')
    parser.add_argument('--visible', action='store_true', help='show the game windows')
    options = parser.parse_args(argv)
    unknown = set(options.levels)-set(audit.SOLO+audit.ARENAS)
    if unknown:
        parser.error(f'unknown level: {", ".join(sorted(unknown))}')
    if any('=' not in item for item in options.env):
        parser.error('--env wants NAME=VALUE')
    options.env = dict(item.split('=', 1) for item in options.env)
    options.levels = options.levels or list(audit.SOLO+audit.ARENAS)
    options.exe, options.out = options.exe.resolve(), options.out.resolve()
    return options


def main(argv=None):
    options = parse(argv)
    rom = audit.find_rom().resolve()
    allowed = read_reviewed(REVIEWED.read_text(encoding='utf-8'))
    audit.wait_until_quiet()
    take_snapshot(options)
    plan, began, results = cases(options.levels), time.monotonic(), []
    with ThreadPoolExecutor(options.jobs) as pool:
        for case, result in zip(plan, pool.map(lambda case: play(case, rom, options), plan)):
            results.append(result)
            print(f'pool-stress: {case.name}: {"; ".join(result.problems) or "ok"}', flush=True)
    shutil.rmtree(options.snapshot)
    ranked, failures = judge(results, allowed)
    text = report(ranked, failures, len(plan))
    (options.out/'report.md').write_text(text+'\n', encoding='utf-8')
    print(f'\n{text}\n\n{time.monotonic()-began:.0f} s; {options.out/"report.md"}')
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
