#!/usr/bin/env python3
"""Re-run the jobs of a workflow run that no runner took (FORK-139).

GitHub gives a job up after 15 minutes when no hosted runner takes it: the job
ends "cancelled" with no step run, annotated "The job was not acquired by
Runner of type hosted even after multiple attempts". The macOS arm64 job of
the release workflow meets this when Apple runners are short, and the run then
publishes nothing until somebody re-runs it.

`.github/workflows/retry-unclaimed-jobs.yml` runs this when such a run ends.
It re-runs the run's failed jobs only when every job that did not pass ended
that way, the run is still its branch's newest (a re-run of an older run
would cancel the newer run's jobs, which share its concurrency groups), and
fewer than `--max-retries` re-runs have been made. It then waits to see
whether a runner takes the job this time, and goes round again if none does.

    ci_retry_unclaimed.py --repo owner/name --run 123 [--dry-run]

It talks to GitHub through `gh api`, with the token in GH_TOKEN.
"""
import argparse
import json
import subprocess
import sys
import time

NOT_ACQUIRED = 'was not acquired by Runner'
PASSED = ('success', 'skipped', 'neutral')


def unclaimed(job, annotations):
    """True for a finished job that no runner took: it did not pass, no step
    of it ran, and GitHub's own annotation says no runner acquired it. A job
    cancelled because a newer run superseded it has no such annotation."""
    if job.get('status') != 'completed' or job.get('conclusion') in PASSED:
        return False
    if job.get('steps'):
        return False
    return any(NOT_ACQUIRED in (note.get('message') or '') for note in annotations)


def decide(jobs, notes, attempt, max_retries, head_sha, branch_sha):
    """('rerun' or 'skip', why, the names of the jobs no runner took).

    jobs: the attempt's jobs. notes: each job's annotations, by job id.
    branch_sha: the head of the run's branch now, or None when unknown."""
    names = [job['name'] for job in jobs if unclaimed(job, notes.get(job['id'], []))]
    if not names:
        return 'skip', 'no job ended for want of a runner', names
    others = [job['name'] for job in jobs
              if job.get('status') == 'completed' and job.get('conclusion') not in PASSED and job['name'] not in names]
    if others:
        return 'skip', 'other jobs did not pass: ' + ', '.join(others), names
    if attempt > max_retries:
        return 'skip', f'already re-run {attempt - 1} times', names
    if branch_sha is not None and branch_sha != head_sha:
        return 'skip', 'a newer commit is on the branch; its run supersedes this one', names
    return 'rerun', 'no runner took: ' + ', '.join(names), names


def taken(jobs, names):
    """Of the named jobs, (those a runner has taken, those still waiting, those over)."""
    got, waiting, over = [], [], []
    for job in jobs:
        if job['name'] not in names:
            continue
        if job.get('status') == 'completed':
            over.append(job['name'])
        elif job.get('status') == 'in_progress' or job.get('runner_name') or job.get('steps'):
            got.append(job['name'])
        else:
            waiting.append(job['name'])
    return got, waiting, over


def api(path, method='GET', check=True):
    command = ['gh', 'api', path]
    if method != 'GET':
        command += ['--method', method]
    done = subprocess.run(command, capture_output=True, text=True, encoding='utf-8')
    if done.returncode != 0:
        if check:
            raise RuntimeError(f'gh api {path}: {done.stderr.strip()}')
        return None
    return json.loads(done.stdout) if done.stdout.strip() else {}


def attempt_jobs(repo, run_id, attempt):
    data = api(f'repos/{repo}/actions/runs/{run_id}/attempts/{attempt}/jobs?per_page=100')
    return data.get('jobs', [])


def job_notes(repo, jobs):
    """Annotations of the finished jobs that ran no step: the only ones that can be unclaimed."""
    notes = {}
    for job in jobs:
        if job.get('status') == 'completed' and job.get('conclusion') not in PASSED and not job.get('steps'):
            found = api(f'repos/{repo}/check-runs/{job["id"]}/annotations', check=False)
            if found is None:
                print(f'could not read the annotations of {job["name"]}; taking it as not unclaimed', file=sys.stderr)
            notes[job['id']] = found or []
    return notes


def branch_head(repo, branch):
    """The branch's head in this repository, or None when it has no such branch (a fork's pull request)."""
    if not branch:
        return None
    ref = api(f'repos/{repo}/git/ref/heads/{branch}', check=False)
    return (ref or {}).get('object', {}).get('sha')


def wait_for(repo, run_id, done, seconds, every):
    """Poll the run until done(run) is true; the run, or None when time ran out."""
    deadline = time.monotonic() + seconds
    while True:
        run = api(f'repos/{repo}/actions/runs/{run_id}')
        if done(run):
            return run
        if time.monotonic() >= deadline:
            return None
        time.sleep(every)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--repo', required=True, help='owner/name')
    parser.add_argument('--run', required=True, type=int, help='the workflow run')
    parser.add_argument('--max-retries', type=int, default=3)
    parser.add_argument('--dry-run', action='store_true', help='say what would be done and re-run nothing')
    parser.add_argument('--claim-minutes', type=int, default=20,
                        help='how long to wait for a runner to take a re-run job (GitHub gives up at 15)')
    args = parser.parse_args(argv)

    while True:
        run = api(f'repos/{args.repo}/actions/runs/{args.run}')
        if run.get('status') != 'completed':
            print(f'run {args.run} is {run.get("status")}; nothing to do until it ends')
            return 0
        attempt = run['run_attempt']
        jobs = attempt_jobs(args.repo, args.run, attempt)
        action, why, names = decide(jobs, job_notes(args.repo, jobs), attempt, args.max_retries, run['head_sha'],
                                    branch_head(args.repo, run.get('head_branch')))
        print(f'run {args.run} attempt {attempt}: {action}: {why}')
        if action != 'rerun':
            return 0
        if args.dry_run:
            print('dry run: nothing re-run')
            return 0
        api(f'repos/{args.repo}/actions/runs/{args.run}/rerun-failed-jobs', method='POST')
        if wait_for(args.repo, args.run, lambda r: r['run_attempt'] > attempt, 120, 5) is None:
            print('the re-run did not start within two minutes', file=sys.stderr)
            return 1
        deadline = time.monotonic() + args.claim_minutes * 60
        while True:
            got, waiting, over = taken(attempt_jobs(args.repo, args.run, attempt + 1), names)
            waiting += [name for name in names if name not in got + waiting + over]   # not listed yet
            if not waiting:
                break
            if time.monotonic() >= deadline:
                print(f'still waiting for a runner after {args.claim_minutes} minutes: {", ".join(waiting)}')
                return 0
            time.sleep(60)
        if got and not over:
            print(f'a runner took: {", ".join(got)}')
            return 0
        # some job ended already: with no runner again, or at once for another reason. Look once the run is over.
        if wait_for(args.repo, args.run, lambda r: r.get('status') == 'completed', 600, 30) is None:
            print('the run is still going; leaving it')
            return 0


if __name__ == '__main__':
    sys.exit(main())
