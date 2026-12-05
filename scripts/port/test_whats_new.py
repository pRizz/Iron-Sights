#!/usr/bin/env python3
"""ROM-free checks for the WHATS_NEW.md tool (FORK-116)."""
import datetime
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import whats_new  # noqa: E402

TODAY = datetime.date(2026, 12, 5)
IDS = {'FORK-081', 'FORK-114'}
L081 = '[FORK-081](fork_changes/FORK-081.md)'
L114 = '[FORK-114](fork_changes/FORK-114.md)'
# as a bullet is given to `add`, and as a checkout from before the links has it
PLAIN = '''# What's new

Intro.

## 2026-12-05

- Added Dead Bodies Kept. (FORK-114)

## 2026-12-03

- Added Relentless 2x. (FORK-081)
- Fixed a pale band. (FORK-081, issue #15)
'''
GOOD = PLAIN.replace('FORK-081', L081).replace('FORK-114', L114)


def errors(text, ids=IDS, today=TODAY):
    return whats_new.check(text, ids, today)


class Check(unittest.TestCase):
    def test_good_file_passes(self):
        self.assertEqual(errors(GOOD), [])

    def test_real_file_passes(self):
        self.assertEqual(whats_new.check(whats_new.read(), whats_new.known_ids(), datetime.date.today()), [])

    def test_empty_file_fails(self):
        self.assertTrue(errors('# What\'s new\n'))

    def test_bad_heading_fails(self):
        self.assertTrue(errors(GOOD.replace('## 2026-12-03', '## December 3')))
        self.assertTrue(errors(GOOD.replace('## 2026-12-03', '## 2026-13-03')))

    def test_dates_must_descend(self):
        swapped = GOOD.replace('2026-12-05', 'X').replace('2026-12-03', '2026-12-05').replace('X', '2026-12-03')
        self.assertTrue(any('tidy' in error for error in errors(swapped)))

    def test_repeated_date_fails(self):
        self.assertTrue(any('twice' in error for error in errors(GOOD.replace('2026-12-03', '2026-12-05'))))

    def test_future_date_fails_but_tomorrow_passes(self):
        self.assertEqual(errors(GOOD, today=datetime.date(2026, 12, 4)), [])
        self.assertTrue(errors(GOOD, today=datetime.date(2026, 12, 3)))

    def test_bullet_needs_verb_reference_and_one_line(self):
        self.assertTrue(errors(GOOD.replace('- Added Relentless', '- Relentless')))
        self.assertTrue(errors(GOOD.replace(f' ({L114})', '')))
        self.assertTrue(errors(GOOD.replace('FORK-114', 'FORK-999')))
        self.assertTrue(errors(GOOD.replace(f'Kept. ({L114})', f'Kept.\n  ({L114})')))
        self.assertTrue(errors(GOOD.replace('Kept.', 'Kept' + ' and more' * 40 + '.')))

    def test_bullet_is_plain_ascii(self):
        self.assertTrue(errors(GOOD.replace('Kept.', 'Kept \u2014 really.')))
        self.assertTrue(errors(GOOD.replace('Kept.', 'Kept\there.')))

    def test_unknown_reference_passes_without_the_inventory(self):
        self.assertEqual(errors(GOOD.replace('FORK-114', 'FORK-999'), ids=None), [])

    def test_an_entry_must_link_its_own_file(self):
        self.assertTrue(any('tidy' in error for error in errors(PLAIN)))
        self.assertTrue(any('tidy' in error for error in errors(GOOD.replace(L114, 'FORK-114'))))
        self.assertTrue(errors(GOOD.replace(L114, '[FORK-114](fork_changes/FORK-081.md)')))
        self.assertTrue(errors(GOOD.replace(L114, '[FORK-114](FORK_CHANGES.md)')))

    def test_a_bullet_is_measured_without_its_links(self):
        longest = 'Added ' + 'x' * (whats_new.MAX_BULLET - len('Added . (FORK-114)')) + f'. ({L114})'
        self.assertEqual(whats_new.bullet_errors(longest, IDS), [])
        self.assertTrue(whats_new.bullet_errors(longest.replace('Added x', 'Added xx'), IDS))

    def test_repeated_bullet_fails_linked_or_not(self):
        self.assertTrue(any('twice' in error for error in errors(GOOD + '- Added Dead Bodies Kept. (FORK-114)\n')))

    def test_empty_section_and_repeated_bullet_fail(self):
        self.assertTrue(errors(GOOD.replace(f'- Added Dead Bodies Kept. ({L114})\n', '')))
        self.assertTrue(errors(GOOD + f'- Added Dead Bodies Kept. ({L114})\n'))


class Edit(unittest.TestCase):
    def test_render_round_trips(self):
        preamble, sections, _ = whats_new.parse(GOOD)
        self.assertEqual(whats_new.render(preamble, sections), GOOD)

    def test_tidy_joins_a_union_merge(self):
        merged = GOOD.replace('## 2026-12-03', '## 2026-12-05\n\n- Added Dead Bodies Kept. (FORK-114)\n'
                              f'- Fixed Y. ({L114})\n\n## 2026-12-03')
        self.assertTrue(errors(merged))
        preamble, sections, _ = whats_new.parse(merged)
        tidied = whats_new.render(preamble, sections)
        self.assertIn(f'- Added Dead Bodies Kept. ({L114})\n- Fixed Y. ({L114})\n\n## 2026-12-03', tidied)
        self.assertEqual(tidied.count('## 2026-12-05'), 1)
        self.assertEqual(tidied.count('Added Dead Bodies Kept'), 1)
        self.assertEqual(errors(tidied), [])

    def test_tidy_links_a_file_from_before_the_links(self):
        preamble, sections, _ = whats_new.parse(PLAIN)

        tidied = whats_new.render(preamble, sections)

        self.assertEqual(tidied, GOOD)

    def test_linked_and_plain_undo_each_other(self):
        bullet = 'Fixed a pale band. (FORK-081, issue #15, FORK-114)'

        stored = whats_new.linked(bullet)

        self.assertEqual(stored, f'Fixed a pale band. ({L081}, issue #15, {L114})')
        self.assertEqual(whats_new.plain(stored), bullet)
        self.assertEqual(whats_new.linked(stored), stored)
        self.assertEqual(whats_new.linked('Fixed FORK-081 without brackets.'), 'Fixed FORK-081 without brackets.')

    def test_add_extends_today_or_opens_a_new_day(self):
        same = whats_new.add(GOOD, 'Fixed Z. (FORK-114)', '2026-12-05')
        self.assertIn(f'- Added Dead Bodies Kept. ({L114})\n- Fixed Z. ({L114})\n\n## 2026-12-03', same)
        new = whats_new.add(GOOD, 'Fixed Z. (FORK-114)', '2026-12-06')
        self.assertIn(f'Intro.\n\n## 2026-12-06\n\n- Fixed Z. ({L114})\n\n## 2026-12-05', new)
        self.assertEqual(errors(new, today=datetime.date(2026, 12, 6)), [])


class Since(unittest.TestCase):
    OLD = GOOD.replace(f'## 2026-12-05\n\n- Added Dead Bodies Kept. ({L114})\n\n', '')

    def test_lists_only_what_the_old_file_lacked(self):
        newer = whats_new.add(GOOD, 'Fixed a late line. (FORK-081)', '2026-12-03')
        self.assertEqual(whats_new.new_since(self.OLD, newer, '2026-12-04'),
                         [('2026-12-05', ['Added Dead Bodies Kept. (FORK-114)']),
                          ('2026-12-03', ['Fixed a late line. (FORK-081)'])])
        self.assertEqual(whats_new.new_since(GOOD, GOOD, '2026-12-05'), [])

    def test_linking_the_entries_makes_no_line_new(self):
        self.assertEqual(whats_new.new_since(PLAIN, GOOD, '2026-12-05'), [])
        self.assertEqual(whats_new.new_since(GOOD, PLAIN, '2026-12-05'), [])

    def test_without_an_old_file_goes_by_date(self):
        self.assertEqual(whats_new.new_since(None, GOOD, '2026-12-03'),
                         [('2026-12-05', ['Added Dead Bodies Kept. (FORK-114)'])])
        self.assertEqual(whats_new.new_since(None, GOOD, '2026-12-05'), [])

    def test_notes_group_by_date_or_say_nothing_changed(self):
        text = whats_new.notes(whats_new.new_since(self.OLD, GOOD, '2026-12-04'))
        self.assertEqual(text, "## What's new in this build\n\n**2026-12-05**\n\n"
                               '- Added Dead Bodies Kept. (FORK-114)\n')
        self.assertIn('Nothing a player would notice', whats_new.notes([]))
        self.assertIn('Nothing a player would notice', whats_new.notes([], 'https://host/o/r/blob/abc'))
        self.assertEqual(whats_new.notes([]).count('\n'), 3)

    def test_notes_link_each_entry_under_a_url(self):
        fresh = whats_new.new_since(self.OLD, GOOD, '2026-12-04')

        text = whats_new.notes(fresh, 'https://host/o/r/blob/abc/')

        self.assertIn('- Added Dead Bodies Kept. ([FORK-114](https://host/o/r/blob/abc/fork_changes/FORK-114.md))\n', text)


class Embed(unittest.TestCase):
    def test_writes_a_date_and_each_bullet_without_its_entries(self):
        text = whats_new.embed(GOOD)
        self.assertEqual(text.splitlines()[1:], [
            'PORT_WHATS_NEW_DATE("2026-12-05")',
            'PORT_WHATS_NEW_LINE("Added Dead Bodies Kept.")',
            'PORT_WHATS_NEW_DATE("2026-12-03")',
            'PORT_WHATS_NEW_LINE("Added Relentless 2x.")',
            'PORT_WHATS_NEW_LINE("Fixed a pale band.")'])
        self.assertEqual(whats_new.embed(PLAIN), text)

    def test_escapes_what_a_c_string_cannot_hold(self):
        self.assertEqual(whats_new.c_string('a "b" \\ c??)'), '"a \\"b\\" \\\\ c?\\?)"')

    def test_real_file_embeds_every_bullet(self):
        text = whats_new.read()
        bullets = sum(len(group) for _, group in whats_new.parse(text)[1])
        self.assertEqual(whats_new.embed(text).count('PORT_WHATS_NEW_LINE('), bullets)


class CommitMessage(unittest.TestCase):
    def test_only_game_paths_need_a_line(self):
        self.assertFalse(whats_new.needs_entry(['scripts/port/x.py', 'README.md', 'web/tests/a.ts'], [], 'Tidy'))
        for path in ('src/game/front.c', 'port/src/a.c', 'web/src/app.tsx', 'include/x.h'):
            self.assertTrue(whats_new.needs_entry([path], [], 'Add X'), path)

    def test_a_bullet_or_the_none_line_satisfies_it(self):
        staged = ['src/game/front.c']
        self.assertFalse(whats_new.needs_entry(staged, ['+- Added X. (FORK-114)'], 'Add X'))
        self.assertFalse(whats_new.needs_entry(staged, [], 'Refactor\n\nChangelog: none\n'))
        self.assertFalse(whats_new.needs_entry(staged, [], 'Refactor\n\nchangelog: None (tooling)\n'))
        self.assertTrue(whats_new.needs_entry(staged, [], 'Refactor\n\n# Changelog: none\n'))
        self.assertTrue(whats_new.needs_entry(staged, [], 'Say Changelog: none is allowed\n'))


if __name__ == '__main__':
    unittest.main()
