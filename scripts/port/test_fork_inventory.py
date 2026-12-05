#!/usr/bin/env python3
"""ROM-free checks for the fork inventory tool (FORK-012)."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fork_inventory as inventory  # noqa: E402

HEAD = '# Inventory of the fork\n\nThe baseline.\n\n## Inventory\n'
ROW_1 = '- [FORK-001](fork_changes/FORK-001.md) — First thing'
ROW_2 = '- [FORK-002](fork_changes/FORK-002.md) — Second thing'
LONG = ('- **Now:** the row reads `[display] fullscreen=windowed` from the file and [the guide](../scripts/port/a b.md) '
        'says why, in 1. a list - of sorts > that # goes on for long enough to need three lines of seventy-eight.')


def make_root(folder, entries, index_body=None):
    """A repository root holding the entries {id: text} and a FORK_CHANGES.md."""
    root = Path(folder)
    for entry_id, text in entries.items():
        inventory.write(root / inventory.FOLDER / f'{entry_id}.md', text)
    (root / inventory.FOLDER).mkdir(exist_ok=True)
    inventory.write(root / inventory.INDEX, HEAD + ('' if index_body is None else index_body))
    if index_body is None:
        inventory.write_index(root)
    return root


class Index(unittest.TestCase):
    def test_the_real_inventory_passes(self):
        self.assertEqual(inventory.check(inventory.ROOT), [])

    def test_list_is_newest_first_under_the_kept_head(self):
        text = inventory.indexed(HEAD + '\nstale\n', {'FORK-001': 'First thing', 'FORK-002': 'Second thing'})

        self.assertEqual(text, f'{HEAD}\n{ROW_2}\n{ROW_1}\n')

    def test_a_stale_list_names_the_index_command(self):
        titles = {'FORK-001': 'First thing', 'FORK-002': 'Second thing'}

        self.assertEqual(inventory.index_errors(f'{HEAD}\n{ROW_2}\n{ROW_1}\n', titles), [])
        self.assertIn('index"', inventory.index_errors(f'{HEAD}\n{ROW_1}\n{ROW_2}\n', titles)[0])
        self.assertIn('index"', inventory.index_errors(f'{HEAD}\n{ROW_1}\n', titles)[0])

    def test_an_entry_written_into_the_list_names_the_adopt_command(self):
        text = f'{HEAD}\n### FORK-002 — Second thing\n\nBody.\n\n{ROW_1}\n'

        self.assertIn('adopt REF"', inventory.index_errors(text, {'FORK-001': 'First thing'})[0])

    def test_a_file_without_the_heading_fails(self):
        self.assertTrue(inventory.index_errors('# Inventory of the fork\n', {}))

    def test_sections_end_at_the_list_and_strays_are_named(self):
        body = ['', '### FORK-003 — Third', '', 'Its text.', ROW_2, 'a stray line', '### FORK-004 — Fourth', 'More.']

        found, stray = inventory.sections(body)

        self.assertEqual(found, [('FORK-003', 'Third', ['', 'Its text.']), ('FORK-004', 'Fourth', ['More.'])])
        self.assertEqual(stray, ['a stray line'])

    def test_a_title_is_the_first_line_only(self):
        self.assertEqual(inventory.maybe_title('# FORK-007 — Seven\n\nText.\n'), ('FORK-007', 'Seven'))
        self.assertIsNone(inventory.maybe_title('### FORK-007 — Seven\n'))
        self.assertIsNone(inventory.maybe_title('\n# FORK-007 — Seven\n'))


class Links(unittest.TestCase):
    def test_relative_targets_move_down_and_others_stay(self):
        text = ('[a](scripts/a.md#part) [b](https://example.com/x) [c](#local) [d](/root.md) '
                '[e](#fork-030--native-sentry-crash-reporting) ![f](review/f.png)')

        moved = inventory.relink(text, 1)

        self.assertEqual(moved, '[a](../scripts/a.md#part) [b](https://example.com/x) [c](#local) [d](/root.md) '
                                '[e](FORK-030.md) ![f](../review/f.png)')
        self.assertIn('[e](../FORK-030.md)', inventory.relink(text, 2))
        self.assertIn('[a](../../scripts/a.md#part)', inventory.relink(text, 2))

    def test_relative_links_skip_code_spans_fragments_and_addresses(self):
        text = 'See [a](../a.md#x), `[not](a-link.md)`, [b](https://example.com) and [c](#here).\n[d](FORK-002.md)'

        self.assertEqual(inventory.relative_links(text), ['../a.md', 'FORK-002.md'])

    def test_an_old_section_becomes_an_entry_file(self):
        text = inventory.entry_text('FORK-009', 'Nine', ['', '**Status:** done, see [x](scripts/x.py).', '', ''])

        self.assertEqual(text, '# FORK-009 — Nine\n\n**Status:** done, see [x](../scripts/x.py).\n')


class Wrap(unittest.TestCase):
    def test_short_lines_tables_and_headings_are_left(self):
        for line in ('short', '| ' + 'cell | ' * 40, '### ' + 'word ' * 40, 'x' * 300):
            self.assertEqual(inventory.wrap_line(line), [line])

    def test_a_list_item_hangs_and_keeps_every_word(self):
        lines = inventory.wrap_line(LONG)

        self.assertGreater(len(lines), 2)
        self.assertTrue(lines[0].startswith('- **Now:**'))
        self.assertTrue(all(line.startswith('  ') and not line.startswith('   ') for line in lines[1:]))
        self.assertEqual(' '.join(lines).split(), LONG.split())

    def test_no_break_inside_a_code_span_or_a_link_target(self):
        spans = inventory.wrap_line(' '.join(['`a b c d e f g h`'] * 12))
        doubled = inventory.wrap_line(' '.join(['``a ` c d e f g h``'] * 12))
        targets = inventory.wrap_line(' '.join(['[t](a b c d e f (g) h.md)'] * 12))

        self.assertGreater(min(len(spans), len(doubled), len(targets)), 2)
        self.assertTrue(all(line.count('`') % 2 == 0 for line in spans))
        self.assertTrue(all(line.count('``') % 2 == 0 for line in doubled))
        self.assertTrue(all(line.count('[t](') == line.count('h.md)') for line in targets))

    def test_an_unclosed_code_span_or_target_still_wraps(self):
        lines = inventory.wrap_line('a ` b ' + 'word ' * 30 + '](c ' + 'word ' * 10)

        self.assertGreater(len(lines), 2)

    def test_no_line_starts_with_what_would_open_a_block(self):
        full = 'w' * inventory.WRAP_WIDTH
        marks = ('-', '1.', '12)', '>=', '#', '+', '*', '---', '===', '<br>', '|', '```')
        line = ' '.join(f'{full} {mark}' for mark in marks)

        lines = inventory.wrap_line(line)

        self.assertEqual(len(lines), len(marks))
        self.assertEqual([line for line in lines if not line.startswith(full + ' ')], [])
        self.assertEqual(' '.join(lines), line)

    def test_a_word_that_only_looks_like_a_marker_may_start_a_line(self):
        full = 'w' * inventory.WRAP_WIDTH

        lines = inventory.wrap_line(' '.join(f'{full} {word}' for word in ('-DGE_VIDEO=ON', '*italic*', '#104', '(2026).')))

        self.assertEqual(len(lines), 8)

    def test_a_nested_item_and_a_quote_keep_their_lead(self):
        nested = inventory.wrap_line('  10. ' + 'word ' * 30)
        quoted = inventory.wrap_line('> ' + 'word ' * 30)

        self.assertTrue(all(line.startswith('      word') for line in nested[1:]))
        self.assertTrue(all(line.startswith('> word') for line in quoted))

    def test_fenced_code_is_left(self):
        text = '```\n' + 'code ' * 40 + '\n```\n' + 'word ' * 40

        wrapped = inventory.wrap_text(text).split('\n')

        self.assertEqual(wrapped[1], 'code ' * 40)
        self.assertGreater(len(wrapped), 5)


class Shape(unittest.TestCase):
    def test_a_long_line_names_the_wrap_command_and_a_row_has_its_own_limit(self):
        row = '| ' + 'x' * inventory.MAX_LINE + ' |'

        self.assertEqual(inventory.shape_errors('a.md', 'x' * inventory.MAX_LINE + '\n' + row), [])
        self.assertIn('wrap a.md', inventory.shape_errors('a.md', 'ok\n' + 'x' * (inventory.MAX_LINE + 1))[0])
        self.assertIn('a.md:1:', inventory.shape_errors('a.md', '| ' + 'x' * inventory.MAX_ROW)[0])

    def test_a_file_past_the_size_limit_fails(self):
        text = ('x' * 99 + '\n') * (inventory.MAX_FILE // 100 + 1)

        self.assertIn('bytes', inventory.shape_errors('a.md', text)[0])


class Commands(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)

    def test_new_takes_the_next_number_and_lists_it(self):
        root = make_root(self.folder.name, {'FORK-001': '# FORK-001 — First thing\n', 'FORK-007': '# FORK-007 — Seven\n'})

        written, errors = inventory.new_entry(root, ' Eight things ')

        self.assertEqual((errors, [path.name for path in written]), ([], ['FORK-008.md']))
        self.assertTrue(inventory.read(written[0]).startswith('# FORK-008 — Eight things\n\n**Status:**'))
        self.assertIn('- [FORK-008](fork_changes/FORK-008.md) — Eight things\n- [FORK-007]', inventory.read(root / inventory.INDEX))
        self.assertEqual(inventory.check(root), [])

    def test_new_refuses_an_empty_title(self):
        root = make_root(self.folder.name, {})

        self.assertEqual(inventory.new_entry(root, ' ')[0], [])
        self.assertTrue(inventory.new_entry(root, 'two\nlines')[1])

    def test_index_settles_a_conflict_in_the_list_but_not_above_it(self):
        root = make_root(self.folder.name, {'FORK-001': '# FORK-001 — First thing\n', 'FORK-002': '# FORK-002 — Second thing\n'})
        listed = inventory.read(root / inventory.INDEX)
        inventory.write(root / inventory.INDEX, f'{HEAD}\n<<<<<<< HEAD\n{ROW_2}\n=======\n- other\n>>>>>>> work\n{ROW_1}\n')
        self.assertTrue(any('markers' in error for error in inventory.check(root)))

        errors = inventory.write_index(root)

        self.assertEqual((errors, inventory.read(root / inventory.INDEX)), ([], listed))
        inventory.write(root / inventory.INDEX, listed.replace('The baseline.', '<<<<<<< HEAD\nThe baseline.'))
        self.assertIn('by hand', inventory.write_index(root)[0])

    def test_check_names_a_wrong_first_line_a_stray_file_and_a_dead_link(self):
        root = make_root(self.folder.name, {'FORK-001': '# FORK-001 — First thing\n\n[gone](../nowhere.md)\n'})
        inventory.write(root / inventory.FOLDER / 'FORK-002.md', '### FORK-002 — Second thing\n')
        inventory.write(root / inventory.FOLDER / 'notes.md', 'x\n')

        errors = '\n'.join(inventory.check(root))

        self.assertIn('FORK-002.md: its first line is not "# FORK-002 — Title"', errors)
        self.assertIn('notes.md: not an entry', errors)
        self.assertIn('FORK-001.md: links ../nowhere.md, which is no file', errors)

    def test_a_part_must_be_linked_from_its_entry(self):
        root = make_root(self.folder.name, {'FORK-001': '# FORK-001 — First thing\n\n[one](FORK-001/one.md)\n'})
        inventory.write(root / inventory.FOLDER / 'FORK-001' / 'one.md', '# One\n\n[up](../FORK-001.md)\n')
        self.assertEqual(inventory.check(root), [])
        inventory.write(root / inventory.FOLDER / 'FORK-001' / 'two.md', '# Two\n')
        inventory.write(root / inventory.FOLDER / 'FORK-005' / 'one.md', '# One\n')

        errors = '\n'.join(inventory.check(root))

        self.assertIn('FORK-001/two.md: FORK-001.md does not link it', errors)
        self.assertIn('FORK-005/: no entry FORK-005.md beside it', errors)

    def test_wrap_rewrites_only_a_file_with_a_long_line(self):
        path = Path(self.folder.name) / 'entry.md'
        inventory.write(path, f'# FORK-001 — First thing\n\n{LONG}\n')

        errors = inventory.wrap_files([path, Path(self.folder.name) / 'missing.md'])

        self.assertEqual(len(errors), 1)
        self.assertEqual(inventory.shape_errors('entry.md', inventory.read(path)), [])
        self.assertEqual(inventory.read(path).split(), f'# FORK-001 — First thing\n\n{LONG}\n'.split())


# FORK_CHANGES.md as it was before the split, and a branch's later version of it
OLD = f'{HEAD}\n### FORK-002 — Second thing\n\nIts text, with [a link](scripts/x.py).\n\n### FORK-001 — First thing\n\nThe first.\n'
BRANCH = OLD.replace('The first.', 'The first, changed.').replace(f'{HEAD}\n', f'{HEAD}\n### FORK-003 — Third\n\nNew.\n\n')


class Adoption(unittest.TestCase):
    def test_an_old_file_becomes_wrapped_relinked_entry_files(self):
        long_section = f'{HEAD}\n### FORK-004 — Four\n\n{LONG[2:]}\n'

        entries = inventory.old_entries(OLD)
        long_entry = inventory.old_entries(long_section)['FORK-004']

        self.assertEqual(entries, {'FORK-002': '# FORK-002 — Second thing\n\nIts text, with [a link](../scripts/x.py).\n',
                                   'FORK-001': '# FORK-001 — First thing\n\nThe first.\n'})
        self.assertEqual(inventory.shape_errors('x.md', long_entry), [])
        self.assertLess(max(map(len, long_entry.split('\n'))), inventory.WRAP_OVER)

    def test_it_names_what_a_branch_added_changed_and_removed(self):
        without_second = BRANCH.replace('### FORK-002 — Second thing\n\nIts text, with [a link](scripts/x.py).\n\n', '')

        added, changed, removed = inventory.adoption(OLD, without_second)

        self.assertEqual(added, {'FORK-003': '# FORK-003 — Third\n\nNew.\n'})
        self.assertEqual(changed, {'FORK-001': ('# FORK-001 — First thing\n\nThe first.\n',
                                                '# FORK-001 — First thing\n\nThe first, changed.\n')})
        self.assertEqual(removed, ['FORK-002'])

    def test_an_untouched_branch_adopts_nothing(self):
        self.assertEqual(inventory.adoption(OLD, OLD), ({}, {}, []))


@unittest.skipUnless(shutil.which('git'), 'needs git')
class AdoptInGit(unittest.TestCase):
    """main splits the inventory while the branch `work` still writes the one file."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.git('init', '-q', '-b', 'main')
        self.commit('one file', {inventory.INDEX: OLD})
        self.git('checkout', '-q', '-b', 'work')
        self.commit('the branch', {inventory.INDEX: BRANCH})
        self.git('checkout', '-q', 'main')
        files = {f'{inventory.FOLDER}/{entry_id}.md': text for entry_id, text in inventory.old_entries(OLD).items()}
        titles = {entry_id: inventory.maybe_title(text)[1] for entry_id, text in inventory.old_entries(OLD).items()}
        self.commit('the split', {**files, inventory.INDEX: inventory.indexed(OLD, titles)})

    def git(self, *args, check=True):
        done = subprocess.run(['git', '-C', str(self.root), '-c', 'user.name=t', '-c', 'user.email=t@example.invalid',
                               '-c', 'commit.gpgsign=false', '-c', 'core.autocrlf=false', *args], capture_output=True)
        if check and done.returncode:
            self.fail(f'git {args}: {done.stderr.decode()}')
        return done.returncode

    def commit(self, message, files):
        for name, text in files.items():
            inventory.write(self.root / name, text)
        self.git('add', '-A')
        self.git('commit', '-q', '-m', message)

    def entry(self, entry_id):
        return inventory.read(self.root / inventory.FOLDER / f'{entry_id}.md')

    def test_merging_the_branch_conflicts_and_adopt_carries_it_over(self):
        self.assertNotEqual(self.git('merge', '-q', 'work', check=False), 0)

        written, errors = inventory.adopt(self.root, 'MERGE_HEAD')

        self.assertEqual((errors, [path.name for path in written]), ([], ['FORK-003.md', 'FORK-001.md']))
        self.assertEqual(self.entry('FORK-003'), '# FORK-003 — Third\n\nNew.\n')
        self.assertEqual(self.entry('FORK-001'), '# FORK-001 — First thing\n\nThe first, changed.\n')
        self.assertTrue(inventory.read(self.root / inventory.INDEX).endswith(
            '- [FORK-003](fork_changes/FORK-003.md) — Third\n' + ROW_2 + '\n' + ROW_1 + '\n'))
        self.assertEqual([error for error in inventory.check(self.root) if 'no file' not in error], [])

    def test_merging_main_into_the_branch_adopts_from_head(self):
        self.git('checkout', '-q', 'work')
        self.assertNotEqual(self.git('merge', '-q', 'main', check=False), 0)

        written, errors = inventory.adopt(self.root, 'HEAD')

        self.assertEqual((errors, len(written)), ([], 2))
        self.assertEqual(self.entry('FORK-001'), '# FORK-001 — First thing\n\nThe first, changed.\n')

    def test_a_rebase_adopts_each_commit_against_its_parent(self):
        self.git('checkout', '-q', 'work')
        self.commit('the branch again', {inventory.INDEX: BRANCH.replace('New.', 'New, revised.')})
        self.assertNotEqual(self.git('rebase', '-q', 'main', check=False), 0)

        first = inventory.adopt(self.root, 'REBASE_HEAD', 'REBASE_HEAD~1')
        self.git('add', '-A')
        self.assertNotEqual(self.git('-c', 'core.editor=true', 'rebase', '--continue', check=False), 0)
        second = inventory.adopt(self.root, 'REBASE_HEAD', 'REBASE_HEAD~1')
        self.git('add', '-A')
        self.git('-c', 'core.editor=true', 'rebase', '--continue')

        self.assertEqual((first[1], [path.name for path in first[0]]), ([], ['FORK-003.md', 'FORK-001.md']))
        self.assertEqual((second[1], [path.name for path in second[0]]), ([], ['FORK-003.md']))
        self.assertEqual(self.entry('FORK-003'), '# FORK-003 — Third\n\nNew, revised.\n')
        self.assertEqual([error for error in inventory.check(self.root) if 'no file' not in error], [])
        self.assertEqual(self.git('status', '--porcelain'), 0)

    def test_a_change_main_also_made_is_merged_or_marked(self):
        self.commit('main too', {f'{inventory.FOLDER}/FORK-001.md': '# FORK-001 — First, renamed on main\n\nThe first.\n'})
        self.git('merge', '-q', 'work', check=False)

        self.assertEqual(inventory.adopt(self.root, 'MERGE_HEAD')[1], [])
        self.assertEqual(self.entry('FORK-001'), '# FORK-001 — First, renamed on main\n\nThe first, changed.\n')
        self.assertIn('FORK-001.md) — First, renamed on main\n', inventory.read(self.root / inventory.INDEX))

        inventory.write(self.root / inventory.FOLDER / 'FORK-001.md', '# FORK-001 — First thing\n\nThe first, on main.\n')
        (self.root / inventory.FOLDER / 'FORK-003.md').unlink()
        errors = inventory.adopt(self.root, 'MERGE_HEAD')[1]

        self.assertIn('FORK-001.md: 1 conflict(s)', errors[0])
        self.assertTrue(any('markers' in error for error in inventory.check(self.root)))

    def test_a_taken_number_or_a_missing_entry_is_refused_and_nothing_written(self):
        self.commit('main took three', {f'{inventory.FOLDER}/FORK-003.md': '# FORK-003 — Main\'s third\n'})
        self.git('merge', '-q', 'work', check=False)

        written, errors = inventory.adopt(self.root, 'MERGE_HEAD')

        self.assertEqual(written, [])
        self.assertIn('FORK-003.md exists already', errors[0])
        self.assertEqual(self.entry('FORK-001'), '# FORK-001 — First thing\n\nThe first.\n')

    def test_a_ref_without_old_entries_or_without_a_commit_is_refused(self):
        self.assertIn('nothing to adopt', inventory.adopt(self.root, 'HEAD')[1][0])
        self.assertIn('no commit', inventory.adopt(self.root, 'no-such-ref')[1][0])


if __name__ == '__main__':
    unittest.main()
