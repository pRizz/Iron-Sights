# FORK-022 — Hand and weapon review gallery

**Status:** Implemented as a before-and-after tool. Its commit gate and its
committed pictures were retired on 2026-12-20 (owner decision; "Retired as
a gate", below, has the reasons and what replaced them). Text below that
describes the fingerprint, the tiers, the hook, `verify` or the versioned
`review/hand-gallery` is the record of how the gate stood until then.

**Retired as a gate (2026-12-20).** The owner asked whether the gallery was
still worth what it cost, and on the answer retired the gate, removed the
committed pictures and had the two branches it kept off `main` merged.

- *What the record showed.* Of 290 commits on `main` that touched
  `review/hand-gallery` (2026-10-24 to 2026-12-19, about a quarter of
  `main`'s commits in that time), 13 changed a picture, the last on
  2026-12-04 (Pose Lab, FORK-113), all of them deliberate hand, arm, icon
  or gun-metal work. The other 277 only refreshed the manifest's
  fingerprint. Nothing in the inventory, the guides or the commit messages
  records an unintended change it caught. It was stale most often for
  `port/fast3d/`, which it cannot show: it draws three guns on a plain
  scene with the HUD off, so text, menus and HDR never appear. The ten
  renderer files changed for the Mac's and the Apple TV's HDR and text
  fixes (FORK-082, FORK-123, FORK-052) altered none of its 146 pictures.
- *What it cost.* A change to a strict-tier file made on a machine that
  could not reproduce the committed pictures waited on a branch for the
  owner's Windows laptop: `macos/strict` held 16 commits, `tvos/strict`
  among them, when the gate was retired, and each merge to keep such a
  branch current met conflicts.
- *One machine's pictures are not another's.* Rendered on the Mac
  (`build/mac/video/IronSights`, 13 s, repeat and second-pass checks
  passing, two runs identical), all 108 views and 38 icons differed by
  hash from the committed ones (NVIDIA RTX 3070, 32-bit exe): 0.26 to
  0.73 % of a view's pixels, 0.029 % of them by more than 2 steps of 255
  and about 5 pixels a view by more than 8; 0.19 to 7.7 % of an icon's,
  the rocket launcher's 196 pixels by more than 8 (unexplained). The Mac
  at the committed gallery's own commit and at the branch tip gave the
  same pictures, 0 of 146 changed, so the difference is the machine.
- *What replaced it.* `python scripts/port/hand_gallery.py review` builds
  a commit (default `HEAD`) in its own tree, renders the gallery from it
  and from the working tree on the machine in use, and writes the changed
  cells, each before beside after, to
  `build/hand-gallery/after/changes.html`. AGENTS.md ("Hand and arm
  picture review") asks for it on a change to the hand, arm, wardrobe or
  weapon icon code, or one meant to alter those pictures; the guide lists
  the files. It is a rule and not a hook: a hook has no ROM or build to
  render with. A change to `port/fast3d/` or another rendering file needs
  no gallery.
- *The tool now.* Commands `generate [--executable EXE] [--out DIR]`
  (default `build/hand-gallery/current`), `compare BEFORE AFTER
  [--expect-none]` (exact; refuses two galleries from different
  renderers; `--expect-none` exits 1 on a change), `review [--ref REF]
  [--expect-none] [--executable EXE]` and `install-hook` (no `--defer`).
  `pre-commit` is kept as a command that checks nothing and exits 0: this
  clone's worktrees share the main checkout's hook file through an
  absolute `core.hooksPath`, so the older hook there still called it, and
  the first commit of this change was refused until it was kept.
  The manifest is schema 3: recipe, renderer, ROM hash and image hashes,
  without `inputs_sha256` and `strict_inputs_sha256`; a schema 2 gallery
  is refused. The before build is `scripts/port/bench/stock.py --ref` on
  Windows (`build_win/bench-gallery-before`, at the game's own width) and,
  on a Mac or Linux, `git archive` of the commit into
  `build/hand-gallery/before-build`, configured with the generator, build
  type and `GE_` options read from the checkout's own `CMakeCache.txt`;
  a commit that does not build is reported with its log's path. The ROM is
  `GE_ROM` or `baserom.u.z64`. A Mac's default game is
  `build/mac/video/IronSights`, and its capture windows are hidden
  (`GE_WINDOW_HIDDEN=1`, `SDL_MAC_BACKGROUND_APP=1`), as Windows' already
  were; Linux's are still shown. Work folders are under the ignored
  `build/hand-gallery` and a finished run deletes its own.
- *Removed.* From `hand_gallery.py`: `source_fingerprint`, `input_path`,
  `STRICT_FILES`, `STRICT_PREFIXES`, `strict_path`, `blob_contents`,
  `freshness`, `defer_enabled`, `head_ref`, `is_main_ref`, the repository
  `verify`, `stale_but_intact`, `pre_commit` and the flags
  `--allow-pending`, `--index` and `--defer`. From
  `scripts/port/pe_machine.py`: `gallery_capture_build`, which refused a
  64-bit Windows exe because the committed pictures were the 32-bit
  build's. The gallery call at the end of `.githooks/pre-commit`; CI's
  `hand_gallery.py verify --allow-pending`
  (`.github/workflows/windows-release.yml`); `review/hand-gallery` (148
  files) and its `.gitignore` exception; the exception for those pictures
  in AGENTS.md and CONTRIBUTING.md, and the README's link to them. The
  local Git setting `midas.galleryDefer` is no longer read;
  `midas.galleryPython` still names the hooks' interpreter.
- *Superseded decisions.* "Gallery rule: two tiers" in
  `scripts/port/native_64bit_plan.md` and the strict-tier branch rules of
  `macos_plan.md`, `apple_tv_plan.md`, `macos.md` and
  `native_64bit_rules.md` each carry a dated note; milestone logs and
  earlier inventory text that mention the gate stay as history.
- *Checks.* `test_hand_gallery.py` was rewritten first: 23 tests (24
  with the kept `pre-commit` command's), 16 of
  them failing against the old tool, all passing against the new
  (`check_gallery`, `compare` with equal, changed, missing and
  other-renderer galleries, `--expect-none`'s exit codes, the destination
  and ROM rules, the hidden-window variables, the options read from a
  cache, and the kept matrix, PNG, BMP, repeat-capture and installer
  cases). `test_pe_machine.py`, `test_lp64_equiv_pictures.py` (which
  borrows the capture mode) and `test_pose_lab.py` pass. On the Mac,
  hidden: `review --ref HEAD --expect-none` on the tree with only this
  change reported `Changed cells: 0 of 146` in 37 s (the before build
  included); with a throwaway edit to the generated arm's back cap
  (`port_arm_mesh.c`, 1.08 to 1.40, reverted) it reported 18 of 146 and
  exited 1, naming the AK47's ADS and Hip-Fire Arms fork cells and the
  Klobb's ADS fork cells in the six wardrobes, with 18 before-and-after
  pairs on the changes page. `review --ref 2ff319a6~1`, the commit before
  the last picture change, did not build with this Mac's current Xcode
  (`hd_textures.cpp:252`, an ambiguous `to_string`), which the tool now
  reports with the log's path. *On the tree merged with `main`* (its
  three commits of 2026-12-20; conflicts only in the retired gallery
  files and `STRICT_FILES`): the Mac game and the Apple TV device game
  build, the ten Apple TV tests, the 63 Mac harnesses, the Mac platform
  check (16 cases, after its shader count was corrected,
  [FORK-123](FORK-123.md)) and the 64-bit gate (401 and 452 files, 0
  failed; 0 narrowings, 3 unprototyped calls, 24 casts, all allowed) pass,
  and `stock.py --ref HEAD` compiled and linked the 32-bit Windows game in
  the `goldeneye` container in 68 s with no warning in its log (a compile
  only: nothing on a Mac runs it). Not run: the tool on Windows or Linux
  since the rework, and the Windows laptop's clone after it pulls.

Added a local HTML review tool and generator absent from upstream. The matrix
has 108 views: PP7, AK47/KF7 and Klobb; regular, settled ADS and regular with
Hip-Fire Arms (FORK-075, added 2026-11-11; it raised the matrix from 72 views);
original and fork models; blue, boiler, jungle, snow, tuxedo and Connery
wardrobes. The 72 regular/ADS cases keep their original order and game
timeline and the 36 hip-arms cases follow (`joyPortHandGallery` case
arithmetic, `MODES` in the generator, mirrored in `test_hand_gallery.py`): the
shiny guns' level reflection drifts a few colour steps with game time, and an
interleaved order failed the repeat check on a PP7 cell. It includes all
38 native generated icons (weapons, the watch laser, the tank, the rifle butt and
wardrobe-specific chopping arms, grouped separately); the tank was added with
icon cache version 7 and the rifle butt with version 9.
Filters, enlarged inspection, stock/fork switching and pixel inspection support
reviews of hands, wrists, cuffs, watch, grip and sight alignment.

The stock control disables fork arm replacement and added rifle hands under the
same fixed fork camera/ADS pose. It is not an upstream ADS implementation or an
old executable. The environment-only `GE_HAND_GALLERY` audit fixes pose, wardrobe,
lighting and clock hands, with a neutral backdrop; normal gameplay is unaffected.
Pose Lab (FORK-113, 2026-12-03) shows its guns on this fixture, and for it the
fixed gun pose in `gunfire.c` now follows the ADS blend part way up; at the
blends the gallery captures, 0 and 1, it is as before (its regeneration
changed no image).
The generator rebuilds current sources, uses isolated settings and caches, then
requires exact repeated samples and a second independent full-matrix process pass
before publishing. Icon preparation retains its own repeated-pixel check.

*The gate, as it stood until 2026-12-20 (history from here to Sources).*
The input fingerprint also covers CMake presets, generated-header templates
under the source roots and the three always-linked asset C objects, including
the texture bank; Clang/WebGL work made those dependencies explicit. It still
excludes launcher documentation, local binaries and captures.
The manifest records recipe, normalized source-input fingerprint, ROM hash,
renderer identity and image/file hashes. Pixels are tested on the recorded
renderer; cross-GPU identity is not assumed. Output has no build timestamps or
absolute local paths. Python uses only its standard library.

The requested committed reference images are a narrow policy exception in
AGENTS.md/CONTRIBUTING.md and `.gitignore`. Only final HTML, manifest and PNGs in
`review/hand-gallery` qualify. ROMs, extracted models/textures, raw BMPs, binary
caches and copied executables remain excluded. Other audits remain local.

The opt-in installer configures this clone's `.githooks/pre-commit` and Python
interpreter without replacing a custom hook. Every commit verifies staged
references; unchanged input needs no ROM or render. Changed input regenerates
when necessary, then stops for review and explicit staging. Nothing is staged
automatically. Partially staged rendering inputs are rejected before capture.
The same hook also runs the Bright Builds starter checks (FORK-023).

Two-tier inputs (2026-11-15, owner decision; why and cost: "Gallery rule: two
tiers" in `scripts/port/native_64bit_plan.md`). The manifest is schema 2 and
records `strict_inputs_sha256` beside `inputs_sha256`. The strict tier is
`STRICT_FILES` plus `STRICT_PREFIXES` (`port/fast3d/`) in `hand_gallery.py`;
everything else the fingerprint covers is deferred. `freshness` reports
`fresh`, `pending` (only deferred inputs changed) or `stale` (a strict input
changed). A stale gallery fails `verify`, the hook and CI. A pending one fails
unless the clone sets the local Git setting `midas.galleryDefer` (hook, set by
`install-hook --defer`) or `verify --allow-pending` is used (CI's call in
`.github/workflows/windows-release.yml`, which logs the pending state). A clone
without the setting regenerates on any staleness and its error names the
setting when generation fails. New hand, arm or wardrobe files must be added
to `STRICT_FILES`. Tests: `scripts/port/test_hand_gallery.py`. Documented in
`scripts/port/hand_gallery.md` and AGENTS.md. The checked-in gallery was
regenerated under this rule on the owner's Windows laptop in 8d6760d
(2026-11-15; only `manifest.json` and `index.html` changed). Deferred-tier
changes left it pending from be840ef until the regeneration at the end of
LP64-001, the commit "Regenerate the review gallery and close LP64-001" (2026-11-15, the same
laptop, no image changed; FORK-089).

Branch exception for deferring clones (2026-11-16, owner decision; LP64-002
Task 2, the commit "Let a deferring clone commit strict-tier work on a branch"). As first built,
a clone with `midas.galleryDefer` set could not commit any strict-tier change,
so the Mac doing the 64-bit port had no way to prepare the strict-tier batch
its plan calls for. `pre_commit` then, when the staged gallery was stale for
strict inputs, the setting was on and `current_branch(root)` was neither `None`
(detached HEAD) nor `main` (that test was replaced; see the next paragraph),
verified the staged gallery with
`verify(..., allow_stale=True)` (every check but strict freshness: schema,
determinism flags, coverage, image hashes, HTML) and, if that passes, prints
`Hand gallery is STALE on branch <name>: strict inputs changed. Regenerate on a machine that can render before this reaches main.`
and lets the commit through. Every other case, including a
failing check there, behaves as before. The `verify` command line has no
`allow_stale` option, so CI and `main` still fail on a strict mismatch. It
added to `hand_gallery.py` `current_branch` (`git symbolic-ref --quiet --short
HEAD`; replaced by `head_ref` and `is_main_ref`, below), `verify`'s
`allow_stale` parameter and `stale_but_intact`. Six new tests in
`scripts/port/test_hand_gallery.py` cover a branch (passes and prints the
branch name), `main` and a detached HEAD (refused as before), a clone without
the setting on a branch (still tries to generate), a corrupted staged image on
a branch (refused), and the `verify` command on a branch (exits 1). Before the
change the branch test failed with the hook refusing the commit. The file's 28
tests pass. Documented in `scripts/port/hand_gallery.md`, AGENTS.md ("Render
review gallery") and "Gallery rule: two tiers" in
`scripts/port/native_64bit_plan.md`. The gallery was regenerated on the
owner's Windows laptop for this change, since `hand_gallery.py` is a
strict-tier input; `generate` reported 0 changed image cells, only
`manifest.json` (both fingerprints) and `index.html` changed, and `verify`
then reported it fresh.

How the branch test decides `main` (LP64-002 Task 11, the commit
"Fix the gallery hook's main test and regenerate for the strict-tier type fixes",
2026-11-16, the owner's Windows laptop). LP64-002's final review found that
comparing `git symbolic-ref --short HEAD` with `main` missed `main` twice: with
a tag named `main`, `--short` prints `heads/main`; and on a case-insensitive
volume (the Mac's), `git switch Main` attaches HEAD to `refs/heads/Main`, which
Git resolves to the `main` ref file, so a commit would advance `main` while the
hook saw the branch `Main` and let a strict-tier change through with a stale
gallery. `pre_commit` now reads the full ref with `head_ref(root)` (`git
symbolic-ref --quiet HEAD`; `None` on a detached HEAD) and treats the checkout
as `main` when `is_main_ref(ref)` holds: the ref, case-folded, equals
`refs/heads/main`. The short name (the ref without `refs/heads/`) is used only
in the printed message. A branch whose name merely contains `main`
(`feature/main`, `maintenance`) is an ordinary branch. When the branch
exception's own check fails, the hook now prints `Gallery check on this branch:
<cause>` (for example `Truncated PNG`) before falling back to its usual path,
so the cause is no longer hidden behind a generation error. Tests in
`scripts/port/test_hand_gallery.py`: on `main` beside a tag named `main`, and
with HEAD set to `refs/heads/Main` by `git symbolic-ref` (independent of the
filesystem), a deferring clone's strict-stale commit is refused; `feature/main`
and `maintenance` are allowed; the corrupted-image test asserts its cause. The
two refusal tests and the corrupted-image assertion failed before the fix (the
hook let both commits through, and printed no cause); the allowed-branches test
passed before and after, since the old comparison allowed those names too. The
file's 31 tests pass. The gallery was regenerated in the same commit, for the
strict-tier type fixes on `lp64/types-strict`; `generate` reported 0 changed
image cells, only `manifest.json` (both fingerprints) and `index.html`
changed, and `verify` then reported it fresh.

CI performs ROM-free gallery integrity/freshness and workflow tests. The README
links to the gallery and setup guide. This supplements the hand/arm contracts
and geometry/material regressions (FORK-004/FORK-017), not automatic visual approval.

**Sources:** [generator](../scripts/port/hand_gallery.py),
[template](../scripts/port/hand_gallery_template.html),
[guide](../scripts/port/hand_gallery.md), [tests](../scripts/port/test_hand_gallery.py),
[capture driver](../port/src/joy_port.c), [fixed gun pose](../src/game/gunfire.c),
[stock arm control](../port/src/port_native_arms.c),
[rifle control](../port/src/ads_hands.c), [clock](../port/src/port_arm_mesh.c),
[backdrop](../port/fast3d/gfx_pc.cpp),
[CI](../.github/workflows/windows-release.yml) (the tool's tests),
[before build](../scripts/port/bench/stock.py).
**Validation (as first built, with the gate):** Seven ROM-free gallery tests passed, covering coverage/index
mapping, BMP/PNG pixels and checksums, repeated-capture rejection, normalized
source fingerprints, staged freshness, partial staging and custom-hook safety.
Windows MinGW and Linux video builds, wardrobe and ADS regressions passed.
All 72 real views matched their successive samples and the independent process
pass exactly. All 35 native icons regenerated successfully, reproducing the
preceding version-6 cache byte-for-byte. The rendered PP7/AK47/Klobb stock/fork
contact sheet and all six wardrobe hand icons were visually reviewed.
Working-tree and staged integrity/freshness passed. The HTML parsed successfully
and Node.js syntax validation of the embedded gallery script passed.
The browser prototype slice extended fingerprint coverage for CMake presets,
header templates and always-linked asset objects; all eight gallery tests and
both full capture passes passed with zero changed image cells.

**Faster regeneration (2026-11-06).** At the owner's request, generation went
from 5 min 53 s to 38 s. Each case waits 120 fields to settle, and
`GE_FIXEDTICK` used to wait for each field in real time (`waitForNextFrame`
spun on the clock), so a pass took at least 144 s whatever the GPU could do;
two passes and the icon run ran one after another. Now `GE_FIXEDTICK` makes
`waitForNextFrame` count every frame as one field without waiting
(`src/game/frametiming.c`, port-only code under `#ifndef TARGET_N64`; an
upstream merge touching that function must keep this early return), the
capture passes run unpaced (`GE_NOSLEEP`, `maxfps=0`, the frame cap raised so
only the 600 s timeout bounds a stuck capture), and the icon run and both
passes run side by side as three processes, each in its own folder with its
own icon cache. The two passes stay independent processes compared pixel for
pixel, the repeated-sample check is unchanged, and the recipe is unchanged.
Nothing else set `GE_FIXEDTICK` then; since then the benchmark plans
(`scripts/port/bench/bench_plan.py`), `scripts/port/late_load_audit.py` and
`audit_buffers.py --mission-smoke --fixed-tick` (FORK-089, LP64-004 task 16)
set it too. Checks: two full regenerations in 38 s each
with zero changed image cells against the committed gallery (so pixel-identical
to the paced captures), `verify` and `test_hand_gallery.py` passed; the earlier
sequential baseline measured icons 30 s, pass 1 158 s and pass 2 164 s, and
turning off pacing alone left each pass at 158 s.

**Silent regeneration (2026-11-11).** At the owner's request, since the
unpaced capture played Runway's music and effects at many times speed through
the real sound device. `run_game` now gives every game process SDL's dummy
audio driver (`SDL_AUDIODRIVER=dummy`, which `audio_pc.c` opens as the first
driver and which plays nothing), and the fixture's settings set
`music_volume=0` and `sfx_volume=0` as a backstop. The recipe and captures are
otherwise unchanged. Checks: each process's log showed the device opened on
driver `dummy`; a regeneration against the existing executable took 31 s with
zero changed image cells, and `verify` passed.
Browser automation rejected the local file URL by policy, so interactive browser
validation was not completed; the gallery can be opened manually offline.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 8):** a capture's
frame cap (`GE_FRAMES`, which counts the pump's retraces, not the game's
frames) is 100,000,000 where it was 1,000,000
(`scripts/port/hand_gallery.py`). With upstream 1.1.0 merged the game
pumps about twice as many retraces while it loads: of a run's first
300,000, `main`'s Mac game reaches its play burst by 90,000 and the
branch's by 180,000. On an M4 Max, whose retraces outrun its frames most, a
capture reached the old cap at 84 of the 108 views and the gallery was
refused as incomplete. The cap only ends a capture that would never finish
(the timeout bounds a stuck one), and no picture depends on it. With it,
the gallery of the branch's Mac game beside `main`'s on the same Mac,
hidden: `Changed cells: 0 of 146`. The laptop's gallery was not rendered
again for this change.
