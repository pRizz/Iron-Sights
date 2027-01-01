"""Check the pool stress test's pure parts: log parsing, the verdict, the cases and their settings."""
import argparse
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import pool_stress as stress  # noqa: E402

LOG = '''ge: pool peak props 0 of 31200 bytes
ge: graphics buffer grew: half 0 has 1 added blocks, 61249 KB left in the stage bank
ge: graphics buffer grew: half 0 has 3 added blocks, 60993 KB left in the stage bank
ge: pool peak room memory 99184 of 512000 bytes
ge: pool peak graphics buffer 143000 of 143360 bytes
ge: pool peak props 32916 of 81120 bytes
'''


class LogTests(unittest.TestCase):
    def test_the_fullest_moment_of_each_pool_is_kept(self):
        result = stress.read_log(LOG, 'dam-fight')
        self.assertEqual(result.peaks['props'], stress.Peak(32916, 81120, 'dam-fight'))
        self.assertEqual(result.problems, [])

    def test_a_pool_that_grows_is_judged_by_its_blocks(self):
        result = stress.read_log(LOG, 'dam-fight')
        self.assertNotIn('graphics buffer', result.peaks)
        self.assertEqual(result.peaks['graphics buffer blocks'].used, 3)

    def test_a_64_bit_log_reads_the_same(self):
        text = 'ge: lp64: peak props 5 of 10 bytes\nge: lp64: pool "room memory" exhausted (request 9 bytes)\n'
        result = stress.read_log(text, 'dam-tour')
        self.assertEqual(result.peaks['props'].share, 0.5)
        self.assertEqual(result.problems, ['dam-tour: room memory turned a request away'])

    def test_each_kind_of_failure_is_named_once(self):
        lines = ['ge: pool "props" exhausted (request 52 bytes)',
                 'ge: draw step "prop" wrote 5000 commands; room is kept for 4096',
                 'ge: FATAL: Character pool exhausted (10 slots)',
                 'ge: EXCEPTION 0xc0000005 at 0x1']
        problems = stress.read_log('\n'.join(lines*2), 'dam-tour').problems
        self.assertEqual(len(problems), 4)


class VerdictTests(unittest.TestCase):
    def results(self, used):
        return [stress.Result({'props': stress.Peak(10, 100, 'a')}, []),
                stress.Result({'props': stress.Peak(used, 100, 'b')}, [])]

    def test_a_pool_at_the_limit_passes_and_one_past_it_fails(self):
        self.assertEqual(stress.judge(self.results(75), {})[1], [])
        ranked, failures = stress.judge(self.results(76), {})
        self.assertEqual(ranked[0][1].case, 'b')
        self.assertEqual(failures, ['props reached 76% of its size, over 75% (b)'])

    def test_a_reviewed_pool_may_go_to_its_own_limit(self):
        self.assertEqual(stress.judge(self.results(90), {'props': 0.9})[1], [])
        self.assertEqual(len(stress.judge(self.results(91), {'props': 0.9})[1]), 1)

    def test_a_reviewed_line_needs_its_reason(self):
        self.assertEqual(stress.read_reviewed('# note\n\ngun room 80%: one model a gun\n'), {'gun room': 0.8})
        with self.assertRaises(ValueError):
            stress.read_reviewed('gun room 80%:\n')

    def test_the_reviewed_file_parses(self):
        stress.read_reviewed(stress.REVIEWED.read_text(encoding='utf-8'))


class CaseTests(unittest.TestCase):
    def options(self, **env):
        return argparse.Namespace(visible=False, env=env)

    def test_a_level_is_played_four_ways_and_an_arena_in_three_modes(self):
        self.assertEqual([case.name for case in stress.cases(['dam', 'temple'])],
                         ['dam-tour', 'dam-fight', 'dam-bodies', 'dam-coop', 'temple-versus', 'temple-flags',
                          'temple-hill'])

    def test_every_run_is_hidden_silent_and_ends_itself(self):
        for case in stress.cases(['dam', 'temple']):
            env = stress.run_env(case, Path('rom'), self.options())
            self.assertEqual((env['GE_WINDOW_HIDDEN'], env['SDL_AUDIODRIVER']), ('1', 'dummy'))
            self.assertTrue('GE_LOADTOUR' in env or 'GE_BENCH_END' in env, case.name)

    def test_an_extra_variable_reaches_the_run(self):
        env = stress.run_env(stress.Case('dam', 'tour'), Path('rom'), self.options(GE_DYN_MAX_BLOCKS='0'))
        self.assertEqual(env['GE_DYN_MAX_BLOCKS'], '0')

    def test_only_the_bodies_case_keeps_bodies(self):
        self.assertIn('dead_bodies_kept=0', stress.ini_lines(stress.Case('dam', 'fight')))
        self.assertIn('dead_bodies_kept=2', stress.ini_lines(stress.Case('dam', 'bodies')))

    def test_every_stress_setting_is_a_real_one(self):
        """A renamed setting would leave the test playing without it, and passing."""
        known = '\n'.join(path.read_text(encoding='utf-8', errors='replace')
                          for path in (stress.REPO/'port'/'src').glob('*.c'))
        self.assertEqual([key for key in stress.STRESS if f'"{key}"' not in known], [])

    def test_an_unknown_level_is_refused(self):
        with self.assertRaises(SystemExit):
            stress.parse(['nowhere'])


if __name__ == '__main__':
    unittest.main()
