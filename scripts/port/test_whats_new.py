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
GOOD = '''# What's new

Intro.

## 2026-12-05

- Added Dead Bodies Kept. (FORK-114)

## 2026-12-03

- Added Relentless 2x. (FORK-081)
- Fixed a pale band. (FORK-081, issue #15)
'''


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
        self.assertTrue(errors(GOOD.replace(' (FORK-114)', '')))
        self.assertTrue(errors(GOOD.replace('(FORK-114)', '(FORK-999)')))
        self.assertTrue(errors(GOOD.replace('Kept. (FORK-114)', 'Kept.\n  (FORK-114)')))
        self.assertTrue(errors(GOOD.replace('Kept.', 'Kept' + ' and more' * 40 + '.')))

    def test_bullet_is_plain_ascii(self):
        self.assertTrue(errors(GOOD.replace('Kept.', 'Kept \u2014 really.')))
        self.assertTrue(errors(GOOD.replace('Kept.', 'Kept\there.')))

    def test_unknown_reference_passes_without_the_inventory(self):
        self.assertEqual(errors(GOOD.replace('(FORK-114)', '(FORK-999)'), ids=None), [])

    def test_empty_section_and_repeated_bullet_fail(self):
        self.assertTrue(errors(GOOD.replace('- Added Dead Bodies Kept. (FORK-114)\n', '')))
        self.assertTrue(errors(GOOD + '- Added Dead Bodies Kept. (FORK-114)\n'))


class Edit(unittest.TestCase):
    def test_render_round_trips(self):
        preamble, sections, _ = whats_new.parse(GOOD)
        self.assertEqual(whats_new.render(preamble, sections), GOOD)

    def test_tidy_joins_a_union_merge(self):
        merged = GOOD.replace('## 2026-12-03', '## 2026-12-05\n\n- Added Dead Bodies Kept. (FORK-114)\n'
                              '- Fixed Y. (FORK-114)\n\n## 2026-12-03')
        self.assertTrue(errors(merged))
        preamble, sections, _ = whats_new.parse(merged)
        tidied = whats_new.render(preamble, sections)
        self.assertIn('- Added Dead Bodies Kept. (FORK-114)\n- Fixed Y. (FORK-114)\n\n## 2026-12-03', tidied)
        self.assertEqual(tidied.count('## 2026-12-05'), 1)
        self.assertEqual(tidied.count('Added Dead Bodies Kept'), 1)
        self.assertEqual(errors(tidied), [])

    def test_add_extends_today_or_opens_a_new_day(self):
        same = whats_new.add(GOOD, 'Fixed Z. (FORK-114)', '2026-12-05')
        self.assertIn('- Added Dead Bodies Kept. (FORK-114)\n- Fixed Z. (FORK-114)\n\n## 2026-12-03', same)
        new = whats_new.add(GOOD, 'Fixed Z. (FORK-114)', '2026-12-06')
        self.assertIn('Intro.\n\n## 2026-12-06\n\n- Fixed Z. (FORK-114)\n\n## 2026-12-05', new)
        self.assertEqual(errors(new, today=datetime.date(2026, 12, 6)), [])


class Since(unittest.TestCase):
    OLD = GOOD.replace('## 2026-12-05\n\n- Added Dead Bodies Kept. (FORK-114)\n\n', '')

    def test_lists_only_what_the_old_file_lacked(self):
        newer = whats_new.add(GOOD, 'Fixed a late line. (FORK-081)', '2026-12-03')
        self.assertEqual(whats_new.new_since(self.OLD, newer, '2026-12-04'),
                         [('2026-12-05', ['Added Dead Bodies Kept. (FORK-114)']),
                          ('2026-12-03', ['Fixed a late line. (FORK-081)'])])
        self.assertEqual(whats_new.new_since(GOOD, GOOD, '2026-12-05'), [])

    def test_without_an_old_file_goes_by_date(self):
        self.assertEqual(whats_new.new_since(None, GOOD, '2026-12-03'),
                         [('2026-12-05', ['Added Dead Bodies Kept. (FORK-114)'])])
        self.assertEqual(whats_new.new_since(None, GOOD, '2026-12-05'), [])

    def test_notes_group_by_date_or_say_nothing_changed(self):
        text = whats_new.notes(whats_new.new_since(self.OLD, GOOD, '2026-12-04'))
        self.assertEqual(text, "## What's new in this build\n\n**2026-12-05**\n\n"
                               '- Added Dead Bodies Kept. (FORK-114)\n')
        self.assertIn('Nothing a player would notice', whats_new.notes([]))
        self.assertEqual(whats_new.notes([]).count('\n'), 3)


class Embed(unittest.TestCase):
    def test_writes_a_date_and_each_bullet_without_its_entries(self):
        text = whats_new.embed(GOOD)
        self.assertEqual(text.splitlines()[1:], [
            'PORT_WHATS_NEW_DATE("2026-12-05")',
            'PORT_WHATS_NEW_LINE("Added Dead Bodies Kept.")',
            'PORT_WHATS_NEW_DATE("2026-12-03")',
            'PORT_WHATS_NEW_LINE("Added Relentless 2x.")',
            'PORT_WHATS_NEW_LINE("Fixed a pale band.")'])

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
