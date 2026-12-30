#!/usr/bin/env python3
"""Keep Iron Sights settings on the Iron Sights pages (AGENTS.md, FORK-044).

A setting is upstream's when its key is in settings_upstream_keys.txt, the
option table at the inherited baseline. Every other key in port_options.c is
an Iron Sights setting: it belongs on the folder's Iron Sights subsections
(front.c port_sheet_rows_ironsights / _is_*) and the watch's (port_watchpages.c
sIronSights / sIs*), and on no upstream page. Upstream keys stay off those pages.

While upstream 1.1.0 is merged on its branch (FORK-148), the keys its table
adds are upstream's too: settings_upstream_keys_1_1_0.txt. The two lists become
one when the merge lands and the baseline moves.

    python scripts/port/settings_placement.py            check the tree
    python scripts/port/settings_placement.py --refresh REF
                                                        rewrite the key list
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OPTIONS = 'port/src/port_options.c'
FOLDER = 'src/game/front.c'
# FORK-148, UPS-002 decision 1: while upstream 1.1.0's front.c has no Options folder, the fork's
# menus are carried in this file, and the folder's tables are read from both. It goes when the
# menus are put back into front.c.
FOLDER_CARRIED = 'src/game/ups_menus_front.c'
WATCH = 'port/src/port_watchpages.c'
UPSTREAM_KEYS = Path(__file__).with_name('settings_upstream_keys.txt')
UPSTREAM_KEYS_NEXT = Path(__file__).with_name('settings_upstream_keys_1_1_0.txt')
# Keys 1.1.0 adds that the fork had first and owns (UPS-005 decision 6): Skip Intro (FORK-121) and
# HDR Paper White (FORK-082). option_owners.py checks that the fork's code is the one that answers.
FORK_OWNED = {'skip_intro', 'hdr_paper_white'}

# Iron Sights keys deliberately absent from a menu, each with its reason.
INI_ONLY = {}
FOLDER_ONLY = {}
WATCH_ONLY = {}

# Findings held while upstream 1.1.0 is merged on its branch (FORK-148): each is a place where
# upstream's new pages meet the fork's, with the task of scripts/port/upstream_1_1_0_ups_002.md that
# settles it. Any other finding fails as before, and a held finding that no longer occurs fails
# too, so the list cannot outlive its reason. It is empty before UPS-002 is done.
MERGE_HELD = {
    'skip_intro: Iron Sights setting on upstream page sTweaks (port/src/port_watchpages.c)':
        "upstream 1.1.0 took Skip Intro (FORK-121) and shows it on its own Tweaks page; which page keeps the row "
        "is the owner's to say (asked at UPS-002 Task 8), and is settled no later than upstream's Menus commit "
        "(d3a70df8, UPS-007), which brings the folder's Tweaks page",
}

OPTION_ROW = re.compile(r'^\s*(?:TOGGLET?|ENUM[RP]|INTR|TENTHS|HUNDREDTHS|PCT)\s*\(\s*"([a-z0-9_]+)"', re.M)
FOLDER_TABLE = re.compile(r'static const struct PortSheetRow (port_sheet_rows_\w+)\[\] = \{(.*?)\n\};', re.S)
WATCH_TABLE = re.compile(r'static const struct PortWatchRowDef (s\w+)\[\] = \{(.*?)\n\};', re.S)
FOLDER_KEY = re.compile(r'\{\s*SHROW_OPT,\s*"([a-z0-9_]+)"')
WATCH_KEY = re.compile(r'\{\s*PWROW_OPT,\s*"([a-z0-9_]+)"')


def without_gpu(source):
    """The source without what only a GE_GPU build compiles: the fork builds without that renderer."""
    depth = 0
    kept = []
    for line in source.splitlines():
        if depth:
            if re.match(r'\s*#\s*if', line):
                depth += 1
            elif re.match(r'\s*#\s*endif', line):
                depth -= 1
            elif depth == 1 and re.match(r'\s*#\s*else', line):
                depth = 0
                kept.append('#if 1')
            continue
        if re.match(r'\s*#\s*ifdef\s+GE_GPU\b', line):
            depth = 1
            continue
        kept.append(line)
    return '\n'.join(kept)


def option_keys(source):
    return set(OPTION_ROW.findall(without_gpu(source)))


def menu_tables(source, table, key):
    return {name: set(key.findall(body)) for name, body in table.findall(without_gpu(source))}


def is_folder_page(name):
    return name == 'port_sheet_rows_ironsights' or name.startswith('port_sheet_rows_is_')


def is_watch_page(name):
    return name == 'sIronSights' or name.startswith('sIs')


def split_pages(tables, ours):
    """(keys on Iron Sights pages, {upstream page: keys})"""
    mine, theirs = set(), {}
    for name, keys in tables.items():
        if ours(name):
            mine |= keys
        else:
            theirs[name] = keys
    return mine, theirs


def placement_errors(options, upstream, folder, watch):
    """Every misplaced setting, as readable lines; empty when the menus agree."""
    fork = options - upstream
    folder_mine, folder_theirs = split_pages(folder, is_folder_page)
    watch_mine, watch_theirs = split_pages(watch, is_watch_page)
    errors = []
    for key in sorted(fork):
        if key in INI_ONLY:
            continue
        if key not in folder_mine and key not in WATCH_ONLY:
            errors.append(f'{key}: Iron Sights setting missing from the folder Iron Sights pages ({FOLDER})')
        if key not in watch_mine and key not in FOLDER_ONLY:
            errors.append(f'{key}: Iron Sights setting missing from the watch Iron Sights pages ({WATCH})')
    for menu, pages in ((FOLDER, folder_theirs), (WATCH, watch_theirs)):
        for name, keys in sorted(pages.items()):
            for key in sorted(keys & fork):
                errors.append(f'{key}: Iron Sights setting on upstream page {name} ({menu})')
    for menu, keys in ((FOLDER, folder_mine), (WATCH, watch_mine)):
        for key in sorted(keys & upstream):
            errors.append(f'{key}: upstream setting on an Iron Sights page ({menu})')
    return errors


def read_keys(path):
    lines = path.read_text(encoding='utf-8').splitlines()
    return {line.strip() for line in lines if line.strip() and not line.startswith('#')}


def read_upstream():
    """Upstream's keys: the baseline's, and 1.1.0's while its list exists."""
    later = read_keys(UPSTREAM_KEYS_NEXT) if UPSTREAM_KEYS_NEXT.is_file() else set()
    return read_keys(UPSTREAM_KEYS) | (later - FORK_OWNED)


def refresh(ref):
    source = subprocess.check_output(['git', '-C', str(ROOT), 'show', f'{ref}:{OPTIONS}'], text=True)
    commit = subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', ref], text=True).strip()
    header = [f'# Option keys in {OPTIONS} at the inherited upstream baseline {commit}.',
              '# Regenerate only when FORK_CHANGES.md deliberately advances that baseline:',
              f'#   python scripts/port/settings_placement.py --refresh <baseline>']
    UPSTREAM_KEYS.write_text('\n'.join(header + sorted(option_keys(source))) + '\n', encoding='utf-8')


def folder_source(root=ROOT):
    """The Options folder's source: front.c, and the carried menus while they exist."""
    carried = root/FOLDER_CARRIED
    return (root/FOLDER).read_text(encoding='utf-8') + (carried.read_text(encoding='utf-8') if carried.is_file() else '')


# The Control tab's pages, whose rows dynBuild lists as they are opened.
DYNAMIC_PAGES = {'PORTWATCH_CONTROLLER', 'PORTWATCH_CONTROLLER_MORE', 'PORTWATCH_CTLGENERAL', 'PORTWATCH_BINDS'}


def page_table_errors(watch):
    """Watch pages a row opens that have no table, and so open empty with no way back but the button."""
    opened = set(re.findall(r'PWROW_SUBSCREEN,[^}]*?(PORTWATCH_\w+)', watch))
    tabled = set(re.findall(r'\[(PORTWATCH_\w+)\]\s*=\s*PWPAGE\(', watch))
    return [f'{page}: a watch row opens this page, but sPages has no table for it ({WATCH})'
            for page in sorted(opened - tabled - DYNAMIC_PAGES)]


def without_held(errors, held):
    """ERRORS less the findings HELD names, plus one error for each held finding that no longer occurs."""
    stale = [f'{finding}: no longer found; take it out of MERGE_HELD' for finding in held if finding not in errors]
    return [error for error in errors if error not in held] + stale


def check(root=ROOT):
    return without_held(found(root), MERGE_HELD if root == ROOT else {})


def found(root=ROOT):
    read = lambda name: (root/name).read_text(encoding='utf-8')
    return placement_errors(option_keys(read(OPTIONS)), read_upstream(),
                            menu_tables(folder_source(root), FOLDER_TABLE, FOLDER_KEY),
                            menu_tables(read(WATCH), WATCH_TABLE, WATCH_KEY)) + page_table_errors(read(WATCH))


def main(argv):
    if len(argv) == 3 and argv[1] == '--refresh':
        refresh(argv[2])
        return 0
    if len(argv) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    errors = check()
    for finding, reason in MERGE_HELD.items():
        print(f'settings placement: held for the upstream 1.1.0 merge: {finding}: {reason}')
    for error in errors:
        print('settings placement: ' + error, file=sys.stderr)
    if errors:
        print('See AGENTS.md "Iron Sights settings" for where fork settings go.', file=sys.stderr)
        return 1
    print('Settings placement: Iron Sights settings are on the Iron Sights pages only.')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
