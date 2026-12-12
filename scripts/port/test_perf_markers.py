#!/usr/bin/env python3
"""perf_markers.py: a marker is accepted only with an entry that names its file (FORK-130)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import perf_markers  # noqa: E402


def tree(files):
    root = Path(tempfile.mkdtemp())
    for name, text in files.items():
        path = root/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode('utf-8'))
    for folder in perf_markers.SOURCE_DIRS + ('fork_changes',):
        (root/folder).mkdir(exist_ok=True)
    return root


class PerfMarkers(unittest.TestCase):
    def test_a_marker_whose_entry_names_its_file_passes(self):
        root = tree({'src/game/bg.c': 'x(); /* PERF(FORK-130): kept between frames */\n',
                     'fork_changes/FORK-130.md': 'FORK-130: audit\n\nHooks: [bg.c](../src/game/bg.c)\n'})
        self.assertEqual(perf_markers.problems(root), [])
        self.assertEqual([(m[0], m[1], m[2]) for m in perf_markers.markers(root)], [('src/game/bg.c', 1, 'FORK-130')])

    def test_an_entry_page_may_name_the_file(self):
        root = tree({'port/fast3d/gfx_pc.cpp': '// PERF(FORK-130): lazy\n',
                     'fork_changes/FORK-130.md': 'FORK-130: audit\n',
                     'fork_changes/FORK-130/experiments.md': 'gfx_pc.cpp\n'})
        self.assertEqual(perf_markers.problems(root), [])

    def test_a_marker_without_an_entry_fails(self):
        root = tree({'src/game/bg.c': '/* PERF(): faster */\n/* PERF(see notes) */\n'})
        wrong = perf_markers.problems(root)
        self.assertEqual(len(wrong), 2)
        self.assertIn('src/game/bg.c:1', wrong[0])
        self.assertIn('names no entry', wrong[0])

    def test_a_marker_for_a_missing_entry_fails(self):
        root = tree({'port/src/a.c': '/* PERF(FORK-999): faster */\n'})
        self.assertIn('does not exist', perf_markers.problems(root)[0])

    def test_an_entry_that_does_not_name_the_file_fails(self):
        root = tree({'port/src/a.c': '/* PERF(FORK-130): faster */\n',
                     'fork_changes/FORK-130.md': 'FORK-130: audit\n\nHooks: b.c\n'})
        self.assertIn('does not name a.c', perf_markers.problems(root)[0])

    def test_other_files_and_other_words_are_left_alone(self):
        root = tree({'port/src/notes.md': 'PERF(nothing)\n', 'scripts/x.py': '# PERF(nothing)\n',
                     'port/src/a.c': 'int SUPERF(int x); /* PERFORM(x) */\n'})
        self.assertEqual(perf_markers.markers(root), [])

    def test_the_tree_passes(self):
        self.assertEqual(perf_markers.problems(perf_markers.ROOT), [])


if __name__ == '__main__':
    unittest.main()
