#!/usr/bin/env python3
"""Keep the fork inventory: FORK_CHANGES.md and fork_changes/ (FORK-012).

FORK_CHANGES.md holds the comparison baseline and, under `## Inventory`, one
line an entry, newest first. Each entry is its own file,
fork_changes/FORK-NNN.md, whose first line is `# FORK-NNN — Title`. An entry
too long for one page keeps parts in fork_changes/FORK-NNN/, each linked from
the entry's file.

    python scripts/port/fork_inventory.py                check the inventory
    python scripts/port/fork_inventory.py new "Title"    start the next entry
    python scripts/port/fork_inventory.py index          rewrite the list from the entries' titles
    python scripts/port/fork_inventory.py wrap FILE...   wrap those files' over-long lines
    python scripts/port/fork_inventory.py adopt REF [BASE]   carry over a branch from before the split

The list is generated: change a title in the entry's first line and run
`index`. Two branches that each add an entry conflict in the list, and
`index` settles it, since it rewrites everything under the heading.

Until 2026-12-05 the entries were `### FORK-NNN — Title` sections of
FORK_CHANGES.md. Merging or rebasing a branch from before that conflicts in
FORK_CHANGES.md over the whole old text. `adopt REF [BASE]` takes what the
commit REF did to the old file since BASE: an entry it added becomes a file, a
change it made inside an entry is merged into that entry's file with
`git merge-file`, and the list is rewritten. REF is the branch's own commit:
HEAD while merging main into the branch, MERGE_HEAD or the branch's name when
merging it into main. BASE is then found, as where the branch left main. In a
rebase each commit that touched the old file stops once: give both,
`adopt REBASE_HEAD REBASE_HEAD~1`. It needs a Git checkout.

`check` holds every file under MAX_FILE bytes, which GitHub's page and code
search both show, and every line under MAX_LINE characters (a table row,
MAX_ROW), so that a search hit stays small; `wrap` fixes a long line of prose
and leaves tables, headings and fenced code alone. `check` also requires
every relative link in the inventory to name a file.
"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
INDEX = 'FORK_CHANGES.md'
FOLDER = 'fork_changes'
MARKER = '## Inventory'
MAX_FILE = 350_000
MAX_LINE = 400
MAX_ROW = 2000
WRAP_OVER = 100
WRAP_WIDTH = 78

ENTRY_ID = re.compile(r'^FORK-\d{3}$')
TITLE = re.compile(r'^# (FORK-\d{3}) — (\S.*)$')
SECTION = re.compile(r'^### (FORK-\d{3}) — (\S.*)$')
INDEX_LINE = re.compile(r'^- \[(FORK-\d{3})\]\(' + FOLDER + r'/FORK-\d{3}\.md\) — ')
LINK = re.compile(r'\]\(([^)\s]+)\)')
SCHEME = re.compile(r'^(?:[a-z][a-z0-9+.-]*:|/)', re.I)
ENTRY_ANCHOR = re.compile(r'^#fork-(\d{3})-')
CODE_SPAN = re.compile(r'(?<!`)(`+)(?!`).+?(?<!`)\1(?!`)')
FENCE = re.compile(r'^\s*(?:```|~~~)')
CONFLICT = re.compile(r'^(?:<{7}|>{7})(?: |$)', re.M)
LEAD = re.compile(r'^(\s*(?:>\s?)*)((?:[-+*]|\d{1,9}[.)])\s+)?')
# a word that would start a list, heading, quote, rule, table or HTML block
# if it began a line, so no line is broken before it
BLOCK_START = re.compile(r'^(?:[-+*]|\d{1,9}[.)]|#{1,6}|=+|-+|_+|\*+|[><|].*|`{3,}.*|~{3,}.*)$')
SKELETON = '**Status:**\n\n**Inherited behaviour:**\n\n**Now:**\n\n**Sources:**\n\n**Validation:**\n'


# --- the list in FORK_CHANGES.md ---------------------------------------------

def index_line(entry_id, title):
    return f'- [{entry_id}]({FOLDER}/{entry_id}.md) — {title}'


def split_index(text):
    """(the lines through the `## Inventory` heading, the lines after it or None)."""
    lines = text.split('\n')
    if MARKER not in lines:
        return lines, None
    at = lines.index(MARKER)
    return lines[:at + 1], lines[at + 1:]


def indexed(text, titles):
    """FORK_CHANGES.md's text with its list rewritten from {id: title}."""
    head, _ = split_index(text)
    rows = [index_line(entry_id, titles[entry_id]) for entry_id in sorted(titles, reverse=True)]
    return '\n'.join(head + [''] + rows) + '\n'


def maybe_title(text):
    """(id, title) of an entry file's first line, or None."""
    match = TITLE.match(text.split('\n', 1)[0])
    return match.groups() if match else None


def sections(body):
    """([(id, title, lines)], stray lines) of the lines after the heading.

    A list line belongs to no section, so a section a merge put above the
    list ends where the list starts.
    """
    found, stray, maybe_current = [], [], None
    for line in body:
        match = SECTION.match(line)
        if match:
            maybe_current = (match.group(1), match.group(2), [])
            found.append(maybe_current)
        elif INDEX_LINE.match(line):
            maybe_current = None
        elif maybe_current is not None:
            maybe_current[2].append(line)
        elif line.strip():
            stray.append(line)
    return found, stray


# --- links -------------------------------------------------------------------

def relink(text, depth):
    """text moved `depth` folders below the repository's root.

    A relative link target gets that many `../`, and a link to an entry's old
    heading in FORK_CHANGES.md becomes a link to the entry's file.
    """
    def moved(match):
        target = match.group(1)
        anchor = ENTRY_ANCHOR.match(target)
        if anchor:
            return f']({"../" * (depth - 1)}FORK-{anchor.group(1)}.md)'
        if target.startswith('#') or SCHEME.match(target):
            return match.group(0)
        return f']({"../" * depth}{target})'
    return LINK.sub(moved, text)


def relative_links(text):
    """The relative link targets of text, without their #fragments."""
    prose = '\n'.join(CODE_SPAN.sub('', line) for line in text.split('\n'))
    targets = (target.split('#')[0] for target in LINK.findall(prose))
    return [target for target in targets if target and not SCHEME.match(target)]


def entry_text(entry_id, title, lines):
    """An entry file's text from the lines of its old section."""
    body = relink('\n'.join(lines).strip('\n'), 1)
    return f'# {entry_id} — {title}\n\n{body}\n'


def old_entries(text):
    """{id: the entry file its section becomes} of a FORK_CHANGES.md from before the split."""
    _, maybe_body = split_index(text)
    found, _ = sections(maybe_body or [])
    return {entry_id: wrap_text(entry_text(entry_id, title, lines)) for entry_id, title, lines in found}


def adoption(base_text, branch_text):
    """What a branch did to the one-file inventory since it left main.

    ({id: file text} of the entries it added, {id: (file text at the base,
    file text on the branch)} of those it changed, [ids it removed]).
    """
    base, branch = old_entries(base_text), old_entries(branch_text)
    added = {entry_id: text for entry_id, text in branch.items() if entry_id not in base}
    changed = {entry_id: (base[entry_id], text) for entry_id, text in branch.items()
               if entry_id in base and base[entry_id] != text}
    return added, changed, sorted(set(base) - set(branch))


# --- wrapping ----------------------------------------------------------------

def span_end(text, at):
    """The index after the code span or link target starting at text[at], else at + 1."""
    if text[at] == '`':
        run = len(text) - at - len(text[at:].lstrip('`'))
        close = re.compile(r'(?<!`)' + '`' * run + r'(?!`)').search(text, at + run)
        return close.end() if close else at + run
    if text.startswith('](', at):
        depth = 0
        for end in range(at + 1, len(text)):
            depth += (text[end] == '(') - (text[end] == ')')
            if depth == 0:
                return end + 1
    return at + 1


def words_of(text):
    """text cut at each space that is outside a code span and a link's target."""
    words, start, at = [], 0, 0
    while at < len(text):
        if text[at] != ' ':
            at = span_end(text, at)
            continue
        words.append(text[start:at])
        at += 1
        start = at
    return [word for word in words + [text[start:]] if word]


def wrap_line(line):
    """The line as lines of WRAP_WIDTH, if it is prose longer than WRAP_OVER.

    A list item's later lines hang under its text. Only spaces become line
    ends, so the words and their order are unchanged.
    """
    if len(line) <= WRAP_OVER or line.startswith('#') or line.lstrip().startswith('|'):
        return [line]
    lead = LEAD.match(line)
    words = words_of(line[lead.end():])
    if not words:
        return [line]
    hanging = lead.group(1) + ' ' * len(lead.group(2) or '')
    out, current = [], lead.group(0) + words[0]
    for word in words[1:]:
        if len(current) + 1 + len(word) > WRAP_WIDTH and not BLOCK_START.match(word):
            out.append(current)
            current = hanging + word
        else:
            current += ' ' + word
    return out + [current]


def wrap_text(text):
    out, fenced = [], False
    for line in text.split('\n'):
        if FENCE.match(line):
            fenced = not fenced
            out.append(line)
        else:
            out += [line] if fenced else wrap_line(line)
    return '\n'.join(out)


# --- checks ------------------------------------------------------------------

def shape_errors(name, text):
    """The file's size and line lengths against the limits."""
    errors = []
    size = len(text.encode('utf-8'))
    if size > MAX_FILE:
        errors.append(f'{name}: {size:,} bytes, above {MAX_FILE:,}; move part of it to a file under '
                      f'{FOLDER}/FORK-NNN/ and link it')
    if CONFLICT.search(text):
        errors.append(f'{name}: has a merge conflict\'s markers')
    for number, line in enumerate(text.split('\n'), 1):
        is_row = line.lstrip().startswith('|')
        limit = MAX_ROW if is_row else MAX_LINE
        if len(line) > limit:
            errors.append(f'{name}:{number}: {len(line):,} characters, above {limit:,}'
                          + ('' if is_row else f'; run "fork_inventory.py wrap {name}"'))
    return errors


def index_errors(text, titles):
    """What is wrong with FORK_CHANGES.md's list, given the entries' {id: title}."""
    _, maybe_body = split_index(text)
    if maybe_body is None:
        return [f'{INDEX}: no "{MARKER}" heading']
    if any(SECTION.match(line) for line in maybe_body):
        return [f'{INDEX}: holds an entry\'s text, which belongs in its file in {FOLDER}/; '
                'for a branch from before the split run "fork_inventory.py adopt REF"']
    if text != indexed(text, titles):
        return [f'{INDEX}: its list differs from the entries in {FOLDER}/; run "fork_inventory.py index"']
    return []


def read(path):
    return path.read_text(encoding='utf-8')


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(text.encode('utf-8'))


def entry_files(root):
    """{id: path} of the entry files."""
    return {path.stem: path for path in sorted((root / FOLDER).glob('FORK-*.md')) if ENTRY_ID.match(path.stem)}


def titles_of(root):
    """({id: title}, errors) of the entry files' first lines."""
    titles, errors = {}, []
    for entry_id, path in entry_files(root).items():
        maybe_found = maybe_title(read(path))
        if maybe_found is None or maybe_found[0] != entry_id:
            errors.append(f'{FOLDER}/{path.name}: its first line is not "# {entry_id} — Title"')
        else:
            titles[entry_id] = maybe_found[1]
    return titles, errors


def folder_errors(root):
    """Files that are no entry and parts that their entry does not link."""
    errors, entries = [], entry_files(root)
    for path in sorted((root / FOLDER).iterdir()):
        name = f'{FOLDER}/{path.name}'
        if path.is_file() and path.stem not in entries:
            errors.append(f'{name}: not an entry; an entry is FORK-NNN.md')
        elif path.is_dir() and path.name not in entries:
            errors.append(f'{name}/: no entry {path.name}.md beside it')
        elif path.is_dir():
            linked = set(relative_links(read(entries[path.name])))
            errors += [f'{name}/{part.name}: {path.name}.md does not link it'
                       for part in sorted(path.iterdir()) if f'{path.name}/{part.name}' not in linked]
    return errors


def inventory_files(root):
    """FORK_CHANGES.md, the entries and their parts."""
    return [root / INDEX] + sorted((root / FOLDER).rglob('*.md'))


def check(root):
    """Every error in the inventory under root."""
    if not (root / FOLDER).is_dir():
        return [f'{FOLDER}/: missing']
    titles, errors = titles_of(root)
    errors += index_errors(read(root / INDEX), titles) + folder_errors(root)
    for path in inventory_files(root):
        name, text = path.relative_to(root).as_posix(), read(path)
        errors += shape_errors(name, text)
        errors += [f'{name}: links {target}, which is no file'
                   for target in relative_links(text) if not (path.parent / target).exists()]
    return errors


# --- commands ----------------------------------------------------------------

def write_index(root):
    titles, errors = titles_of(root)
    head, maybe_body = split_index(read(root / INDEX))
    if maybe_body is None:
        errors.append(f'{INDEX}: no "{MARKER}" heading')
    elif CONFLICT.search('\n'.join(head)):
        errors.append(f'{INDEX}: settle the conflict above "{MARKER}" by hand first')
    if not errors:
        write(root / INDEX, indexed(read(root / INDEX), titles))
    return errors


def git(root, *args):
    """(exit status, output) of a git command in root."""
    done = subprocess.run(['git', '-C', str(root), *args], capture_output=True)
    return done.returncode, done.stdout.decode('utf-8', errors='replace')


def merged_entry(current, base, branch):
    """(text, conflict count) of the branch's change to an entry merged into its file's text."""
    with tempfile.TemporaryDirectory() as folder:
        paths = [Path(folder) / name for name in ('current', 'base', 'branch')]
        for path, text in zip(paths, (current, base, branch)):
            write(path, text)
        done = subprocess.run(['git', 'merge-file', '-p', '-L', 'the entry file', '-L', 'before the branch',
                               '-L', 'the branch', *map(str, paths)], capture_output=True)
    return done.stdout.decode('utf-8'), done.returncode


def branch_texts(root, old_ref, maybe_base=None):
    """((FORK_CHANGES.md at the base, at old_ref), errors) for a branch from before the split.

    Without a base it is where old_ref left the first of MERGE_HEAD, HEAD,
    origin/main and main that has the split.
    """
    status, branch_text = git(root, 'show', f'{old_ref}:{INDEX}')
    if status:
        return None, [f'{old_ref}: no commit here with a {INDEX}']
    if not old_entries(branch_text):
        return None, [f'{old_ref}: its {INDEX} holds no entry text, so there is nothing to adopt']
    if maybe_base is not None:
        status, base_text = git(root, 'show', f'{maybe_base}:{INDEX}')
        return ((base_text, branch_text), []) if not status else (None, [f'{maybe_base}: no commit here with a {INDEX}'])
    split = [ref for ref in ('MERGE_HEAD', 'HEAD', 'origin/main', 'main')
             if git(root, 'cat-file', '-e', f'{ref}:{FOLDER}')[0] == 0]
    if not split:
        return None, [f'no commit with {FOLDER}/ among MERGE_HEAD, HEAD, origin/main and main to compare with']
    status, base = git(root, 'merge-base', old_ref, split[0])
    status = status or git(root, 'cat-file', '-e', f'{base.strip()}:{INDEX}')[0]
    if status:
        return None, [f'{old_ref} and {split[0]} share no commit with a {INDEX}']
    return (git(root, 'show', f'{base.strip()}:{INDEX}')[1], branch_text), []


def new_entry(root, title):
    """Start the next entry; ([its path], errors)."""
    if not title.strip() or '\n' in title:
        return [], ['a title is one line of text']
    numbers = [int(entry_id[5:]) for entry_id in entry_files(root)]
    entry_id = f'FORK-{max(numbers, default=0) + 1:03d}'
    path = root / FOLDER / f'{entry_id}.md'
    write(path, f'# {entry_id} — {title.strip()}\n\n{SKELETON}')
    return [path], write_index(root)


def adopt(root, old_ref, maybe_base=None):
    """Carry a pre-split branch's inventory changes into the entry files; (paths written, errors)."""
    maybe_texts, errors = branch_texts(root, old_ref, maybe_base)
    if maybe_texts is None:
        return [], errors
    added, changed, removed = adoption(*maybe_texts)
    folder = root / FOLDER
    errors += [f'{entry_id}: {FOLDER}/{entry_id}.md exists already; give the branch\'s entry the next unused '
               f'number in {old_ref}\'s {INDEX} and its other mentions, or write its file by hand'
               for entry_id in added if (folder / f'{entry_id}.md').exists()]
    errors += [f'{entry_id}: the branch changed it and {FOLDER}/ has no such entry; make the change by hand'
               for entry_id in changed if not (folder / f'{entry_id}.md').exists()]
    errors += [f'{entry_id}: the branch changed it and it is kept on pages in {FOLDER}/{entry_id}/; make the '
               f'change by hand ("git diff BASE {old_ref} -- {INDEX}" shows it)'
               for entry_id in changed if (folder / entry_id).is_dir()]
    errors += [f'{entry_id}: the branch removed its section; remove or rewrite its file by hand' for entry_id in removed]
    if errors:
        return [], errors
    for entry_id, text in added.items():
        write(folder / f'{entry_id}.md', text)
    for entry_id, (base, branch) in changed.items():
        text, conflicts = merged_entry(read(folder / f'{entry_id}.md'), base, branch)
        write(folder / f'{entry_id}.md', text)
        if conflicts:
            errors.append(f'{FOLDER}/{entry_id}.md: {conflicts} conflict(s) with the branch\'s change are marked '
                          'in it; settle them by hand')
    written = [folder / f'{entry_id}.md' for entry_id in list(added) + list(changed)]
    return written, errors + write_index(root)


def wrap_files(paths):
    errors = []
    for path in paths:
        if not path.is_file():
            errors.append(f'{path}: no such file')
            continue
        text = read(path)
        wrapped = wrap_text(text)
        if wrapped != text:
            write(path, wrapped)
    return errors


def say(line, stream=sys.stdout):
    stream.buffer.write((line + '\n').encode('utf-8'))


def main(argv):
    command, written = (argv[0] if argv else 'check'), []
    if command == 'check' and len(argv) <= 1:
        errors = check(ROOT)
    elif command == 'index' and len(argv) == 1:
        errors = write_index(ROOT)
    elif command == 'new' and len(argv) == 2:
        written, errors = new_entry(ROOT, argv[1])
    elif command == 'adopt' and len(argv) in (2, 3):
        written, errors = adopt(ROOT, *argv[1:])
    elif command == 'wrap' and len(argv) >= 2:
        errors = wrap_files([Path(name) for name in argv[1:]])
    else:
        print(__doc__, file=sys.stderr)
        return 2
    for path in written:
        say(path.relative_to(ROOT).as_posix())
    for error in errors:
        say(f'fork_inventory: {error}', sys.stderr)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
