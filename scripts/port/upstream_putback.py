#!/usr/bin/env python3
"""The put-back ledger of the upstream 1.1.0 merge (FORK-148, UPS-002).

Upstream's Core commit broke nine files up that the fork had changed heavily. The merge takes
upstream's version of each, and every change the fork had made to one is put back by hand. This
tool lists those changes, one row a hunk of the fork's difference from the baseline, in
`scripts/port/upstream_putback.tsv`, so that none is lost without a word:

    python scripts/port/upstream_putback.py make REF      # write the ledger from REF's nine files
    python scripts/port/upstream_putback.py add OLD NEW   # rows for what main changed since
    python scripts/port/upstream_putback.py               # check the ledger, print its counts
    python scripts/port/upstream_putback.py --done        # the same, and fail while a row is pending
    python scripts/port/upstream_putback.py --final       # fail while a row is pending, carried or parked

A row's state is `pending`, `back` (note: the commit), `not-needed` (note: why), `carried` (in the
game, in the fork's own copy of menu code that upstream's Core commit lacks; note: the stage that
moves it onto upstream's file), or `parked` (not in the game; note: the stage that puts it back).
The builder edits state and note by hand; `make` refuses to write over
a ledger that already has a row not pending. `now` is where upstream's Core commit defines the
function the hunk sits in, or where a later upstream commit does when Core lacks it. That lookup is
by the function named in the hunk's header, so it is a guide and not a proof. It reads Git objects
only, and needs upstream's commits fetched.
"""
from __future__ import annotations

import argparse
import collections
import re
import subprocess
import sys
from pathlib import Path
from typing import Iterable, NamedTuple, Optional

ROOT = Path(__file__).resolve().parents[2]
LEDGER = ROOT/'scripts'/'port'/'upstream_putback.tsv'
BASE = 'adfbbf817cda21fe5918a56cf3292f84ed93e9e4'
CORE = '9b25caee8c83cbf3eedd56a3b6034dfa9a5dc4a7'
LAST = '9930e8cc922476274940f2c0f8b5c22e29961cbc'
FILES = ('src/game/front.c', 'port/fast3d/gfx_pc.cpp', 'port/src/input_pc.c', 'port/src/video.c',
         'src/game/options.c', 'port/fast3d/gfx_sdl2.cpp', 'port/src/main.c', 'port/src/libultra_shim.c',
         'src/game/objecthandler_2.c')
COLUMNS = ('id', 'file', 'line', 'added', 'removed', 'function', 'now', 'entries', 'state', 'note')
STATES = ('pending', 'back', 'not-needed', 'carried', 'parked')
NEEDS_NOTE = ('back', 'not-needed', 'carried', 'parked')
UNFINISHED = ('pending', 'carried', 'parked')
HUNK = re.compile(r'^@@ -(\d+)(?:,\d+)? \+\d+(?:,\d+)? @@ ?(.*)$')
CALL = re.compile(r'([A-Za-z_][A-Za-z0-9_]*)\s*\(')
ENTRY = re.compile(r'FORK-\d{3}')
COMMENT = re.compile(r'/\*.*?\*/')
NOT_FUNCTIONS = frozenset(('if', 'while', 'for', 'switch', 'return', 'sizeof', 'defined'))
FILE_SCOPE = '(file scope)'


class Hunk(NamedTuple):
    path: str
    line: int
    added: int
    removed: int
    function: str
    entries: tuple[str, ...]


def git(*args: str) -> str:
    done = subprocess.run(['git', '-C', str(ROOT), *args], capture_output=True, check=True)
    return done.stdout.decode('utf-8', 'replace')


def function_named(context: str) -> str:
    """The function a hunk header's context line names, or FILE_SCOPE."""
    names = [name for name in CALL.findall(context) if name not in NOT_FUNCTIONS]
    return names[-1] if names else FILE_SCOPE


def parse_hunks(path: str, diff: str) -> list[Hunk]:
    """The hunks of one file's unified diff (made with -U0)."""
    hunks: list[Hunk] = []
    for text in diff.splitlines():
        header = HUNK.match(text)
        if header:
            hunks.append(Hunk(path, int(header.group(1)), 0, 0, function_named(header.group(2)), ()))
            continue
        if not hunks or text.startswith(('+++', '---')):
            continue
        last = hunks[-1]
        if text.startswith('+'):
            entries = tuple(sorted(set(last.entries) | set(ENTRY.findall(text))))
            hunks[-1] = last._replace(added=last.added + 1, entries=entries)
        elif text.startswith('-'):
            hunks[-1] = last._replace(removed=last.removed + 1)
    return hunks


def defined_name(line: str) -> Optional[str]:
    """The function a line at column 0 starts to define, or None for a prototype: one that ends in a
    semicolon once its comments are taken off."""
    code = COMMENT.sub('', line).split('//')[0].rstrip()
    if code.endswith(';'):
        return None
    names = [name for name in CALL.findall(code) if name not in NOT_FUNCTIONS]
    return names[0] if names else None


def definitions(ref: str) -> dict[str, list[str]]:
    """Function name -> the files of `ref` that define it: a line at column 0 naming it, with a body."""
    found: dict[str, set[str]] = collections.defaultdict(set)
    lines = git('grep', '-n', '-I', '-E', r'^[A-Za-z_][A-Za-z0-9_ \*:<>,]*\(', ref, '--', 'src', 'port')
    for text in lines.splitlines():
        parts = text.split(':', 3)
        if len(parts) < 4 or parts[1].endswith('_pending.c'):
            continue
        name = defined_name(parts[3])
        if name:
            found[name].add(parts[1])
    return {name: sorted(paths) for name, paths in found.items()}


def where_now(function: str, core: dict[str, list[str]], last: dict[str, list[str]]) -> str:
    if function == FILE_SCOPE:
        return FILE_SCOPE
    if function in core:
        return ' '.join(core[function])
    if function in last:
        return 'absent at Core; later: ' + ' '.join(last[function])
    return 'absent upstream'


def rows_for(old: str, new: str, prefix: str) -> list[dict[str, str]]:
    """Ledger rows for what `new` changed in the nine files since `old`."""
    core, last = definitions(CORE), definitions(LAST)
    rows: list[dict[str, str]] = []
    for path in FILES:
        hunks = parse_hunks(path, git('diff', '-U0', old, new, '--', path))
        for number, hunk in enumerate(hunks, start=1):
            rows.append({'id': f'{prefix}{Path(path).name}#{number}', 'file': path, 'line': str(hunk.line),
                         'added': str(hunk.added), 'removed': str(hunk.removed), 'function': hunk.function,
                         'now': where_now(hunk.function, core, last), 'entries': ' '.join(hunk.entries),
                         'state': 'pending', 'note': ''})
    return rows


def read_ledger(path: Path = LEDGER) -> list[dict[str, str]]:
    lines = [line for line in path.read_text(encoding='utf-8').splitlines() if line and not line.startswith('#')]
    if not lines or tuple(lines[0].split('\t')) != COLUMNS:
        raise ValueError(f'{path.name}: the first row must name the columns {", ".join(COLUMNS)}')
    return [dict(zip(COLUMNS, line.split('\t') + [''] * len(COLUMNS))) for line in lines[1:]]


def write_ledger(rows: Iterable[dict[str, str]], comment: str, path: Path = LEDGER) -> None:
    lines = [f'# {comment}', '\t'.join(COLUMNS)] + ['\t'.join(row[column] for column in COLUMNS) for row in rows]
    path.write_bytes(('\n'.join(lines) + '\n').encode('utf-8'))


def problems(rows: list[dict[str, str]]) -> list[str]:
    """What is wrong with the ledger's rows; empty when nothing is."""
    found: list[str] = []
    seen: set[str] = set()
    for row in rows:
        name = row['id']
        if name in seen:
            found.append(f'{name}: listed twice')
        seen.add(name)
        if row['state'] not in STATES:
            found.append(f'{name}: state {row["state"]!r} is not one of {", ".join(STATES)}')
        elif row['state'] in NEEDS_NOTE and not row['note'].strip():
            found.append(f'{name}: a row that is {row["state"]} says in its note which commit, why, or which stage')
    return found


def summary(rows: list[dict[str, str]]) -> str:
    counts = collections.Counter(row['state'] for row in rows)
    parts = [f'{counts[state]} {state}' for state in STATES if counts[state]]
    return f'{len(rows)} rows: ' + ', '.join(parts)


def command_make(ref: str) -> int:
    if LEDGER.exists() and any(row['state'] != 'pending' for row in read_ledger()):
        print(f'{LEDGER.name} has rows that are no longer pending; add to it instead of making it again', file=sys.stderr)
        return 1
    rows = rows_for(BASE, ref, '')
    write_ledger(rows, f'The fork\'s changes to the nine files upstream broke up, at {git("rev-parse", "--short", ref).strip()}; '
                       f'made by upstream_putback.py. Edit state and note only.')
    print(summary(rows))
    return 0


def command_add(old: str, new: str) -> int:
    rows = read_ledger()
    more = rows_for(old, new, git('rev-parse', '--short', new).strip() + ':')
    known = {row['id'] for row in rows}
    fresh = [row for row in more if row['id'] not in known]
    first = LEDGER.read_text(encoding='utf-8').splitlines()[0].lstrip('# ')
    write_ledger(rows + fresh, first)
    print(f'{len(fresh)} rows added; ' + summary(rows + fresh))
    return 0


def open_rows(rows: list[dict[str, str]], done: bool, final: bool) -> int:
    """How many rows keep a stage (`done`) or the whole merge (`final`) from being finished."""
    if final:
        return sum(1 for row in rows if row['state'] in UNFINISHED)
    return sum(1 for row in rows if row['state'] == 'pending') if done else 0


def command_check(done: bool, final: bool) -> int:
    rows = read_ledger()
    found = problems(rows)
    for line in found:
        print(line, file=sys.stderr)
    print(summary(rows))
    still_open = open_rows(rows, done, final)
    if still_open:
        print(f'{still_open} rows are still {"pending, carried or parked" if final else "pending"}', file=sys.stderr)
    return 1 if found or still_open else 0


def main(argv: Optional[list[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--done', action='store_true', help='fail while a row is pending')
    parser.add_argument('--final', action='store_true', help='fail while a row is pending, carried or parked')
    commands = parser.add_subparsers(dest='command')
    commands.add_parser('make').add_argument('ref')
    add = commands.add_parser('add')
    add.add_argument('old')
    add.add_argument('new')
    arguments = parser.parse_args(argv)
    if arguments.command == 'make':
        return command_make(arguments.ref)
    if arguments.command == 'add':
        return command_add(arguments.old, arguments.new)
    return command_check(arguments.done, arguments.final)


if __name__ == '__main__':
    sys.exit(main())
