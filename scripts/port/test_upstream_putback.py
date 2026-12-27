#!/usr/bin/env python3
"""Checks of the put-back ledger's tool (upstream_putback.py) that need no upstream commit."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import upstream_putback as tool  # noqa: E402

DIFF = """diff --git a/src/game/front.c b/src/game/front.c
--- a/src/game/front.c
+++ b/src/game/front.c
@@ -10,0 +11,2 @@ void menu_init(void)
+    portThing(); /* FORK-103 */
+    portOther(); /* FORK-007, FORK-103 */
@@ -40 +42 @@ static s32 portOskTick(void)
-    old();
+    fresh();
@@ -90,2 +91,0 @@
-#include <a.h>
-#include <b.h>
"""


def row(**changes: str) -> dict[str, str]:
    base = {column: '' for column in tool.COLUMNS}
    base.update({'id': 'front.c#1', 'state': 'pending'})
    base.update(changes)
    return base


class Hunks(unittest.TestCase):
    def test_each_hunk_has_its_line_counts_function_and_entries(self):
        # Arrange / Act
        hunks = tool.parse_hunks('src/game/front.c', DIFF)

        # Assert
        self.assertEqual([(h.line, h.added, h.removed, h.function) for h in hunks],
                         [(10, 2, 0, 'menu_init'), (40, 1, 1, 'portOskTick'), (90, 0, 2, tool.FILE_SCOPE)])
        self.assertEqual(hunks[0].entries, ('FORK-007', 'FORK-103'))
        self.assertEqual(hunks[1].entries, ())

    def test_a_keyword_before_a_bracket_is_not_a_function(self):
        self.assertEqual(tool.function_named('    if (x) {'), tool.FILE_SCOPE)
        self.assertEqual(tool.function_named('Gfx *draw(Gfx *gdl) { if (x)'), 'draw')


class Definitions(unittest.TestCase):
    def test_a_prototype_with_a_comment_after_it_is_not_a_definition(self):
        self.assertIsNone(tool.defined_name('s32  portWheel(s32 notches); /* 1 = the wheel scrolled */'))
        self.assertIsNone(tool.defined_name('s32 portWheel(s32 notches); // scrolled'))
        self.assertEqual(tool.defined_name('s32 portWheel(s32 notches)'), 'portWheel')
        self.assertEqual(tool.defined_name('s32 portWheel(s32 notches) { /* one line */'), 'portWheel')


class WhereNow(unittest.TestCase):
    def test_core_wins_then_a_later_commit_then_nothing(self):
        core, last = {'kept': ['a.c']}, {'kept': ['a.c'], 'moved': ['menu_sheet.c']}
        self.assertEqual(tool.where_now('kept', core, last), 'a.c')
        self.assertEqual(tool.where_now('moved', core, last), 'absent at Core; later: menu_sheet.c')
        self.assertEqual(tool.where_now('gone', core, last), 'absent upstream')
        self.assertEqual(tool.where_now(tool.FILE_SCOPE, core, last), tool.FILE_SCOPE)


class Ledger(unittest.TestCase):
    def test_a_ledger_reads_back_as_written(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/'ledger.tsv'
            rows = [row(), row(id='front.c#2', state='back', note='abc1234')]

            tool.write_ledger(rows, 'a comment', path)

            self.assertEqual(tool.read_ledger(path), rows)
            self.assertNotIn(b'\r', path.read_bytes())

    def test_a_ledger_without_its_column_row_is_refused(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/'ledger.tsv'
            path.write_bytes(b'id\tstate\n')
            with self.assertRaises(ValueError):
                tool.read_ledger(path)

    def test_a_settled_row_needs_its_note_and_a_known_state(self):
        rows = [row(), row(id='front.c#2', state='back'), row(id='front.c#3', state='done', note='x'),
                row(id='front.c#3', state='parked', note='UPS-007')]

        found = tool.problems(rows)

        self.assertEqual(len(found), 3)
        self.assertIn('front.c#2', found[0])
        self.assertIn("'done'", found[1])
        self.assertIn('listed twice', found[2])

    def test_a_carried_row_ends_a_stage_but_not_the_merge(self):
        rows = [row(state='back', note='abc1234'), row(id='a#2', state='carried', note='UPS-007'),
                row(id='a#3', state='parked', note='UPS-010')]

        self.assertEqual(tool.problems(rows), [])
        self.assertEqual(tool.open_rows(rows, done=True, final=False), 0)
        self.assertEqual(tool.open_rows(rows, done=False, final=True), 2)
        self.assertEqual(tool.open_rows(rows + [row(id='a#4')], done=True, final=False), 1)

    def test_the_summary_counts_each_state(self):
        rows = [row(), row(id='a#2'), row(id='a#3', state='parked', note='UPS-007')]
        self.assertEqual(tool.summary(rows), '3 rows: 2 pending, 1 parked')


if __name__ == '__main__':
    unittest.main()
