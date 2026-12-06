# FORK-022 — Versioned hand and weapon review gallery

**Status:** Implemented.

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
[hook](../.githooks/pre-commit), [gallery](../review/hand-gallery/index.html),
[capture driver](../port/src/joy_port.c), [fixed gun pose](../src/game/gunfire.c),
[stock arm control](../port/src/port_native_arms.c),
[rifle control](../port/src/ads_hands.c), [clock](../port/src/port_arm_mesh.c),
[backdrop](../port/fast3d/gfx_pc.cpp),
[CI](../.github/workflows/windows-release.yml).
**Validation:** Seven ROM-free gallery tests passed, covering coverage/index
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
