#!/usr/bin/env python3
"""Every Iron Sights setting has a decision on the pool stress test (AGENTS.md, FORK-146).

pool_stress_settings.txt says of each setting this fork adds whether the
stress test (pool_stress.py) plays with it, because it puts more on the screen
or in memory, or leaves it alone, and why. This fails when a setting in
port_options.c has no line there, when a line names no setting, and when the
settings marked "stress" are not the ones in pool_stress.py's STRESS list. An
upstream setting may have a line too.

    python scripts/port/pool_stress_settings.py
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pool_stress  # noqa: E402
import settings_placement as placement  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DECIDED = Path(__file__).with_name('pool_stress_settings.txt')
LINE = re.compile(r'(stress|none) ((?:[a-z0-9_]+ ?)+): (\S.*)')


def read_decided(text):
    """({key: 'stress' or 'none'}, errors)"""
    decisions, errors = {}, []
    for number, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        match = LINE.fullmatch(line)
        if match is None:
            errors.append(f'{DECIDED.name}:{number}: not "stress KEY ...: why" or "none KEY ...: why"')
            continue
        for key in match[2].split():
            if key in decisions:
                errors.append(f'{key}: decided twice in {DECIDED.name}')
            decisions[key] = match[1]
    return decisions, errors


def stress_errors(options, upstream, decisions, played):
    """Every setting without a decision, or whose decision the stress test does not follow."""
    errors = [f'{key}: a new setting with no line in {DECIDED.name}: does it draw more, or fill memory?'
              for key in sorted(options-upstream-set(decisions))]
    errors += [f'{key}: in {DECIDED.name}, but not a setting in {placement.OPTIONS}'
               for key in sorted(set(decisions)-options)]
    stress = {key for key, decision in decisions.items() if decision == 'stress'}
    errors += [f"{key}: stress in {DECIDED.name}, but not in pool_stress.py's STRESS list"
               for key in sorted(stress-played)]
    errors += [f"{key}: in pool_stress.py's STRESS list, but not marked stress in {DECIDED.name}"
               for key in sorted(played-stress)]
    return errors


def main(argv):
    if len(argv) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    decisions, errors = read_decided(DECIDED.read_text(encoding='utf-8'))
    options = placement.option_keys((ROOT/placement.OPTIONS).read_text(encoding='utf-8'))
    errors += stress_errors(options, placement.read_upstream(), decisions, set(pool_stress.STRESS))
    for error in errors:
        print('pool stress settings: ' + error, file=sys.stderr)
    if errors:
        return 1
    print(f'Pool stress settings: every Iron Sights setting is decided; {len(pool_stress.STRESS)} are played.')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
