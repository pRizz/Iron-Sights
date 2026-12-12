#!/usr/bin/env python3
"""Keep the performance refactors' markers and the inventory in step (FORK-130).

A place where code was restructured for speed, in the original game's files as
much as the fork's, carries a comment that says what changed, why, and the
switch that restores the old path:

    /* PERF(FORK-130): what changed, why, and how to get the old path back */

Each marker names the inventory entry that holds its measurements, and that
entry names the marker's file, so a reader of either finds the other. This
fails when a marker names no entry, names one that does not exist, or sits in
a file its entry does not mention.

    python scripts/port/perf_markers.py         check the tree
    python scripts/port/perf_markers.py list    print every marker
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE_DIRS = ('src', 'port', 'include', 'tools')
SOURCE_SUFFIXES = {'.c', '.h', '.cpp', '.hpp', '.inl', '.m', '.mm', '.s'}
MARKER = re.compile(r'\bPERF\(([^)\n]*)\)')
ENTRY = re.compile(r'FORK-\d{3}\Z')


def markers(root):
    """Every marker under the source folders: (path, line number, entry, line)."""
    found = []
    for folder in SOURCE_DIRS:
        for path in sorted((root/folder).rglob('*')):
            if path.suffix not in SOURCE_SUFFIXES or not path.is_file():
                continue
            text = path.read_bytes().decode('utf-8', errors='replace')
            for number, line in enumerate(text.splitlines(), 1):
                for match in MARKER.finditer(line):
                    relative = path.relative_to(root).as_posix()
                    found.append((relative, number, match.group(1).strip(), line.strip()))
    return found


def entry_text(root, entry):
    """An entry's file and its pages as one text; None when it has no file."""
    path = root/'fork_changes'/f'{entry}.md'
    if not path.is_file():
        return None
    parts = [path.read_bytes().decode('utf-8', errors='replace')]
    pages = root/'fork_changes'/entry
    if pages.is_dir():
        parts += [page.read_bytes().decode('utf-8', errors='replace') for page in sorted(pages.glob('*.md'))]
    return '\n'.join(parts)


def problems(root):
    """What is wrong with the tree's markers, a line each."""
    texts, wrong = {}, []
    for path, number, entry, _ in markers(root):
        where = f'{path}:{number}'
        if not ENTRY.match(entry):
            wrong.append(f'{where}: PERF({entry}) names no entry; write PERF(FORK-NNN)')
            continue
        if entry not in texts:
            texts[entry] = entry_text(root, entry)
        if texts[entry] is None:
            wrong.append(f'{where}: PERF({entry}) names fork_changes/{entry}.md, which does not exist')
        elif Path(path).name not in texts[entry]:
            wrong.append(f'{where}: {entry} does not name {Path(path).name}; list the file in the entry')
    return wrong


def main(argv):
    if argv[1:] == ['list']:
        for path, number, entry, line in markers(ROOT):
            print(f'{path}:{number}: {line}')
        return 0
    if argv[1:]:
        print(__doc__)
        return 2
    wrong = problems(ROOT)
    for line in wrong:
        print(line, file=sys.stderr)
    if wrong:
        return 1
    found = markers(ROOT)
    print(f'perf markers: {len(found)} in {len({m[0] for m in found})} files, each named by its entry')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
