#!/usr/bin/env python3
"""Count what Indestructible Props (FORK-141) keeps whole in each level.

Reads the model lists from port/include/port_indestructible_props.h and the
solo levels' setup data under assets/obseg/setup, and prints, for each level
and each setting, how many objects stop breaking; what those objects hold,
which stays in them; and the objects on a list that still break: tagged ones,
ones holding a key or a tagged object, and the header's route blockers. It
fails when a route blocker names no listed prop of its level. Use it after
changing a list or the route blockers, to see what the change reaches.

    python scripts/port/indestructible_props_census.py            every level
    python scripts/port/indestructible_props_census.py --models   also by model

The setup files of Cradle, Egypt and Statue are written in another form and
are not read; the rule still applies there in the game.
"""
import argparse
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HEADER = ROOT / 'port/include/port_indestructible_props.h'
CONSTANTS = ROOT / 'src/bondconstants.h'
SETUPS = [ROOT / 'assets/obseg/setup', ROOT / 'assets/obseg/setup/u']
INVINCIBLE = 0x00020000
INSIDE = 0x00008000  # PROPFLAG_INSIDEANOTHEROBJ: the pad is the offset to the holder
# the setup file of each level the header's route blockers name
STAGE_SETUPS = {'LEVELID_AZTEC': 'UsetupaztZ'}
# setup comment names of the kinds the rule covers (PROPDEF_PROP, _MONITOR,
# _MULTI_MONITOR, _RACK)
KINDS = {'StandardProp', 'SingleMonitor', 'MultiMonitor', 'HangingMonitor'}
LEVELS = {1: 'Crates and Barrels', 2: 'All Clutter'}


def model_numbers():
    """[PROP_ name by model number], from the enum that holds PROP_OIL_DRUM1."""
    text = CONSTANTS.read_text(encoding='utf-8', errors='replace')
    start = text.rfind('enum', 0, text.index('PROP_OIL_DRUM1'))
    body = text[text.index('{', start) + 1:text.index('}', start)]
    return re.findall(r'^\s*(PROP_[A-Z0-9_]+)\s*,', body, re.M)


def model_levels():
    """{PROP_ name: the lowest setting that keeps it whole}"""
    text = HEADER.read_text(encoding='utf-8')
    body = text[text.index('portIndestructiblePropsModelLevel'):]
    body = body[:body.index('default:')]
    levels, pending = {}, []
    for token in re.finditer(r'case (PROP_[A-Z0-9_]+):|return PORT_INDESTRUCTIBLE_PROPS_(\w+);', body):
        if token.group(1):
            pending.append(token.group(1))
        else:
            level = {'CRATES': 1, 'CLUTTER': 2}[token.group(2)]
            levels.update((name, level) for name in pending)
            pending = []
    return levels


def route_blockers():
    """{setup file stem: {pad}} from portIndestructiblePropsRouteBlocker"""
    text = HEADER.read_text(encoding='utf-8')
    body = text[text.index('s32 portIndestructiblePropsRouteBlocker'):]
    body = body[:body.index('default:')]
    blockers, stem = {}, None
    for token in re.finditer(r'case (LEVELID_[A-Z0-9_]+):|pad == (\d+)', body):
        if token.group(1):
            if token.group(1) not in STAGE_SETUPS:
                raise SystemExit(f'{token.group(1)}: add its setup file to STAGE_SETUPS')
            stem = STAGE_SETUPS[token.group(1)]
        else:
            blockers.setdefault(stem, set()).add(int(token.group(2)))
    return blockers


def split_top(text):
    out, depth, cur = [], 0, ''
    for ch in text:
        depth += (ch == '(') - (ch == ')')
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    return out + ([cur.strip()] if cur.strip() else [])


def number(token):
    try:
        return int(token, 0)
    except ValueError:
        return None


def signed16(value):
    return value - 0x10000 if value >= 0x8000 else value


def level_objects(path, names):
    """[(kind, model name, tagged, pad, held, needed)] for each breakable
    object of a kind the rule covers in one setup file. held is the
    [(kind, model name)] of everything in it, however deep; needed says
    that one of those is a key or tagged."""
    text = path.read_text(encoding='utf-8', errors='replace')
    entries = {}
    for m in re.finditer(r'/\* Type = ([A-Za-z0-9 ]+); index = (\d+) \*/\s*\n\s*(.*)', text):
        entries[int(m.group(2))] = (m.group(1).strip(), split_top(m.group(3).rstrip(',')))
    tagged = set()
    for index, (kind, tokens) in entries.items():
        word = re.match(r'_mkword\(\s*[^,]+?\s*,\s*(.+)\)$', tokens[1]) if kind == 'Tag' and len(tokens) > 1 else None
        offset = number(word.group(1)) if word else None
        if offset is not None:
            tagged.add(index + signed16(offset))

    def model_pad(tokens):
        word = re.match(r'_mkword\(\s*([^,]+?)\s*,\s*([^,]+?)\s*\)$', tokens[1]) if len(tokens) > 1 else None
        model = number(word.group(1)) if word else None
        name = names[model] if model is not None and 0 <= model < len(names) else str(model)
        return name, (number(word.group(2)) if word else None)

    # the loader hangs an object flagged INSIDE on the object its pad points
    # back to (prop.c), so a holder's contents can themselves hold more
    inside = {}
    for index, (kind, tokens) in entries.items():
        if kind in ('Tag', 'Rename') or len(tokens) < 3 or not (number(tokens[2]) or 0) & INSIDE:
            continue
        pad = model_pad(tokens)[1]
        if pad is not None and signed16(pad) < 0:
            inside.setdefault(index + signed16(pad), []).append(index)

    def contents(index):
        held, needed = [], False
        for child in inside.get(index, []):
            kind = entries[child][0]
            deeper, deeper_needed = contents(child)
            held += [(kind, model_pad(entries[child][1])[0])] + deeper
            needed = needed or deeper_needed or kind == 'Key' or child in tagged
        return held, needed

    found = []
    for index, (kind, tokens) in entries.items():
        if kind not in KINDS or len(tokens) < 3 or (number(tokens[2]) or 0) & INVINCIBLE:
            continue
        name, pad = model_pad(tokens)
        held, needed = contents(index)
        found.append((kind, name, index in tagged, pad, held, needed))
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--models', action='store_true', help='also list the models kept whole')
    args = parser.parse_args()
    names, levels = model_numbers(), model_levels()
    missing = sorted(set(levels) - set(names))
    if missing:
        raise SystemExit(f'not in bondconstants.h: {", ".join(missing)}')
    blockers = route_blockers()
    kept = {1: Counter(), 2: Counter()}
    holders = {1: 0, 2: 0}
    contents = {1: Counter(), 2: Counter()}
    protected, needed_holders, blocking = Counter(), Counter(), Counter()
    unmatched = {(stem, pad) for stem, pads in blockers.items() for pad in pads}
    for folder in SETUPS:
        for path in sorted(folder.glob('Usetup*.c')):
            counts, holding = Counter(), 0
            for kind, name, tagged, pad, held, needed in level_objects(path, names):
                level = levels.get(name)
                if level is None:
                    continue
                if tagged:
                    protected[name] += 1
                    continue
                if pad in blockers.get(path.stem, ()):
                    blocking[f'{path.stem} pad {pad} {name}'] += 1
                    unmatched.discard((path.stem, pad))
                    continue
                if needed:
                    needed_holders[f'{path.stem} {name}'] += 1
                    continue
                holding += bool(held)
                for setting in (1, 2):
                    if level <= setting:
                        counts[setting] += 1
                        kept[setting][name] += 1
                        holders[setting] += bool(held)
                        contents[setting].update(f'{k} {m}' for k, m in held)
            print(f'{path.stem:20} {LEVELS[1]}: {counts[1]:4}   {LEVELS[2]}: {counts[2]:4}'
                  f'   holding something: {holding:3}')
    if unmatched:
        raise SystemExit('route blockers that name no listed, untagged prop: '
                         + ', '.join(f'{stem} pad {pad}' for stem, pad in sorted(unmatched)))
    for setting in (1, 2):
        print(f'\n{LEVELS[setting]}: {sum(kept[setting].values())} objects kept whole in all, '
              f'{holders[setting]} of them holding what follows, which stays in them')
        for name, count in contents[setting].most_common():
            print(f'  {count:4} {name}')
        if args.models:
            print('  by model:')
            for name, count in kept[setting].most_common():
                print(f'  {count:4} {name}')
    print('\nOn a list but tagged, so still breakable:')
    for name, count in protected.most_common():
        print(f'  {count:4} {name}')
    print('\nOn a list but holding a key or a tagged object, so still breakable:')
    for name, count in needed_holders.most_common():
        print(f'  {count:4} {name}')
    print('\nRoute blockers, always breakable:')
    for name, count in blocking.most_common():
        print(f'  {count:4} {name}')


if __name__ == '__main__':
    main()
