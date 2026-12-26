#!/usr/bin/env python3
"""ROM-free checks for the stress test's settings review (pool_stress_settings.py)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pool_stress_settings as settings  # noqa: E402

OPTIONS = {'reinforcements', 'fog', 'sprint', 'random_blood'}
UPSTREAM = {'random_blood'}
DECIDED = '# comment\n\nstress reinforcements: more guards\nnone fog sprint: how it looks\n'


def errors(decided=DECIDED, options=OPTIONS, played=frozenset({'reinforcements'})):
    decisions, found = settings.read_decided(decided)
    return found+settings.stress_errors(options, UPSTREAM, decisions, set(played))


class StressSettingsTest(unittest.TestCase):
    def only(self, found, text):
        self.assertEqual(len(found), 1, found)
        self.assertIn(text, found[0])

    def test_accepts_a_decided_tree_and_undecided_upstream_settings(self):
        self.assertEqual(errors(), [])

    def test_rejects_a_new_setting_with_no_decision(self):
        self.only(errors(options=OPTIONS | {'more_smoke'}), 'more_smoke: a new setting with no line')

    def test_rejects_a_line_for_no_setting(self):
        self.only(errors(DECIDED+'none gone: x\n'), 'gone: in pool_stress_settings.txt, but not a setting')

    def test_rejects_a_stress_setting_the_test_does_not_play(self):
        self.only(errors(played=()), "reinforcements: stress in pool_stress_settings.txt, but not in")

    def test_rejects_a_played_setting_not_marked_stress(self):
        self.only(errors(played={'reinforcements', 'fog'}), "fog: in pool_stress.py's STRESS list")

    def test_rejects_a_reasonless_or_repeated_line(self):
        self.only(errors(DECIDED+'none :\n'), 'not "stress KEY')
        self.only(errors(DECIDED+'none fog: again\n'), 'fog: decided twice')

    def test_accepts_this_tree(self):
        self.assertEqual(settings.main(['pool_stress_settings.py']), 0)


if __name__ == '__main__':
    unittest.main()
