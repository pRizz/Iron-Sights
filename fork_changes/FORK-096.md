# FORK-096 — CI tests in three parallel legs

**Status:** on `main` (2026-11-28; owner decision the same day). The
`tests` job of `.github/workflows/windows-release.yml` is a matrix of three
legs, each on its own `ubuntu-24.04` runner with the same setup steps
(checkout, `ci_dependencies.py` prepare and install, the SDL MinGW archive),
`fail-fast: false`, and only its own step:

- `tests (harnesses)`: every `test_*.sh` / `test_*.py` line, the settings
  placement, casts and overlays checks, and `hand_gallery.py verify
  --allow-pending`, in the order they ran before.
- `tests (gate)`: the `gate`, `gate-video` and `gate-mingw` trees, then
  `lp64_diagnostics.py gate`, `narrowing --check`, `unprototyped --check`
  and `lp64_pointer_types.py check`.
- `tests (link)`: the 32-bit headless link check (`build/lp64/diag`), both
  LTO trees and `lp64_lto.py check`.

No command was dropped, changed or reworded; each still sits on its own
line of the workflow, so `test_harness_widths.sh` and
`test_lp64_overlays_check.py` find them. `publish` still `needs: tests`,
which waits for all three legs, so a failure in any leg still stops a
release. The inherited upstream baseline has no CI of this kind; this entry
changes only fork tooling.

**Why:** measured over ten successful `main` runs (46174065875 to
46191667144), a push took 6.5 to 13.5 minutes to a release (median 9.2;
two runs queued 3.4 and 7.0 minutes behind the previous push), and the one
`tests` job, 5.8 to 8.9 minutes, was the whole critical path: every other
job `publish` needs ended by about 2.4 minutes. Its single step took 330 s
on a fast runner (run 46191667144) and 499 s on a slow one (46188701592):
the harnesses 137 / 190 s, the diag build 18 / 32 s, the gate trees and
`gate` 53 / 89 s, `narrowing` 16 / 27 s, `unprototyped` 45 / 72 s, the two
LTO trees 56 / 84 s, after about 35 to 55 s of setup. The static passes
already use every core (`ThreadPoolExecutor` at `cpu_count`), so only more
runners shorten them; the repository is public, so the two extra runners
cost nothing.

**Considered and not done:** splitting the harnesses further (about half a
minute more, since the gate leg then sets the pace), ccache for the diag and
LTO trees and Docker layer caching for the Linux images (off the critical
path), merging the narrowing and unprototyped passes (changes how two
exact-match allowlist checks compile), and `cancel-in-progress` (could cancel
a publish). `web-pages.yml` (6 to 9 minutes a push) is untouched.
Cancelling was done on 2026-12-23 in another form ([FORK-139](FORK-139.md)):
each job has its own group, and `publish`, in one that is never cancelled,
cannot be cut short.

**Validation:** the workflow parses with the three legs and their `if:`
conditions; `test_harness_widths.sh`, `test_lp64_overlays_check.py`,
`test_hand_gallery.py` and the publish tests of `test_distribution.py`
pass locally. The first split (922fb45) ran the two legs into a missing
space: `-B build/lp64/gate` and `-B build/lp64/lto` had lost the space
before `-DCMAKE_BUILD_TYPE`, so run 46194487929's gate and link legs failed
and `publish` was skipped. The fix restores both, and a comparison of every
command line of the `tests` job's run steps (parsed with PyYAML) with the
workflow at d70dcc6 finds the same 124 lines, none added or lost. On that
first run the harnesses leg took 3.4 minutes (140 s step, about 60 s
setup). After the fix (67337f8, run 46195778788, every job passed and the
release was published) the run took **4.5 minutes from push to release**,
against 6.5 to 9.8 minutes for the unqueued runs before: `tests
(harnesses)` 3.6 minutes (175 s step, 36 s setup), `tests (gate)` 2.4
(109 s), `tests (link)` 2.4 (110 s), and `publish` started at 3.7 minutes.
The harnesses leg is now the critical path; the Windows and Sentry chain
ends at 2.4 minutes. One run, so the runner's speed (about 1.5 times
between runners) is not averaged out.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Task 10, 2026-12-29) the
test job builds SDL3 for Linux x86_64 itself, since Ubuntu 24.04 has no
`libsdl3-dev`: the 3.4.18 source archive by its SHA-256
(`SDL3_SRC_SHA256`), with X11, OpenGL and ALSA only, cached by that
checksum, and named to the 64-bit video gate and link trees by
`-DSDL3_LINUX_ROOT`. `scripts/port/ci_dependencies.py`'s `tests` profile
lists the X11, OpenGL, ALSA and udev headers that `libsdl2-dev` used to
bring. Two things are skipped on this branch alone, each with a comment
naming the stage that removes the condition: the Mac test job, whose trees
still name SDL2 (UPS-004), and `test_tvos_menu_rows.py`, whose rows are in
the carried menu files (UPS-007, whose
merge took the condition out again on 2026-12-31). Every command of the harness leg and
the link leg was first run in the branch's image: all pass but that test
and five commands that ask git about the checkout, which the image's git
cannot read from a linked worktree and which pass with the host's Python
(`test_fork_inventory.py`, `test_line_endings.py`, one case of
`test_distribution.py`, `lp64_casts.py check`, `lp64_overlays.py check`).
That run found the stale link-check list and the unreviewed soft-reset
site recorded in FORK-089, and `test_native_tool_launchers.py` still
expecting the Steam Deck launcher to say SDL2. CI itself is started by
hand on the branch (`gh workflow run windows-release.yml --ref
upstream-1.1.0`); a run there is in its own concurrency group and cannot
cancel `main`'s.
