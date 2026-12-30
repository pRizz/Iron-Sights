# FORK-012 — Fork inventory maintenance rule

**Status:** Implemented.

Added this inventory and a repository-wide instruction to maintain it alongside
every addition, modification, removal or replacement. Backfilled the existing
fork work from Git history and the current implementation. Linked the inventory
from the README and contributor guide, and added a PR checklist item. Future
documentation and repository-rule changes update this entry or add a distinct
entry when appropriate. AGENTS.md also records the user's standing permission
to replace executables and purge obsolete builds and their matched suspend
images, with normal campaign/profile/settings data excluded (FORK-001).
The first-person arm rule and [rendering contracts](../scripts/port/arm_rendering.md)
record protected stock pistol data/rendering, independent rifle forearm shaping,
wrist/watch/material boundaries and the required synthetic/visual checks.
The versioned review gallery (FORK-022) is a narrow, user-authorized exception
to the generated-image exclusion: final reference HTML/PNG/manifest only,
without ROMs, extracted assets, caches or raw captures. Repository instructions
require fresh references alongside rendering changes and explicit image review.
Bright Builds adoption (FORK-023) preserves these rules and the former project
PR checklist while installing managed standards and extending the existing hook.
The Iron Sights settings rule (FORK-044) keeps fork settings on their own menu
pages, with a ROM-free check in the same hook.
At the owner's request (2026-11-27), AGENTS.md also asks that a job expected
to take more than a few minutes be announced with a rough duration and what the
estimate rests on (frame counts, an earlier run or recorded timings).
The What's new rule (FORK-116, 2026-12-05) adds a dated, player-facing line
to `WHATS_NEW.md` for each player-visible change, beside this inventory.

**One file an entry (2026-12-05, owner decision).** The inventory had been one
file, `FORK_CHANGES.md`: 2,841,403 bytes in 23,852 lines, 53% of it FORK-089.
GitHub's page would not display it, a session could read it only by line
offsets, 258 lines were over 1,000 characters (the longest 25,514, so one
search hit could return about 6,000 tokens), and every branch added its entry
at the same line of the same file. Now:

- `FORK_CHANGES.md` keeps the comparison baseline and, under `## Inventory`,
  one line an entry, newest first, each linking the entry's file. Each entry
  is `fork_changes/FORK-NNN.md` with `# FORK-NNN — Title` as its first line;
  its text is what its section held, with relative links given `../`.
- FORK-089, 1.5 MB, keeps its status, decisions, sources and validation in
  `FORK-089.md` and its milestone records on nine pages in
  `fork_changes/FORK-089/`, cut at the milestones' own paragraphs and listed
  in order in the entry. The text was not rewritten, so "above" and "below"
  in it can mean another page.
- Lines over 100 characters were wrapped at 78 in 53 entries. Only spaces
  became line ends; tables, headings and words that cannot be broken (a code
  span, a link's target) were left, which leaves 107 lines over 100, the
  longest 358, and table rows up to 1,657.
- [The tool](../scripts/port/fork_inventory.py) (standard library only)
  checks the lot when run bare: each entry's first line, the list against
  the entries' titles, that a page under `FORK-NNN/` is linked from its
  entry, no file over 350,000 bytes (GitHub's code search reads files under
  384 KB), no line over 400 characters or table row over 2,000, and that
  every relative link names a file, and no merge conflict's markers.
  `new "Title"` starts the next entry, `index` rewrites the list and
  `wrap FILE...` wraps long lines. The pre-commit hook and CI's tests step
  run the check, and CI its test. The split was made with the tool's own
  section reader, link rewriter and wrapper.
- Two branches that each add an entry conflict in the list, and `index`
  settles it, since it rewrites everything under the heading (it refuses
  while a conflict's markers stand above the heading). Git's `union` merge
  was tried for the file and dropped: merging a branch from before the
  split under it produced no conflict and a `FORK_CHANGES.md` holding the
  whole 2.8 MB of old text again, which nothing would have stopped before
  CI.
- A branch from before the split therefore conflicts in `FORK_CHANGES.md`
  when it meets `main`, and `adopt REF [BASE]` carries it over: it reads
  the old file at REF, the branch's own commit, and at BASE, by default
  where REF left the first of `MERGE_HEAD`, `HEAD`, `origin/main` and
  `main` that has the split, turns both into entry files as the split did,
  writes the entries only REF has, merges each entry REF changed into its
  present file with `git merge-file`, and rewrites the list. It refuses,
  writing nothing, an added entry whose number has a file, a changed entry
  kept on pages (FORK-089) or with no file, and a removed section; a
  conflict inside an entry is written with markers and reported.
  `WHATS_NEW.md` still merges by union: the branch's bullets arrive without
  links, some twice, and `whats_new.py tidy` settles both (FORK-116).
- `git blame` and `git log --follow` on an entry stop at the split; the
  earlier history is `FORK_CHANGES.md`'s.
- FORK-106 (Kill Markers) has its entry again. The FORK-107 commit
  (3b491211) had replaced FORK-106's heading with its own, so FORK-106's
  text sat under FORK-107 and the list had no FORK-106; the What's New check
  passed because it looked for the number anywhere in the file. The text
  was moved to `FORK-106.md` unchanged.
- AGENTS.md's bullets on the macOS trees and window, the Windows x64 trees,
  the ROM converters, the play harness, comparison builds, the equivalence
  runner, storage sizes, the reviewed overlays, the diagnostics gate and the
  asset classes moved word for word (4,185 words) to
  [the 64-bit rules](../scripts/port/native_64bit_rules.md), one section
  each. AGENTS.md keeps the three plans' bullets, a list of which section to
  read before which work, and the eight rules that bind any C, C++ or build
  change. With its inventory section rewritten for the files it went from
  58,988 to 36,285 bytes, which every session and subagent loads. The risk
  taken: a session doing 64-bit work reads those rules only if it follows
  the list.

**Sources:** [AGENTS.md](../AGENTS.md), [FORK_CHANGES.md](../FORK_CHANGES.md),
[the inventory tool](../scripts/port/fork_inventory.py),
[its test](../scripts/port/test_fork_inventory.py),
[the 64-bit rules](../scripts/port/native_64bit_rules.md),
[.gitattributes](../.gitattributes), [pre-commit](../.githooks/pre-commit),
[CI](../.github/workflows/windows-release.yml),
[CONTRIBUTING.md](../CONTRIBUTING.md), [README.md](../README.md),
[PR template](../.github/pull_request_template.md),
[arm rendering contracts](../scripts/port/arm_rendering.md).
**Verification:** Local Markdown paths and Git whitespace checks; no runtime
behavior changed by the inventory/rule addition.

**Validation of the split (2026-12-05, Windows; scratch scripts, since
deleted):** each of the 120 sections' files equalled its section character
for character once the heading level and the `../` of its links were put
back (2,838,373 characters). After wrapping, every file had the same words in
the same order as before it, and markdown-it 3.0.0 (CommonMark with tables)
rendered each to the same HTML apart from white space. FORK-089's entry and
nine pages, joined in the listed order with the added headings and list
taken out, equalled the wrapped entry line for line (20,867 lines).
FORK-106's words equal those its commit (d41971ef) wrote. The words taken
out of AGENTS.md equal the words of the rules guide's twelve sections, each
of which parses as one paragraph, and AGENTS.md's lines outside that block
were unchanged by the move. `python scripts/port/test_fork_inventory.py`
passes its 35 tests, six of them in scratch Git repositories (a merge each
way, a two-commit rebase, a change `main` also made, a taken number); with
the block-start guard or the code-span scan switched off, the wrap tests
for them fail. `python scripts/port/fork_inventory.py` passes on the
inventory. A trial on this repository, in sparse scratch worktrees on two
unreferenced commits (this change, and the commit before it with an entry
added the old way, a sentence changed inside FORK-121 and a changelog
bullet): merging the branch into the split, merging the split into the
branch and rebasing the branch each stopped with `FORK_CHANGES.md`
unmerged; `adopt` then wrote `FORK-122.md` with its link moved, put the
changed sentence into `FORK-121.md`, and left a 13,877-byte list starting
with FORK-122; the inventory check then named only links to files the
sparse trees lacked, and after `whats_new.py tidy` the changelog check
passed with the branch's bullet linked. The CI workflow is one of the
review gallery's deferred inputs, so its three changed lines made the
gallery stale: it was regenerated from this worktree's own build with 0
changed image cells (only `index.html` and `manifest.json` changed) and
`hand_gallery.py verify` passes. Not run: CI with the new lines, and a
carry-over of the three real branches open at the time.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Tasks 8 and 10):**
[the 64-bit rules](../scripts/port/native_64bit_rules.md) name SDL3 where
the macOS sections named SDL2: a development tree links the pinned SDL3
that `macos_build.py --sdl-only` builds under `build/mac/deps` and nothing
comes from Homebrew, `SDL3_MACOS_ROOT` is the prefix, and the package is
made from a release tree with that same library. The rules themselves are
unchanged.
