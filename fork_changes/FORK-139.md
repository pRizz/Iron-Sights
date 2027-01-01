# FORK-139 — CI: a newer push cancels the older run's jobs, and a job no runner took is retried

**Status:** on `main` since 2026-12-23 (`48c104c3`), at the owner's
request after a day of quick pushes. The cancelling was seen on `main`
with the two pushes that followed, and the retry met its first real
shortage the same evening (see Validation).

**Inherited behaviour:** upstream has no release workflow. The fork's
`Native builds and provenance` and `Browser build and Pages` workflows each
ran in one group for the whole run (`windows-<ref>`, `web-<ref>`) with
`cancel-in-progress: false`. A second push to `main` waited behind the run
in progress, and a third cancelled the waiting second, which then never
ran: three commits on 2026-12-21 ended that way. Separately, `publish`
needs the macOS job (MAC-006 Task 5, decision 4), and GitHub gives a job
up after 15 minutes when no hosted runner takes it ("The job was not
acquired by Runner of type hosted even after multiple attempts"). Of the
25 release runs before this change, 4 needed re-runs by hand for that, one
of them twice, and one (`1cd4fcad`) was never re-run and published nothing.

**Now:**

- **A newer push cancels the older run's jobs at once.** Neither workflow
  has a group for the whole run. Each build and test job has its own,
  `native-<ref>-<job>` (the `tests` legs by their part) or
  `web-build-<ref>`, with `cancel-in-progress: true`: the newer run's job
  cancels the older run's same job, running or waiting, and starts.
- **A release or deployment that has begun is finished.** `publish` is in
  `native-publish` and the Pages `deploy` in `web-deploy`, both with
  `cancel-in-progress: false`; a newer run's publish waits for it.
- **An older run whose jobs were cancelled publishes nothing** (`publish`
  needs them): its commits are in the newer run's release, whose notes
  already quote `WHATS_NEW.md` since the release before. In a burst only
  the last commit gets a release of its own. A commit's CI is the run that
  contains it, so a session watches the newest run.
- **A re-run enters the groups as the newest job**, so re-running a job of
  an older run cancels the same job of the run after it. Re-run only on
  the newest run.
- **A job no runner took is run again**
  (`.github/workflows/retry-unclaimed-jobs.yml`,
  `scripts/port/ci_retry_unclaimed.py`). When a release run ends red, the
  workflow re-runs its failed jobs if every job that did not pass ended
  with no step run and GitHub's "not acquired by Runner" annotation, the
  run's commit is still its branch's head, and fewer than three re-runs
  have been made. It then waits up to 20 minutes to see a runner take the
  job and goes round again if none does, all in one job, so it does not
  depend on being started again by its own re-run (GitHub's documentation
  does not say whether it would be). A job cancelled by a newer push has
  no such annotation and is left; so is a run with a real failure beside
  the unclaimed job. It can be started by hand for any run, as a dry run
  by default.
- **The macOS job's comment** said `publish` does not need it; it does,
  and the comment now says so.
- **Not changed:** what `publish` needs (the macOS plan's decision 4), the
  runner images, and `bright-builds-checks.yml`, a managed file.
  Documentation-only pushes still build and publish; skipping them was
  discussed with the owner and left for later.

**Timings, for estimates:** a release run with a macOS runner free is 17
to 22 minutes: the macOS job about 16, every other job under 5 (the run of
`0460bc5f`: tests 2.4 to 4.9, the two Linux builds 1.7 and 1.9, the two
Windows builds 1.0 and 1.2, publish 0.8). The 30 to 60 minute runs were
waits for a macOS runner and re-runs.

**Sources:** `.github/workflows/windows-release.yml`,
`.github/workflows/web-pages.yml`,
`.github/workflows/retry-unclaimed-jobs.yml`,
`scripts/port/ci_retry_unclaimed.py`,
`scripts/port/test_ci_retry_unclaimed.py`, `AGENTS.md`.

**Validation:**

- `python scripts/port/test_ci_retry_unclaimed.py` passes (10 cases: a job
  no runner took, a superseded job, a job that ran, a real failure beside
  it, three re-runs and no more, an older run, a fork's branch, and the
  sorting of taken, waiting and ended jobs); the release workflow's
  harness leg runs it.
- The script, as a dry run with the owner's `gh` login: the run of
  `22c3d411` (green on its third attempt) gives "no job ended for want of
  a runner"; the run of `1cd4fcad` (its macOS job cancelled with no step)
  is recognised and left because a newer commit is on the branch.
- The three workflows parse as YAML, and each job has the group named
  above. No workflow linter was run.
- GitHub concluded both attempts of `22c3d411`'s run that no macOS
  runner took as "failure", the job itself as "cancelled": the retry
  workflow starts on a run that ended "failure".
- **Cancelling, on `main`:** `48c104c3` was pushed, and `f885ee3e`
  about four minutes later, while the first run's harness leg was running
  and its macOS job waited for a runner. Within 45 seconds both were
  cancelled, the first run's `publish` was skipped and the run ended
  "cancelled"; its browser build was cancelled and its deploy skipped;
  the second push's runs started at once. The nine jobs of the first run
  that had finished were left as they were.
- **The retry workflow, on `main`:** the cancelled run's end started it,
  and it was skipped, as a run that ended "cancelled" is. Started by hand
  as a dry run on the run of `1cd4fcad`, it read that run's jobs and
  annotations with the workflow's own token and answered "a newer commit
  is on the branch", which it gives only after finding the unclaimed job.
- **The retry's first real use (2026-12-23, the run of `d1bb7805`):** no
  macOS runner took the job, and GitHub gave it up after 15 minutes
  (21:17 to 21:32 UTC), every other job having passed. The retry workflow
  started 4 seconds after the run ended red and re-ran the job with the
  workflow's own token, which settles that `actions: write` is enough.
  The second attempt went the same way (to 21:47) and was re-run again.
  A run's end after a re-run does start the workflow once more; that
  start waited behind the first in their group, as intended. The third
  attempt was still waiting for a runner when the next push superseded
  the run, so this use did not end in a release of its own.

**Since upstream 1.1.0 (FORK-148, UPS-004 Task 8):** the macOS job
of `windows-release.yml` runs on the branch again; UPS-003 had kept it off
there while the Mac and Apple TV trees still named SDL2. It installs `bash`,
`ninja` and `pkgconf` from Homebrew and no SDL. A new step, "Build the
pinned SDL3", runs `macos_build.py --sdl-only --work build/mac/deps` after
the headless tree and before the tvOS step, whose configure tests
(`test_tvos_cmake.py`) make two macOS video trees; the cache of SDL's
archive and the Sentry SDK's checkout is restored before that step, where
it had been restored before the release tree. The first run on the branch
(at `a88a2ad7`) had the step after the tvOS one and failed in those two
cases for want of the library. The video tree's configure line names no SDL prefix,
since `CMakeLists.txt` looks in `build/mac/deps/sdl`. The two tvOS SDL
caches' keys hash `scripts/port/tvos/sdl3-menu.patch` where they hashed
SDL2's patch. `main` has these workflows since the landing (FORK-150).

**One release tag at every attempt (2027-01-01).** The tag held the run's
attempt number. When the retry workflow re-ran the macOS job alone,
`publish` named the release after the later attempt, while the Windows and
Linux packages, built at the first, named the first attempt's tag in
`build-info.json`. The game's updater follows that name (FORK-095), so on
Windows and Linux it asked for files that were not there and logged a 404;
nothing was changed in the install. Releases 922.2 and 928.3 had it; the
second was found by `update_cycle.py`, 0 of 16 cases, while the Mac's two
passed, its package being of the publishing attempt. The tag is
`build-RUN.1-COMMIT` in every job now. `publish` checks that all five
`build-info.json` files name it and stops if one does not; where the run has
published already it stops without an error, and a draft left half-made is
made again. `test_ci_retry_unclaimed.py` holds the six places together. A release
from before the fix stays as it is: its players update to the next one.
