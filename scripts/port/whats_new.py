#!/usr/bin/env python3
"""Keep WHATS_NEW.md, the dated list of player-visible changes (FORK-116).

WHATS_NEW.md has a `## YYYY-MM-DD` heading for each day something a player can
notice changed, newest first, and under it one-line bullets. A bullet starts
with Added, Changed, Fixed or Removed and ends with its inventory entries in
brackets, each a link to the entry's file, such as
`([FORK-114](fork_changes/FORK-114.md))`. `add` and `tidy` write the links, so
a bullet is given as `(FORK-114)`. Bullets stay on one line so that Git's union
merge (.gitattributes) can join two branches' additions.

    python scripts/port/whats_new.py                  check the file
    python scripts/port/whats_new.py add "Added ..."  add a bullet under today
    python scripts/port/whats_new.py tidy             join repeated dates after a merge
    python scripts/port/whats_new.py commit-msg FILE  the commit-msg hook
    python scripts/port/whats_new.py since REF [URL]  the bullets added since a commit
    python scripts/port/whats_new.py embed OUT        the list as C, for the game

The commit-msg hook refuses a commit that stages a change under PLAYER_PATHS
without a new bullet, unless its message has the line `Changelog: none`.
`since` prints, as Markdown for CI's release notes, the bullets the file has
now and did not have at REF; where REF has no file, those dated after REF.
With URL, the address of this commit's files on GitHub, each entry links its
file there; a release page cannot follow the file's own relative links.
`embed` writes the list the game compiles in for its What's New page
(FORK-117, port/src/port_whats_new.c); the build runs it with the build stamp.
A bullet is plain ASCII, because the game draws it with its own fonts. The
game, the release notes and the comparisons read a bullet without its links,
so linking an entry makes no line new.
"""
import datetime
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FILE = 'WHATS_NEW.md'
INVENTORY = 'fork_changes'
VERBS = ('Added', 'Changed', 'Fixed', 'Removed')
MAX_BULLET = 240
# a staged change under one of these may be something a player notices
PLAYER_PATHS = ('src/', 'port/', 'include/', 'web/src/', 'web/public/', 'web/index.html')

HEADING = re.compile(r'^## (\d{4}-\d{2}-\d{2})$')
REFS = re.compile(r'\(([^()]*\bFORK-\d{3}\b[^()]*)\)$')
FORK_ID = re.compile(r'\bFORK-\d{3}\b')
ENTRY_LINK = re.compile(r'\[(FORK-\d{3})\]\(' + INVENTORY + r'/\1\.md\)')
NONE_LINE = re.compile(r'^Changelog:\s*none\b', re.I | re.M)


def parse(text):
    """(preamble lines, [(date string, [bullets])], errors) of the file's text."""
    preamble, sections, errors = [], [], []
    for number, line in enumerate(text.splitlines(), 1):
        if line.startswith('## '):
            match = HEADING.match(line)
            if not match:
                errors.append(f'line {number}: a heading is "## YYYY-MM-DD", not "{line}"')
            sections.append((match.group(1) if match else line[3:], []))
        elif not sections:
            preamble.append(line)
        elif line.startswith('- '):
            sections[-1][1].append(line[2:])
        elif line.strip():
            errors.append(f'line {number}: under a date every line is one "- " bullet: "{line[:60]}"')
    return preamble, sections, errors


def plain(bullet):
    """The bullet with its entries as bare names, as the game and the checks read it."""
    return ENTRY_LINK.sub(r'\1', bullet)


def linked(bullet, folder=INVENTORY):
    """The bullet as the file keeps it: each entry in its closing brackets links its file."""
    bullet = plain(bullet)
    refs = REFS.search(bullet)
    if not refs:
        return bullet
    names = FORK_ID.sub(lambda match: f'[{match.group(0)}]({folder}/{match.group(0)}.md)', refs.group(1))
    return f'{bullet[:refs.start()]}({names})'


def bullet_errors(stored, known_ids):
    """What is wrong with one bullet's text (without its "- ")."""
    errors, bullet = [], plain(stored)
    if stored != linked(stored):
        errors.append('does not link its inventory entries; run "whats_new.py tidy"')
    if not bullet.startswith(tuple(verb + ' ' for verb in VERBS)):
        errors.append('starts with none of ' + ', '.join(VERBS))
    refs = REFS.search(bullet)
    if not refs:
        errors.append('does not end with its inventory entries, such as (FORK-114)')
    elif known_ids is not None:
        unknown = [ref for ref in FORK_ID.findall(refs.group(1)) if ref not in known_ids]
        if unknown:
            errors.append(f'names {", ".join(unknown)}, which {INVENTORY}/ does not have')
    if not all(' ' <= char <= '~' for char in stored):
        errors.append('has a character outside plain ASCII, which the game cannot draw')
    if len(bullet) > MAX_BULLET:
        errors.append(f'is {len(bullet)} characters, above {MAX_BULLET}')
    return errors


def check(text, known_ids, today):
    """Every error in the file's text. known_ids None skips the inventory lookup."""
    _, sections, errors = parse(text)
    if not sections:
        errors.append('no "## YYYY-MM-DD" section')
    seen, previous = set(), None
    for date, bullets in sections:
        try:
            day = datetime.date.fromisoformat(date)
        except ValueError:
            errors.append(f'{date}: not a date')
            continue
        if date in seen:
            errors.append(f'{date}: appears twice; run "whats_new.py tidy"')
        elif previous is not None and day > previous:
            errors.append(f'{date}: newer than the date above it; run "whats_new.py tidy"')
        seen.add(date)
        previous = day if previous is None else min(previous, day)
        if day > today + datetime.timedelta(days=1):
            errors.append(f'{date}: in the future')
        if not bullets:
            errors.append(f'{date}: no bullet')
        for bullet in bullets:
            errors += [f'{date}: "{bullet[:50]}..." {error}' for error in bullet_errors(bullet, known_ids)]
    flat = [plain(bullet) for _, bullets in sections for bullet in bullets]
    errors += [f'"{bullet[:50]}..." appears twice' for bullet in sorted({b for b in flat if flat.count(b) > 1})]
    return errors


def render(preamble, sections):
    """The file's text: dates joined and newest first, repeated bullets dropped, entries linked."""
    by_date = {}
    for date, bullets in sections:
        kept = by_date.setdefault(date, [])
        for bullet in map(linked, bullets):
            if bullet not in kept:
                kept.append(bullet)
    while preamble and not preamble[-1].strip():
        preamble = preamble[:-1]
    lines = list(preamble)
    for date in sorted(by_date, reverse=True):
        lines += ['', f'## {date}', ''] + [f'- {bullet}' for bullet in by_date[date]]
    return '\n'.join(lines) + '\n'


def add(text, bullet, date):
    """The file's text with the bullet at the end of the date's section."""
    preamble, sections, _ = parse(text)
    return render(preamble, sections + [(date, [bullet])])


def new_since(old_text, new_text, old_date):
    """[(date, [bullets])] of new_text that old_text lacks, newest date first.

    old_text None means the older commit had no file: then the bullets dated
    after old_date, that commit's day, are the new ones. Bullets are compared
    and returned without their links.
    """
    sections = [(date, [plain(bullet) for bullet in bullets]) for date, bullets in parse(new_text)[1]]
    if old_text is None:
        fresh = [(date, bullets) for date, bullets in sections if date > old_date]
    else:
        seen = {plain(bullet) for _, bullets in parse(old_text)[1] for bullet in bullets}
        fresh = [(date, [bullet for bullet in bullets if bullet not in seen]) for date, bullets in sections]
    return sorted(((date, bullets) for date, bullets in fresh if bullets), reverse=True)


def notes(fresh, maybe_url=None):
    """The release notes' section for new_since's result; with a URL, entries link their files under it."""
    if maybe_url is not None:
        folder = f'{maybe_url.rstrip("/")}/{INVENTORY}'
        fresh = [(date, [linked(bullet, folder) for bullet in bullets]) for date, bullets in fresh]
    lines = ["## What's new in this build", '']
    if not fresh:
        lines.append('Nothing a player would notice: this build changes tests, tooling or documentation only.')
    for date, bullets in fresh:
        lines += [f'**{date}**', ''] + [f'- {bullet}' for bullet in bullets] + ['']
    return '\n'.join(lines).rstrip('\n') + '\n'


def c_string(text):
    """text as a C string literal; ASCII only, with no trigraph left in it."""
    return '"' + text.replace('\\', '\\\\').replace('"', '\\"').replace('??', '?\\?') + '"'


def embed(text):
    """The game's copy of the list: a macro call a date and a bullet, newest
    first, each bullet without its bracketed inventory entries."""
    lines = ['/* Generated from WHATS_NEW.md by scripts/port/whats_new.py embed. Do not edit. */']
    for date, bullets in parse(text)[1]:
        lines.append(f'PORT_WHATS_NEW_DATE({c_string(date)})')
        lines += [f'PORT_WHATS_NEW_LINE({c_string(REFS.sub("", plain(bullet)).rstrip())})' for bullet in bullets]
    return '\n'.join(lines) + '\n'


def needs_entry(staged, added_bullets, message):
    """Whether a commit of these staged paths lacks its changelog line."""
    if not any(path.startswith(PLAYER_PATHS) for path in staged):
        return False
    body = '\n'.join(line for line in message.splitlines() if not line.startswith('#'))
    return not added_bullets and not NONE_LINE.search(body)


def git(*args):
    return subprocess.run(['git', '-C', str(ROOT), *args], capture_output=True, text=True, encoding='utf-8',
                          check=True).stdout


def read():
    return (ROOT / FILE).read_text(encoding='utf-8')


def write(text):
    (ROOT / FILE).write_bytes(text.encode('utf-8'))


def known_ids():
    """The entries the inventory has: fork_changes/FORK-NNN.md (scripts/port/fork_inventory.py)."""
    return {path.stem for path in (ROOT / INVENTORY).glob('FORK-[0-9][0-9][0-9].md')}


def commit_msg(message_file):
    git_dir = Path(git('rev-parse', '--absolute-git-dir').strip())
    if (git_dir / 'MERGE_HEAD').exists():
        return []
    staged = git('diff', '--cached', '--name-only').splitlines()
    diff = git('diff', '--cached', '-U0', '--', FILE).splitlines()
    added = [line for line in diff if line.startswith('+- ')]
    message = Path(message_file).read_text(encoding='utf-8', errors='replace')
    if not needs_entry(staged, added, message):
        return []
    return [f'this commit changes game files and adds no line to {FILE}.',
            '  A change a player can notice: python scripts/port/whats_new.py add "Added ... (FORK-NNN)"',
            f'  and stage {FILE}. Otherwise end the commit message with the line: Changelog: none']


def since(ref, maybe_url=None):
    """The notes section for the bullets added after the commit ref."""
    commit = git('rev-parse', '--verify', '--quiet', f'{ref}^{{commit}}').strip()
    old_date = git('show', '-s', '--format=%ad', '--date=short', commit).strip()
    shown = subprocess.run(['git', '-C', str(ROOT), 'show', f'{commit}:{FILE}'], capture_output=True)
    old_text = shown.stdout.decode('utf-8') if shown.returncode == 0 else None
    return notes(new_since(old_text, read(), old_date), maybe_url)


def main(argv):
    command = argv[0] if argv else 'check'
    today = datetime.date.today()
    if command == 'since' and len(argv) in (2, 3):
        try:
            sys.stdout.buffer.write(since(*argv[1:]).encode('utf-8'))
        except subprocess.CalledProcessError:
            print(f'whats_new: {argv[1]} is not a commit this checkout has', file=sys.stderr)
            return 1
        return 0
    if command == 'embed' and len(argv) == 2:
        out, data = Path(argv[1]), embed(read()).encode('utf-8')
        if not out.is_file() or out.read_bytes() != data:   # an unchanged list rebuilds nothing
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(data)
        return 0
    if command == 'check' and len(argv) <= 1:
        errors = check(read(), known_ids(), today)
    elif command == 'tidy' and len(argv) == 1:
        preamble, sections, errors = parse(read())
        if not errors:
            write(render(preamble, sections))
    elif command == 'add' and len(argv) in (2, 3):
        date = argv[2] if len(argv) == 3 else today.isoformat()
        errors = [f'"{argv[1][:50]}..." {error}' for error in bullet_errors(linked(argv[1]), known_ids())]
        if not errors:
            write(add(read(), argv[1], date))
            errors = check(read(), None, today)
    elif command == 'commit-msg' and len(argv) == 2:
        errors = commit_msg(argv[1])
    else:
        print(__doc__, file=sys.stderr)
        return 2
    for error in errors:
        print(f'whats_new: {error}', file=sys.stderr)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
