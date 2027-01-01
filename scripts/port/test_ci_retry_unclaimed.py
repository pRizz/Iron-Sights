#!/usr/bin/env python3
"""Checks for ci_retry_unclaimed.py's rules (FORK-139). No network: the job
records are the shapes GitHub's API gave for real runs."""
import sys
import re
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ci_retry_unclaimed as retry  # noqa: E402

NO_RUNNER = [{'annotation_level': 'failure',
              'message': 'The job was not acquired by Runner of type hosted even after multiple attempts'},
             {'annotation_level': 'notice',
              'message': 'Due to capacity constraints, jobs targeting macOS arm64 runners may experience longer queue times.'}]


def job(job_id, name, conclusion, steps=0, status='completed', runner=None):
    return {'id': job_id, 'name': name, 'status': status, 'conclusion': conclusion,
            'steps': [{'name': f'step {n}'} for n in range(steps)], 'runner_name': runner}


def run_jobs(mac):
    return [job(1, 'tests (gate)', 'success', 13), job(2, 'windows', 'success', 20), mac,
            job(9, 'publish', 'skipped')]


class Unclaimed(unittest.TestCase):
    def test_a_job_no_runner_took(self):
        self.assertTrue(retry.unclaimed(job(3, 'macos-arm64-tests', 'cancelled'), NO_RUNNER))
        self.assertTrue(retry.unclaimed(job(3, 'macos-arm64-tests', 'failure'), NO_RUNNER))

    def test_a_superseded_job_is_not_one(self):
        # cancelled while queued by a newer run's job: no step, and no such annotation
        self.assertFalse(retry.unclaimed(job(3, 'macos-arm64-tests', 'cancelled'), []))
        self.assertFalse(retry.unclaimed(job(3, 'macos-arm64-tests', 'cancelled'),
                                         [{'message': 'Canceling since a higher priority waiting request exists'}]))

    def test_a_job_that_ran_is_not_one(self):
        self.assertFalse(retry.unclaimed(job(3, 'macos-arm64-tests', 'failure', 36), NO_RUNNER))
        self.assertFalse(retry.unclaimed(job(3, 'macos-arm64-tests', 'success', 36), NO_RUNNER))
        self.assertFalse(retry.unclaimed(job(9, 'publish', 'skipped'), NO_RUNNER))
        self.assertFalse(retry.unclaimed(job(3, 'macos-arm64-tests', None, status='queued'), NO_RUNNER))

    def test_an_annotation_without_words(self):
        self.assertFalse(retry.unclaimed(job(3, 'macos-arm64-tests', 'cancelled'), [{'message': None}]))


class Decide(unittest.TestCase):
    def decide(self, jobs, notes=None, attempt=1, head='aaa', branch='aaa'):
        return retry.decide(jobs, {3: NO_RUNNER} if notes is None else notes, attempt, 3, head, branch)

    def test_reruns_the_run_only_runners_failed(self):
        action, why, names = self.decide(run_jobs(job(3, 'macos-arm64-tests', 'cancelled')))
        self.assertEqual((action, names), ('rerun', ['macos-arm64-tests']))
        self.assertIn('macos-arm64-tests', why)

    def test_a_green_run_and_a_superseded_one_are_left(self):
        self.assertEqual(self.decide(run_jobs(job(3, 'macos-arm64-tests', 'success', 36)))[0], 'skip')
        self.assertEqual(self.decide(run_jobs(job(3, 'macos-arm64-tests', 'cancelled')), notes={})[0], 'skip')

    def test_a_real_failure_beside_it_is_left_for_a_person(self):
        jobs = run_jobs(job(3, 'macos-arm64-tests', 'cancelled'))
        jobs[0] = job(1, 'tests (gate)', 'failure', 13)
        action, why, names = self.decide(jobs)
        self.assertEqual(action, 'skip')
        self.assertIn('tests (gate)', why)
        self.assertEqual(names, ['macos-arm64-tests'])

    def test_three_reruns_and_no_more(self):
        jobs = run_jobs(job(3, 'macos-arm64-tests', 'cancelled'))
        self.assertEqual(self.decide(jobs, attempt=3)[0], 'rerun')   # the third re-run makes attempt 4
        action, why, _ = self.decide(jobs, attempt=4)
        self.assertEqual(action, 'skip')
        self.assertIn('3 times', why)

    def test_an_older_run_is_never_rerun(self):
        jobs = run_jobs(job(3, 'macos-arm64-tests', 'cancelled'))
        action, why, _ = self.decide(jobs, head='aaa', branch='bbb')
        self.assertEqual(action, 'skip')
        self.assertIn('newer commit', why)
        # a branch this repository does not have (a fork's pull request) does not hold it back
        self.assertEqual(self.decide(jobs, head='aaa', branch=None)[0], 'rerun')


class Taken(unittest.TestCase):
    def test_sorts_the_named_jobs(self):
        jobs = [job(1, 'a', None, status='queued'), job(2, 'b', None, status='in_progress', runner='mac-1'),
                job(3, 'c', 'cancelled'), job(4, 'd', None, status='in_progress')]
        self.assertEqual(retry.taken(jobs, ['a', 'b', 'c']), (['b'], ['a'], ['c']))
        self.assertEqual(retry.taken(jobs, ['d']), (['d'], [], []))
        self.assertEqual(retry.taken(jobs, []), ([], [], []))

    def test_a_retried_run_publishes_the_tag_its_packages_name(self):
        """A re-run publishes packages the first attempt built, and the updater follows the tag in them."""
        text = (Path(__file__).parents[2] / '.github/workflows/windows-release.yml').read_text(encoding='utf-8')
        tags = re.findall(r'(?:MIDAS_RELEASE_TAG="?|tag=")(build-[^"\s]+)', text)
        self.assertEqual(tags, ['build-${GITHUB_RUN_NUMBER}.1-${GITHUB_SHA:0:12}'] * 6)
        self.assertNotIn('GITHUB_RUN_ATTEMPT', text)
        self.assertIn("info['release_url'].endswith('/releases/tag/'+os.environ['TAG'])", text)


if __name__ == '__main__':
    unittest.main()
