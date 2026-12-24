#!/usr/bin/env python3
"""ROM-free checks for the achievements fair-play review (ra_fairplay.py)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ra_fairplay as fair  # noqa: E402

SOURCE = '''
void portRaGameFairInput(PortRaFairInput *out)
{
    out->unlock_all = portUnlockAll();
    out->allow_noclip = raOption("allow_noclip", &rows[0]);
}

static void other(void)
{
    raOption("sprint", &row);
}
'''
OPTIONS = {'allow_noclip', 'sprint', 'fog', 'unlock_all', 'music_volume'}
UPSTREAM = {'unlock_all', 'music_volume'}
REVIEWED = '# comment\n\npauses allow_noclip: flies\npauses unlock_all: upstream\nactive sprint fog: allowed\n'


def errors(reviewed=REVIEWED, options=OPTIONS, source=SOURCE):
    decisions, found = fair.read_reviewed(reviewed)
    return found+fair.fairplay_errors(options, UPSTREAM, decisions, fair.keys_read(source))


class FairPlayTest(unittest.TestCase):
    def test_reads_only_the_fair_play_function(self):
        self.assertEqual(fair.keys_read(SOURCE), {'allow_noclip', 'unlock_all'})

    def test_accepts_a_decided_tree(self):
        self.assertEqual(errors(), [])

    def test_rejects_a_new_setting_with_no_decision(self):
        found = errors(options=OPTIONS | {'infinite_grenades'})
        self.assertEqual(len(found), 1)
        self.assertIn('infinite_grenades: a new setting with no line', found[0])

    def test_leaves_undecided_upstream_settings_alone(self):
        self.assertEqual(errors(options=OPTIONS | {'music_volume'}), [])

    def test_rejects_a_line_for_no_setting(self):
        self.assertIn('gone: in ra_fairplay_reviewed.txt, but not a setting', errors(REVIEWED+'active gone: x\n')[0])

    def test_rejects_a_pause_the_game_does_not_make(self):
        found = errors(REVIEWED.replace('active sprint fog', 'pauses fog: x\nactive sprint'))
        self.assertEqual(len(found), 1)
        self.assertIn('fog: pauses in', found[0])

    def test_rejects_a_pause_marked_active(self):
        found = errors(REVIEWED.replace('pauses allow_noclip', 'active allow_noclip'))
        self.assertEqual(len(found), 1)
        self.assertIn('allow_noclip: read by portRaGameFairInput', found[0])

    def test_rejects_a_reasonless_or_repeated_line(self):
        self.assertIn('not "pauses KEY', errors(REVIEWED+'active sprint\n')[0])
        self.assertIn('sprint: decided twice', errors(REVIEWED+'active sprint: again\n')[0])


if __name__ == '__main__':
    unittest.main()
