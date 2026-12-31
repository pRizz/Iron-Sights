#!/usr/bin/env python3
"""Keep Reset Settings' sections in step with the menus (FORK-103).

port/src/port_settings_reset.c lists, for each menu page, the keys its Reset
This Page row puts back. Each list must hold every setting that page shows in
the Options folder (port/src/menu_sheet.c port_sheet_rows_*) and on the watch
(port/src/port_watchpages.c), except the keys it never resets (sResetNever),
and may add only keys that no page shows (mipmaps). A section may take in the
pages under its own (RESET_PAGES): their keys count as its own, since the watch
shows them on one page. A page that shows settings
and has no section fails, so a new page gets its reset. Every section's help
line must exist in port/src/port_option_help.c.

    python scripts/port/settings_reset.py      check the tree
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import settings_placement as placement  # noqa: E402

ROOT = placement.ROOT
RESET = 'port/src/port_settings_reset.c'
HELP = 'port/src/port_option_help.c'
XHAIR = 'crosshair_color'

# each section's list -> (the folder's tables, the watch's tables)
SECTION_PAGES = {
    'sResetGeneral': (['port_sheet_rows_general'], ['sGenSettings']),
    'sResetHud': (['port_sheet_rows_hud'], ['sHud']),
    'sResetPortOpts': (['port_sheet_rows_portopts'], ['sPortOpts']),
    'sResetTweaks': (['port_sheet_rows_tweaks'], ['sTweaks']),
    'sResetFixes': (['port_sheet_rows_fixes'], ['sFixes']),
    'sResetMpOpts': (['port_sheet_rows_mpopts'], []),
    'sResetIsAim': (['port_sheet_rows_is_aim'], ['sIsAim']),
    'sResetIsFeedback': (['port_sheet_rows_is_feedback'], ['sIsFeedback']),
    'sResetIsEnemies': (['port_sheet_rows_is_enemies'], ['sIsEnemies']),
    'sResetIsChallenges': (['port_sheet_rows_is_challenges'], ['sIsChallenges']),
    'sResetIsHud': (['port_sheet_rows_is_hud'], ['sIsHud']),
    'sResetIsSystem': (['port_sheet_rows_is_system'], ['sIsSystem']),
    'sResetIsGraphics': (['port_sheet_rows_is_graphics'], ['sIsGraphics']),
    'sResetIsAchievements': (['port_sheet_rows_is_achievements'], ['sIsAchievements']),
    'sResetVideo': (['port_sheet_rows_video'], ['sVideo']),
    'sResetHd': (['port_sheet_rows_hd'], []),
    'sResetRenderer': (['port_sheet_rows_renderer'], []),
    'sResetClassic': (['port_sheet_rows_classic'], []),
    'sResetAudio': (['port_sheet_rows_audio'], ['sAudio']),
    'sResetMouseKb': (['port_sheet_rows_mousekb'], ['sControllerMoreMouse']),
    'sResetPad': (['port_sheet_rows_pad'], ['sControllerPad', 'sControllerExtras', 'sControllerMoreN64']),
    'sResetHaptics': (['port_sheet_rows_haptics'], []),
    'sResetGyro': (['port_sheet_rows_gyro'], []),
    'sResetCtlGeneral': (['port_sheet_rows_ctlgeneral'], ['sCtlGeneral']),
}

KEY_LIST = re.compile(r'static const char \*const (sReset\w+)\[\] = \{(.*?)\};', re.S)
STRING = re.compile(r'"([a-z0-9_]+)"|\bRESET_XHAIR\b')
SECTION_ROW = re.compile(r'\[(PORT_RESET_\w+)\]\s*=\s*\{[^\n]*?RESET_KEYS\((\w+)\)(?:, RESET_PAGES\((\w+), (\w+)\))?')
HELP_KEY = re.compile(r'"(@reset_\w+)"')
FOLDER_XHAIR = re.compile(r'\{\s*SHROW_XHAIR\b')
WATCH_XHAIR = re.compile(r'\{\s*PWROW_XHAIR\b')


def key_lists(source):
    """{list name: [keys]}, RESET_XHAIR read as crosshair_color."""
    lists = {}
    for name, body in KEY_LIST.findall(source):
        body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
        lists[name] = [m.group(1) or XHAIR for m in STRING.finditer(body)]
    return lists


def sub_sections(source):
    """{section's list: the lists of the pages under it}, from the section table's RESET_PAGES."""
    rows = SECTION_ROW.findall(source)
    lists = {section: name for section, name, *_ in rows} | {"PORT_RESET_ALL": None}
    return {name: [lists[page] for page in pages if page and lists[page]] for _, name, *pages in rows}


def page_keys(source, table, key, xhair):
    """{table name: keys the page shows}, a crosshair colour row as its key."""
    pages = {}
    for name, body in table.findall(placement.without_gpu(source)):
        keys = set(key.findall(body))
        if xhair.search(body):
            keys.add(XHAIR)
        pages[name] = keys
    return pages


def reset_errors(options, lists, folder, watch, help_source, reset_source):
    """Every disagreement, as readable lines; empty when the sections fit the menus."""
    never = set(lists.get('sResetNever', []))
    sections = {name: keys for name, keys in lists.items() if name != 'sResetNever'}
    known = options | {XHAIR}
    under = sub_sections(reset_source)
    shown_by = {}
    for menu, pages in (('folder', folder), ('watch', watch)):
        for name, keys in pages.items():
            for k in keys:
                shown_by.setdefault(k, set()).add(name)
    errors = []
    for key in sorted(never - options):
        errors.append(f'sResetNever names {key}, which is not an option key ({placement.OPTIONS})')
    for name in sorted(set(sections) ^ set(SECTION_PAGES)):
        where = 'has no pages in settings_reset.py SECTION_PAGES' if name in sections else f'is missing from {RESET}'
        errors.append(f'{name} {where}')
    mapped = set()
    for name in sorted(set(sections) & set(SECTION_PAGES)):
        folder_tables, watch_tables = SECTION_PAGES[name]
        own = set()
        for table, pages in [(t, folder) for t in folder_tables] + [(t, watch) for t in watch_tables]:
            if table not in pages:
                errors.append(f'{name}: no table {table} in the menus')
                continue
            own |= pages[table]
            mapped.add(table)
        keys = set(sections[name])
        below = set().union(*(sections.get(page, []) for page in under.get(name, [])))
        for key in sorted(own - keys - below - never):
            errors.append(f'{name} leaves out {key}, which its page shows')
        for key in sorted(keys - known):
            errors.append(f'{name} names {key}, which is not an option key')
        for key in sorted((keys & known) - own):
            if key in shown_by:
                errors.append(f'{name} names {key}, which another page shows ({", ".join(sorted(shown_by[key]))})')
        for key in sorted(keys & never):
            errors.append(f'{name} names {key}, which is never reset')
    for pages in (folder, watch):
        for table, keys in sorted(pages.items()):
            if table not in mapped and keys - never:
                errors.append(f'{table} shows {", ".join(sorted(keys - never))} but no reset section covers it')
    for key in sorted(set(HELP_KEY.findall(reset_source)) - set(HELP_KEY.findall(help_source))):
        errors.append(f'{key}: reset help line missing from {HELP}')
    return errors


# Findings held while upstream 1.1.0 is merged on its branch (FORK-148), as in
# settings_placement.py (MERGE_HELD there says how the list is kept honest).
MERGE_HELD = {
    'port_sheet_rows_mpcheats shows mpcheat_10x_health, mpcheat_2x_armor, mpcheat_2x_grenade, '
    'mpcheat_2x_health, mpcheat_2x_hunt_knife, mpcheat_2x_laser, mpcheat_2x_rcp90, mpcheat_2x_rocket, '
    'mpcheat_2x_throw_knife, mpcheat_all_guns, mpcheat_dk_mode, mpcheat_enemy_ff, mpcheat_enemy_rockets, '
    'mpcheat_extra_weapons, mpcheat_fast_anim, mpcheat_gold_pp7, mpcheat_golden_gun, mpcheat_infinite_ammo, '
    'mpcheat_invincibility, mpcheat_invisibility, mpcheat_laser, mpcheat_line_mode, mpcheat_magnum, '
    'mpcheat_max_ammo, mpcheat_no_radar, mpcheat_paintball, mpcheat_silver_pp7, mpcheat_slot_1, '
    'mpcheat_slot_22, mpcheat_slot_25, mpcheat_slot_5, mpcheat_slot_6, mpcheat_slow_anim, '
    'mpcheat_sniper_rocket, mpcheat_tiny, mpcheat_turbo, mpcheat_unlock_doors but no reset section covers it':
        "upstream 1.1.0's multiplayer Cheats page. Nothing in the fork opens it yet: it comes with the multiplayer "
        "set-up (UPS-010), which gives it a reset section and its row",
}


def check(root=ROOT):
    return placement.without_held(found(root), MERGE_HELD if root == ROOT else {})


def found(root=ROOT):
    read = lambda name: (root / name).read_text(encoding='utf-8')
    reset_source = read(RESET)
    return reset_errors(placement.option_keys(read(placement.OPTIONS)), key_lists(reset_source),
                        page_keys(placement.folder_source(root), placement.FOLDER_TABLE, placement.FOLDER_KEY, FOLDER_XHAIR),
                        page_keys(read(placement.WATCH), placement.WATCH_TABLE, placement.WATCH_KEY, WATCH_XHAIR),
                        read(HELP), reset_source)


def main(argv):
    if len(argv) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    errors = check()
    for finding, reason in MERGE_HELD.items():
        print(f'settings reset: held for the upstream 1.1.0 merge: {finding}: {reason}')
    for error in errors:
        print('settings reset: ' + error, file=sys.stderr)
    if errors:
        print(f'See {RESET} and FORK-103 for what each Reset This Page row covers.', file=sys.stderr)
        return 1
    print('Settings reset: every settings page has a reset section that matches it.')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
