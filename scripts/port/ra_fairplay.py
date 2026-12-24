#!/usr/bin/env python3
"""Every Iron Sights setting has a decision on achievements (AGENTS.md, FORK-136).

ra_fairplay_reviewed.txt says of each setting this fork adds whether it
pauses achievements or leaves them active, and why. This fails when a
setting in port_options.c has no line there, when a line names no setting,
and when the settings marked "pauses" are not the ones portRaGameFairInput
(port/src/port_ra_game.c) reads. An upstream setting may have a line too.

    python scripts/port/ra_fairplay.py
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import settings_placement as placement  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
GAME = 'port/src/port_ra_game.c'
REVIEWED = Path(__file__).with_name('ra_fairplay_reviewed.txt')
LINE = re.compile(r'(pauses|active) ((?:[a-z0-9_]+ ?)+): (\S.*)')
INPUT = re.compile(r'^void portRaGameFairInput\(.*?^\}', re.S | re.M)
READ = re.compile(r'raOption\("([a-z0-9_]+)"')
# Settings the function reads through their owner's own call, not by key.
CALLS = {'portUnlockAll(': 'unlock_all', 'portReinforcementsSetting(': 'reinforcements'}


def read_reviewed(text):
    """({key: 'pauses' or 'active'}, errors)"""
    decisions, errors = {}, []
    for number, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        match = LINE.fullmatch(line)
        if match is None:
            errors.append(f'{REVIEWED.name}:{number}: not "pauses KEY ...: why" or "active KEY ...: why"')
            continue
        for key in match[2].split():
            if key in decisions:
                errors.append(f'{key}: decided twice in {REVIEWED.name}')
            decisions[key] = match[1]
    return decisions, errors


def keys_read(source):
    """The settings portRaGameFairInput reads."""
    match = INPUT.search(source)
    if match is None:
        return set()
    return set(READ.findall(match[0])) | {key for call, key in CALLS.items() if call in match[0]}


def fairplay_errors(options, upstream, decisions, read):
    """Every setting without a decision, or whose decision the game does not follow."""
    errors = [f'{key}: a new setting with no line in {REVIEWED.name}: does it pause achievements?'
              for key in sorted(options-upstream-set(decisions))]
    errors += [f'{key}: in {REVIEWED.name}, but not a setting in {placement.OPTIONS}'
               for key in sorted(set(decisions)-options)]
    pauses = {key for key, decision in decisions.items() if decision == 'pauses'}
    errors += [f'{key}: pauses in {REVIEWED.name}, but portRaGameFairInput does not read it ({GAME})'
               for key in sorted(pauses-read)]
    errors += [f'{key}: read by portRaGameFairInput ({GAME}), but not marked pauses in {REVIEWED.name}'
               for key in sorted(read-pauses)]
    return errors


def main(argv):
    if len(argv) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    decisions, errors = read_reviewed(REVIEWED.read_text(encoding='utf-8'))
    options = placement.option_keys((ROOT/placement.OPTIONS).read_text(encoding='utf-8'))
    read = keys_read((ROOT/GAME).read_text(encoding='utf-8'))
    errors += fairplay_errors(options, placement.read_upstream(), decisions, read)
    for error in errors:
        print('achievements fair play: ' + error, file=sys.stderr)
    if errors:
        return 1
    print(f'Achievements fair play: every Iron Sights setting is decided; {len(read)} pause.')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
