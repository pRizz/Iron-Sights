# FORK-116 — What's New: a dated list of player-visible changes

**Status:** implemented on 2026-12-05 at the owner's request; the owner said
to push it to `main` the same day, together with FORK-117. The owner asked for a
changelog kept by a repository rule, with concise bullets grouped by date,
and chose a hand-written file over lines generated from commit trailers.

**Why:** nothing in the repository said what changed on a given day.
`CHANGELOG.md` is upstream's and ends at 1.0.2b; this inventory is ordered by
feature and is too long to skim; CI publishes a build on every push to `main`
with notes that do not say what changed, which is why the updater's What's
New button was removed (FORK-095).

**Behaviour:**

- [WHATS_NEW.md](../WHATS_NEW.md) has a `## YYYY-MM-DD` heading for each day
  something player-visible changed, newest first, with one-line bullets
  under it. The file's opening line and the rule say "player-visible
  changes" (the owner's wording, 2026-12-05; they had said "changes a player
  can notice"). A bullet starts with Added, Changed, Fixed or Removed and ends
  with its inventory entries in brackets, each a link to the entry's file
  since 2026-12-05 (`([FORK-114](fork_changes/FORK-114.md))`; see the last
  bullet). Upstream's `CHANGELOG.md` is left as upstream wrote it, so a later
  upstream merge does not conflict.
- The rule is the What's new section of [AGENTS.md](../AGENTS.md#whats-new):
  which changes get a line, how a line is written, and that a commit changing
  files under `src/`, `port/`, `include/`, `web/src/`, `web/public/` or
  `web/index.html` without a new line ends its message with `Changelog:
  none`. `CONTRIBUTING.md`, the README and the PR checklist link the file.
- `scripts/port/whats_new.py` (standard library only) checks the file: the
  headings' form and order, no date twice, none more than a day ahead of the
  machine's date, each bullet's first word, its length (240 characters at
  most), its bracketed `FORK-NNN` references, each of which must have its
  file in `fork_changes/` (until 2026-12-05, appear anywhere in the
  inventory's one file), and no bullet twice. `add "TEXT" [DATE]` puts a bullet under
  today's date or the one given; `tidy` joins a date that appears twice and
  sorts the dates; `commit-msg FILE` is the hook's check.
- `.githooks/pre-commit` runs the check, and the new `.githooks/commit-msg`
  refuses a commit that stages a game file without a new bullet or the
  `Changelog: none` line. A merge commit is passed. Both hook lines do
  nothing in a checkout that has no `scripts/port/whats_new.py`, because one
  clone's hooks can serve worktrees on older branches. CI's tests step runs
  `test_whats_new.py` and the check; it does not read commit messages, so a
  clone without the hooks can still commit a game change with no line.
- `.gitattributes` gives the file Git's `union` merge, so two branches' new
  lines are both kept instead of conflicting.
- The lines for 2026-10-21 to 2026-12-05 (137 bullets under 33 dates) were
  written on 2026-12-05 from the 752 commit subjects since the baseline, with
  each line's entry taken from this inventory. They use each setting's name
  at the time. Pose Lab, the benchmarks, the 64-bit and macOS work before a
  shipped package, and other tooling have no line.

- Release notes (owner's request, 2026-12-05): each release CI publishes
  now starts with "What's new in this build", the bullets `WHATS_NEW.md` has
  at the released commit and did not have at the release before, under their
  dates, then a link to the whole file, then the download text as before
  under "Download and install". A build with no new bullet says that it
  changes nothing a player would notice. `whats_new.py since REF` prints the
  section; where REF has no `WHATS_NEW.md` (the first release after this
  landed) it lists the bullets dated after REF's day. The `publish` job
  checks the repository out into `source` with its history and takes the
  release before from `gh release list`: the newest published release whose
  tag ends with another commit, so a re-run of one commit is still compared
  with the release before it. If there is none, or the lookup or the tool
  fails, the notes carry the heading and the link alone and the release is
  still published.
- Linked entries (owner's request, 2026-12-05, with the inventory's split
  into files, FORK-012): the file keeps each entry in a bullet's closing
  brackets as a relative link to `fork_changes/FORK-NNN.md`, which GitHub's
  page of the file follows. `add` takes a bullet with bare `(FORK-NNN)` and
  writes the links; `tidy` writes them for a bullet typed by hand or merged
  from a branch without them, and the check names `tidy` for such a bullet.
  A link must name its own entry's file. Everything else reads a bullet
  without its links: the length limit, the repeated-bullet check, `since`'s
  comparison with the older file and the list the game compiles in, so
  linking made no line new for a release or a player. `since REF URL` (the
  workflow passes the address of the released commit's files) prints each
  entry as a link under that address, because a release page cannot follow
  a relative link; without URL it prints bare names as before.

**Not done:** the updater's What's New button (FORK-095) is not restored.
The in-game notice the owner asked for is FORK-117, which also makes a
bullet's text something the game draws: bullets are printable ASCII, and
the check refuses any other character.

**Sources:** [WHATS_NEW.md](../WHATS_NEW.md),
[the tool](../scripts/port/whats_new.py), [its test](../scripts/port/test_whats_new.py),
[pre-commit](../.githooks/pre-commit), [commit-msg](../.githooks/commit-msg),
[.gitattributes](../.gitattributes), [AGENTS.md](../AGENTS.md),
[CONTRIBUTING.md](../CONTRIBUTING.md), [README.md](../README.md),
[PR checklist](../scripts/port/project_pr_checklist.md),
[CI](../.github/workflows/windows-release.yml).

**Validation (2026-12-05, Windows):** `python scripts/port/test_whats_new.py`
passes its 15 tests and `python scripts/port/whats_new.py` passes on the
file. `sh .githooks/commit-msg` was run by hand against staged changes: it
passed a documentation-only stage, refused a staged `src/game/front.c`
change, and passed the same stage with `Changelog: none` in the message and
with a staged bullet. In a scratch repository holding the file, the tool and
`.gitattributes`, two branches that each opened the same new date merged
without a conflict into one section holding both bullets, as did two
branches extending one date and a rebase, and the check passed on each
result. The CI workflow is one of the review gallery's deferred inputs, so
its two new lines made the gallery stale: it was regenerated from this
worktree's own build (0 changed image cells; only `index.html` and
`manifest.json` changed) and `hand_gallery.py verify` passes. The new hook
lines did not run from this worktree's own commit, since this clone's
`core.hooksPath` names the main checkout's `.githooks`, and the CI step has
not run. For the release notes: `test_whats_new.py` passes its 18 tests,
three of them `since`'s; `whats_new.py since` printed the FORK-114 line
against the commit of the newest published release
(`build-521.1-6b9f79333b22`, found with the workflow's own `gh release list`
line run by hand), printed the nothing-to-notice sentence against `HEAD`, and
exited 1 on an unknown commit and on an empty one; the workflow file parses
as YAML and `test_distribution.py`'s two publish-job tests pass (of its 38
tests one, the Linux library bundling test, fails on this Windows host, in
code this change does not touch); the gallery was regenerated again
for the workflow's change, with 0 changed image cells. The `publish` job
itself has not run with these lines, so the notes of a real release are
unproven until CI publishes one.

**Validation of the linked entries (2026-12-05, Windows):** `whats_new.py
tidy` linked the 149 entry names of the file's 143 bullets, and taking the
links out again gives the file as it was, byte for byte. `whats_new.py
embed` writes the same bytes as before the change, so the game's list and
each line's identity are unchanged; `since HEAD~8` printed the same notes as
the tool before the change, and `since HEAD`, which compares the linked file
with the committed one without links, printed the nothing-to-notice
sentence. `since HEAD~3 URL` printed each entry as a link under the URL.
`python scripts/port/test_whats_new.py` passes its 29 tests and the check
passes on the file. The check's lookup in `fork_changes/` found that
FORK-106's line named an entry the inventory no longer had (FORK-012 has
how it was lost and restored). The `publish` job has not run with the URL
argument, so a release's linked notes are unproven until CI publishes one;
if the tool fails there the notes fall back to the heading and the link, as
before.
