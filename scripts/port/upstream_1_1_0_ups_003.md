# UPS-003: Core at 64 bits

The fourth milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148): the
fork's 64-bit design under upstream's Core commit, `9b25caee`, on the
`upstream-1.1.0` branch, for Windows x64 and Linux. It follows
[UPS-002](upstream_1_1_0_ups_002.md), which left the branch building only
the 32-bit Windows game. UPS-004 restores the Mac, Apple TV and the
browser; until then those do not build on the branch.

**Status:** accepted by the owner on 2026-12-28 with its recommendations
("Do step 12, then stop: UPS-003 Tasks 1 to 3 ... once its plan is
accepted"). Tasks 1 to 3 of its twelve are done on the branch, at
`fc72789d`, the same day ([What was done](#what-was-done)). Nothing has
been linked or run at 64 bits yet, and CI was not started on the branch.

**What the measuring found** ([What was measured](#what-was-measured)): at
64 bits the branch is neither design. The merge took upstream's text
wherever both sides had changed a line, so display-list words are
upstream's 32 bits at every width, upstream's test for a pointer in its
pinned window wins over the fork's, and each asset class has the fork's
converter and upstream's widening both switched on. 60 of 517 files do not
compile. None of that touches the 32-bit game.

## What the stage does

- **Makes the fork's 64-bit design whole again** on upstream's files:
  pointers of 8 bytes, display-list commands of 16, a host pointer told by
  its upper 32 bits, memory anywhere above 4 GB, and one converter for each
  class of ROM data (the [64-bit plan](native_64bit_plan.md), whose
  decisions are not reopened).
- **Switches upstream's 64-bit layer off** in the fork's builds: the pinned
  window, the 32-bit display-list words and the widening of records
  ([decision 1](#decisions)).
- **Leaves the 32-bit program as upstream wrote it.** A fork form goes
  inside `#if IS_64_BIT` and upstream's line stays unedited in the other
  branch, as [the 64-bit rules](native_64bit_rules.md) have it. Each task
  compares the 32-bit Windows game's loaded code and data before and after.
- **Moves the Linux builds and the Windows x64 build to SDL3,** with their
  images, build tools, packagers and the branch's copy of the workflow.
- **Brings the 64-bit checks back to passing:** the diagnostics gate, the
  cast, overlay and pointer-type checks, the harnesses' 64-bit halves, the
  converter oracle, the mission smoke, the play sets and the equivalence
  runner.

It does not take upstream's next commit, build anything for the Mac, Apple
TV or the browser, or publish a package.

## What was measured

On 2026-12-28, with the branch at `ca1d565e`, in the `goldeneye` container
on the Windows laptop.

**The compile gate** (`lp64_diagnostics.py gate`, which compiles every file
without linking and shows each failing file's first error):

| Tree | Files | Fail |
|---|---|---|
| Headless Linux x86_64 (`build/lp64/gate`) | 446 | 60 |
| MinGW x64 with video, against the SDL3 package in the worktree | 517 | 60 |

The same 60 files fail in both. 39 of them stop at one assertion in
`src/game/objecthandler.h`: the fork's 64-bit slot holds a whole `Model`,
and upstream asserts that a slot is the part of a `Model` before its
animation. With that line set aside for the measurement, 38 files fail:

| Files | First error |
|---|---|
| 8 | The monitor scripts are `u32` in upstream's `port/include/game_internal.h` and `uintptr_t` in the fork's `chrai.h` |
| 9 | A menu or text function or variable that upstream types as a 32-bit integer and the fork as a pointer (`frontPrintText`, `display_aligned_white_text_to_screen`, the menu's video buffer): the types of the ledger's five parked `front.c` rows |
| 10 | A pointer turned into a 32-bit integer or back in code upstream changed (`bondview2.c`, `bondview_r.c`, `gunfire.c`, `image.c`, `language.c`, `lightfixture.c`, `objecthandler_2.c`, `title.c`, `music.c`, `bg.c`) |
| 3 | The model records: the fork's `bondview.h` unions are gone (`bondhead.c`, `model.c`), and upstream's converter reads `Vertex.LinkedTo`, which the fork replaced (`romfile_model.c`) |
| 3 | The font glyph's picture pointer is upstream's `u32` (`port_text_extra.c`, `romconv_font.c`, and an assertion in `segments.c`) |
| 3 | The animation tables are upstream's `s32` (`initanitable.c`, `initweaponanigroups.c`, and an assertion in `romconv_anim.c`) |
| 1 | `pcsched.c` defines both designs' failure function |
| 1 | `port_profiles.c` calls a function of upstream's input code that has no prototype there |

A file shows only its first error, so these are a floor.

**What the gate cannot see.** Display-list commands are 8 bytes at every
width on the branch (`Gwords` is two `uint32_t` in `include/PR/gbi.h`), and
`GBI_PTRWORD`, used 30 times in that header, cuts a pointer to 32 bits. It
compiles. On `main` the words are `uintptr_t` and a command is 16 bytes at
64 bits. `lp64_casts.py check` does flag the macro.

**The other checks, on the host:**

- `lp64_casts.py check` fails: 66 truncating casts over the allowlist in 20
  files, and one allowlist line names the removed `audio_stubs.c`.
- `lp64_overlays.py check --no-defects` fails: 181 unreviewed sites and 89
  stale lines. Most unreviewed: `audio_bnkf.c` 20, `bg.c` 19,
  `harness_setup.c` 13, `crash_handlers.c` 11.

**Where the two designs sit side by side:**

- Upstream tests the width with `UINTPTR_MAX` at 13 places in 8 files
  (`port_hostptr.h`, `port_widen.h`, `audio_bnkf.c`, `pcsched.c`,
  `port_textures.c`, `romdata.c`, `romfile_bg.c`, `romfile_stan.c`). In
  `port_hostptr.h` its test comes first, so at 64 bits a host pointer is
  "inside `[0x10000000, 0x80000000)`" and the fork's "any of the upper 32
  bits" is never reached; the fork's start-up check then stops a game whose
  memory is below 4 GB. The two cannot both hold.
- Upstream's widening layer is on the branch: `port/src/romfile_widen.c`
  (276 lines), `port/include/port_widen.h` (57), `port/generated/layout64.h`
  (131) and `scripts/port/gen_layout64.py`. Thirteen files use its names.
- The fork's 24 converters (`port/src/romconv_*.c`, 6,498 lines) are on the
  branch too, and `romfile_bg.c`, `romfile_model.c`, `romfile_stan.c`,
  `romfile_setup.c` and `objecthandler_2.c` call both, so a model would be
  converted twice.
- [The lists page](upstream_1_1_0_ups_002_lists.md) names 27 such places
  from the Core merge, and later notes add the renderer's three changes
  that assume wide words, the crash handler's two stack walks, the
  comparison build's digest wrapper and sound lock, and `strpbrk` without a
  declaration in `port_textures.c`.
- The put-back ledger has 35 rows parked for this stage: 28 in the crash
  handler's Win64 lines, 5 in `front.c`, 2 in `objecthandler_2.c`.

**SDL3 for these builds:**

- The worktree's SDL3 MinGW package has both widths, so the Windows x64
  tree configures with nothing downloaded.
- The `goldeneye` image on the laptop has SDL2 for Linux and no SDL3. The
  branch's root `Dockerfile` is upstream's: it builds SDL3 for Linux x86_64
  from source and has dropped the 32-bit Linux SDL, which the fork's 32-bit
  video reference (`lp64-i686-video.Dockerfile`) is built on.
- `linux_build.py` pins SDL 2.30.11 for the two Linux packages (i686 and
  x86_64), and the release workflow names SDL2 on 38 lines.
- Every checkout on the laptop builds in the one `goldeneye` image, so
  rebuilding it from the branch's `Dockerfile` would take SDL2 away from
  `main`'s builds ([decision 5](#decisions)).

**Harnesses that wait for this stage:** `test_abi_probe.sh`,
`test_gfx_digest.sh`, `test_romconv.sh`, and the 64-bit halves of
`test_buffers.sh`, `test_dyn.sh`, `test_ads.sh`, `test_lp64_address.sh`,
`test_lp64_compare.sh` and `test_lp64_typed_reads.sh`.

**Not measured.** Nothing was linked or run at 64 bits, so what the game
does there is unknown. The errors behind each file's first. The 32-bit
Linux build. Upstream's soft reset (`port/src/softreset.c`, with its
post-link tool), its crash handler and its sound thread were not read for
what they need at 64 bits without pinned memory. `main` is 17 commits ahead
of the branch (the updater's work and this record).

## Decisions

1 to 6 are the owner's, and the owner accepted each as recommended on
2026-12-28. The rest are the builder's, written down so that the owner
can change one.

1. **Upstream's 64-bit layer on the branch.** The merge plan says it is not
   taken. Two ways to not take it:
   - **Keep its files and lines as upstream wrote them, switched off
     (recommended).** One fork switch, 0 in every build of the fork, takes
     the place of upstream's 13 width tests; its widening files stay,
     unbuilt. Upstream's six later commits change this layer, and with its
     text in place they merge cleanly and each stage's diff shows what
     upstream fixed in it, which is the list of fixes the fork's converters
     may need too. The price is about 500 lines, and the guarded branches,
     that no build of the fork compiles.
   - **Delete them.** The tree holds one design. Every later stage then
     meets a conflict wherever upstream changed a deleted line, and its fix
     has to be found in the conflict.

   Whether the layer is deleted for good is asked again at the landing.
2. **What this stage builds.** Windows x64, Linux x86_64 and 32-bit Linux,
   with their packages built and checked and none published. The aarch64
   development container moves to UPS-004 (recommended): it runs natively
   only on the Mac, and that stage is the Mac's.
3. **The respawn walk at 32 bits** (left open by UPS-002). Upstream 1.1.0
   steps past the watch and credits records by their own size at 32 bits;
   the owner's decision of 2026-11-20 had kept the console's fixed step
   there and the true sizes only at 64 bits. Recommended: upstream's stays,
   as the merge plan has the 32-bit builds take upstream's code as written;
   both widths then walk alike, and the comment in `bondview2.c`, FORK-089's
   record and `test_lp64_typed_respawn.c` are brought up to date. Not
   checked: whether any mission's records make the two walks differ.
4. **The comparison build's picture digest.** Its wrapper lacks upstream's
   five new renderer entries and the `mip` argument, so what goes through
   them is not compared. Recommended: add them. Every digest then changes,
   so one from before this stage no longer compares with one after, and
   the picture lines of `lp64_equiv_expected.txt` are judged again.
5. **The branch's build image.** Recommended: the branch's tools build and
   use an image under a name of its own until the landing, so `main`'s
   builds on the laptop keep the image they have. It costs about 3 GB of
   disk beside the present image.
6. **Where the owner plays.** The Windows x64 game from a folder of its
   own, `build_win64\upstream-1.1.0-play` in the main checkout, with a copy
   of the owner's saves and settings, as the 32-bit one is played
   (UPS-002's decision 2). Recommended for Linux: it is checked in the
   containers and by its package check, and a sitting on the Steam Deck is
   the owner's choice and does not hold the stage.
7. **Downloads, asked before each.** The SDL3 3.4.18 source archive
   (15.7 MB, the SHA-256 the merge plan records) for the Linux images and
   for `linux_build.py`, and the Ubuntu packages an image build fetches.
   Nothing else is expected.
8. **Order of the work.** The address model and the display-list words
   first, since every other fix is judged against them; then the types the
   gate names; then one converter per asset class; then the checks; then
   linking and running.
9. **Types that serve both widths.** Where the fork's pointer type has
   upstream's 32-bit layout at 32 bits and the 32-bit game's code comes out
   the same, the one type is used at both widths; otherwise the fork's
   form goes under `#if IS_64_BIT`. Fewest changed lines in upstream's
   files decides between two that work.
10. **The crash handler at Win64.** Upstream's stack walk and address
    types, with Sentry on top, as at 32 bits (UPS-002's decision 3). The 28
    parked rows are settled one by one: back where upstream's lacks what
    the row did, not needed where upstream's does the same.
11. **CI for the branch.** The branch's copy of the release workflow builds
    Windows x64 and Linux with SDL3, so the gate and the harness jobs can
    be started by hand on the branch. Packaging and publishing stay skipped
    off `main`. `main`'s workflow is not touched before the landing.
12. **The inventory** is updated on the branch with each change, in
    FORK-148 and the entries the change touches (FORK-089 and FORK-094
    above all), and the record of the stage is kept on `main`, as in
    UPS-002. No `WHATS_NEW.md` line is written before the landing.

## Tasks

1. **Ready the branch.** Merge `main`. Build the branch's image under its
   own name with SDL3 for Linux at both widths (decisions 5 and 7), and the
   32-bit video reference image on it. Configure the three gate trees.
   Build the 32-bit Windows game as the reference for the comparisons.
2. **The address model.** The switch of decision 1; the fork's host-pointer
   test at 64 bits in `port_hostptr.h`; no pinning in `pcsched.c` and
   `romdata.c` there; the start-up check that memory is above 4 GB kept.
3. **Display-list words.** `Gwords` as wide as a pointer at 64 bits and
   `GBI_PTRWORD` the identity there; the renderer's three parked changes;
   upstream's paths that run a ROM display list in place, and its widened
   copies of model lists, off at 64 bits in favour of the fork's converter.
4. **The types the gate names.** The assertion in `objecthandler.h`, the
   monitor scripts, the menu and text functions (the 5 parked `front.c`
   rows), the font glyph pointer, the animation tables, the `bondview.h`
   model storage, `Vertex.LinkOffset`, and the casts in upstream's changed
   code; then whatever is behind each first error. The lists page's 27
   places are each closed or carried forward by name.
5. **One converter per asset class.** At 64 bits the fork's converter is
   called and upstream's widening is not, for rooms, models, tiles, setups,
   animations, fonts, text, and the music bank and sequence table, whose
   64-bit branch went with the file upstream removed. The inline pictures
   of the three menu models are checked at 64 bits, where today's fix kept
   upstream's repair. The converter oracle builds against upstream's 32-bit
   loaders and passes for every file of each class.
6. **The checks.** The gate, `narrowing --check`, `unprototyped --check`
   and the pointer-type check over the trees; the cast allowlist exact; the
   181 overlay sites read and the 89 stale lines removed; the layout probe;
   every harness at every width it offers, and `test_harness_widths.sh`.
7. **Link and run.** Linux x86_64 headless, then with video; Windows x64 in
   the worktree's `build_win64`; `lp64_boot.py`. The crash handler's Win64
   lines (decision 10) and the x64 Sentry runtime. Suspend points at 64
   bits (`audit_states.ps1` on the x64 game), with upstream's heap-backed
   caches out of the image as at 32 bits.
8. **Missions and memory.** The mission smoke under the sanitizers, the
   play sets, the pool stress test, and every pool's budget against
   upstream's new records at 64 bits.
9. **The comparison builds.** The digest wrapper (decision 4); the sound
   lock on upstream's sound thread, which was rewritten and never run; the
   32-bit video reference on SDL3; the equivalence runner, with each new
   difference traced to its cause.
10. **Packages and tools.** `linux_build.py` and `package_linux.py` on
    SDL3 with their package checks; the Windows x64 packager;
    `compare_win32.py`, `release_inputs.py` and the README's x64 row; the
    branch's workflow (decision 11), then CI started by hand.
11. **Verify** ([below](#verification)), and ready the x64 play folder.
12. **Record.** The stage's record, the ledger's parked rows closed, the
    status table, FORK-148, and what is left for UPS-004.

## Verification

Of the merge plan's ten items this stage must meet 2 to 6 at every width,
1 for the Windows x64 game, and 7 and 8 as below. Items 9 and 10 (the
browser, the Mac, Apple TV) are UPS-004's.

- **The 32-bit program is unchanged.** After each task the 32-bit Windows
  game's loaded code and data are compared with the task's start
  (`compare_win32.py`); a difference is explained in the record or is a
  fault. At the end the 32-bit game runs the checks UPS-002 ended on.
- **The 64-bit gate:** `lp64_diagnostics.py gate`, `narrowing --check` and
  `unprototyped --check` over `gate`, `gate-video` and `gate-mingw`,
  `lp64_pointer_types.py check`, `lp64_casts.py check` and
  `lp64_overlays.py check --no-defects`.
- **The converters:** the oracle for every file of every class, and the
  load census.
- **Running:** `lp64_boot.py`, the mission smoke 20 of 20 under the
  sanitizers on Linux x86_64 and without them on Windows x64, the play
  sets, the pool stress test.
- **Equivalence:** the runner over its cases at both widths, with
  `lp64_equiv_expected.txt` holding only differences whose cause is named.
- **Saves:** a `midas.sav` written at one width loads at the other.
- **Suspend points:** the six-step audit on the x64 game, with and without
  the render thread.
- **Pictures:** the hand gallery from the x64 game beside the 32-bit
  branch game's, on the same machine, every differing cell looked at.
- **Cost:** a hidden smoke benchmark and a profile of the branch's x64 game
  beside `main`'s x64 game, and `late_load_audit.py`, since the 64-bit
  display-list and loading paths are rebuilt here. The figures go in the
  record.
- **The owner plays** the Windows x64 game (decision 6).

Not checked in this stage: the Mac, Apple TV, the browser and the aarch64
container; multiplayer with more than one player; a published package.

## Stops

The builder stops and asks the owner when:

- the fork's design cannot be had at a place without changing the 32-bit
  program;
- a piece of upstream's new code works only with memory pinned below 2 GB
  and no converter or wider type can stand in for it;
- a difference between the widths has no named cause;
- a pool's budget has to rise, or a suspend image's layout has to change
  beyond leaving upstream's caches out;
- the x64 game costs more per frame or loads later than `main`'s x64 game,
  beyond the runs' range;
- a download is needed that decision 7 does not name.

## Estimate

About 8 working sessions, and it could be 5 to 12. It is a guess, resting
on: 38 first errors in eight groups, most of them one declaration each; 27
named places; 181 overlay sites to read; and UPS-002, whose twelve tasks
took the sessions of two days where 30 had been guessed. The unknown is
what the game does when it first runs at 64 bits, so the first figure
worth trusting comes at the end of Task 7.

Jobs measured so far: a gate run over one tree takes about a minute on the
laptop, and a build of the 32-bit Windows game about two minutes in
`compare_win32.py` (110 to 117 s). The image build was not timed. The image build, the mission smoke, the play sets and the
equivalence runner are not timed on this branch; each gets its estimate,
from FORK-089's recorded times, when it starts.

## For the landing

- The branch's image name (decision 5) gives way to `goldeneye`, and
  `main`'s checkouts on the laptop need the rebuilt image from then on.
- Upstream's 64-bit layer: deleted or kept switched off (decision 1).
- `main`'s release workflow takes the branch's SDL3 jobs.
- The fault from the owner's play of UPS-002 (the watch-raise animation
  after a window switch) is still to trace, and the x64 game is checked
  for it too.
- For players nothing is new from this stage: the 64-bit games do what
  they did. Their package holds `SDL3.dll` or SDL3's Linux library in
  place of SDL2's.

## What was done

### Tasks 1 to 3: the branch readied, the address model, display-list words (2026-12-28)

On the branch at `fc72789d`, after a merge of `main` (`5243e0d1`; one
conflict, in FORK-095's record, and `port_update_removed_ui.c`, new on
`main`, moved to SDL3 as the updater's other files were).

**Task 1, the branch readied.**

- The branch's `Dockerfile` is `main`'s line for line with SDL3 3.4.18
  added at the end: built from source for Linux x86_64 with upstream's
  switches (`/home/dev/sdl3-linux-x86_64`) and for 32-bit Linux with X11,
  OpenGL and ALSA (`/home/dev/sdl3-linux-i686`), and the MinGW package
  with both Windows widths (`/home/dev/sdl3-mingw`). SDL2 stays in it
  until UPS-004. It is built as `goldeneye-ups` (2.82 GB) and the 32-bit
  video reference on it as `midas-lp64-i686-video-ups`; `goldeneye` is as
  it was.
- The branch's tools name the new images: `lp64_env.py` and its test,
  `lp64-i686-video.Dockerfile`, `worktree_build.py`, `hand_gallery.py`,
  `bench/stock.py` and `bench/bench_profile.py`. `compare_win32.py`
  configures with the image's SDL3. `CMakeLists.txt` gives the save
  transfer and the ROM setup window SDL3's headers on Linux.
- The three gate trees configure in the image, the two video trees
  against its SDL3 (`-DSDL3_LINUX_ROOT=/home/dev/sdl3-linux-x86_64`,
  `-DSDL3_MINGW_ROOT=/home/dev/sdl3-mingw/SDL3-3.4.18/x86_64-w64-mingw32`).
  The Linux video tree had not been configured on the branch before.

**Task 2, the address model.**

- `PORT_UPSTREAM_LP64` in `include/platform_info.h` is decision 1's
  switch, 0 in every build. It is joined to ten of upstream's thirteen
  width tests (`port_hostptr.h`, `port_widen.h`, `pcsched.c`, three in
  `romdata.c`, two in `romfile_bg.c`, `romfile_stan.c`), so upstream's
  lines stay and compile to nothing; `PORT_WIDEN` is 0 with it, which
  switches off upstream's widening calls in five loaders.
- `port_hostptr.h` gives the fork's test at 64 bits (any upper bit set),
  for `PORT_IS_HOST_ADDR` and for upstream's `PORT_IS_HOST_ADDR32`.
- `pcsched.c` pins nothing at 64 bits: the two arenas go through
  `portAllocHighOrExit` as on `main`, and upstream's `portAllocHighFail`
  is the 32-bit build's. The start-up check in `port_lp64.c` is unchanged.

**Task 3, display-list words.**

- `include/PR/gbi.h`: at 64 bits `Gwords` is two pointer-wide words,
  `sizeof(Gfx)` is 16 and `GBI_PTRWORD` keeps the whole pointer; the
  32-bit lines and the 8-byte assertion are upstream's. `GbiWord` names a
  word's type and `seg_addr` takes it, which is what the renderer's three
  parked changes needed.
- Upstream's widened copies of a model's display lists
  (`PORT_WIDEN_TAG_GDL` in `objecthandler_2.c`) are off with `PORT_WIDEN`;
  the fork's 64-bit branch there was already in place from UPS-002.

**Where it departs from the plan.**

- Decision 1 says the switch takes the place of all thirteen tests. Three
  are left, in `port/src/audio_bnkf.c`: they choose upstream's rebuild of
  the sound bank, and switching it off before the fork's converter for it
  is back (Task 5) would leave the bank unconverted. The thirteenth, in
  `port/src/port_textures.c`, stays a plain width test: it says replacing
  a ROM texture from a file is the 32-bit build's, true of both designs.
- The image build downloaded more than the owner was asked about. The ask
  named the SDL3 source archive, the SDL3 MinGW package and the Ubuntu
  packages SDL3 needs, and said the image would be built on the layers
  already on the laptop. Docker reused none of them: it fetched the base
  recipe's Ubuntu packages again (about 590 MB) and the two SDL2 archives
  (7.6 MB and 13.7 MB), the same files `main`'s image is made of. The
  SDL3 MinGW package (5.3 MB) was fetched twice, the second time after
  the 32-bit SDL3's library folder was corrected. The one package SDL3's
  configure lacked was `libxtst-dev`, at both widths (59 kB); the video
  reference image took `libegl1` and `libegl-mesa0` for i386 (163 kB).
  Every archive passed its checksum.
- Upstream's own image recipe does not install `libxtst-dev` either, and
  SDL 3.4.18's configure stops without it. Not explained.

**Checked.**

- The 32-bit Windows game is unchanged: `compare_win32.py commits HEAD
  WORKTREE`, both builds in `goldeneye-ups`, reported `identical in
  loaded code and data; .buildid differs`, after Tasks 1 to 3 together
  and again on the final tree.
- `lp64_diagnostics.py gate`: 57 of 446 files fail in the headless Linux
  tree and 57 of 518 in the MinGW x64 tree, where 60 did, and 58 of 565
  in the Linux video tree. 37 stop at the `objecthandler.h` assertion.
  With it set aside for one run, 35 fail in the headless tree, where 38
  did: gone are the second `portAllocHighFail`, a widened model record in
  `romfile_model.c` and a pointer cast in `lightfixture.c`. None of the
  35 is on a line these tasks wrote.
- A probe compiled and run at both widths: a pointer put into a command
  by `gSPDisplayList` comes back whole, `sizeof(Gfx)` is 16 and 8, the
  switch is 0, and the host-pointer tests answer as the fork's do.
- `test_dyn.sh` (64-bit), `test_harness_widths.sh`, `test_lp64_env.py`
  (in the image) and `test_compare_win32.py` pass. The worktree's
  pre-commit hook passes.

**Not checked.**

- Nothing was linked or run at 64 bits; the 32-bit game was not run,
  being unchanged.
- Four harnesses fail at 64 bits on what these tasks did not touch:
  `test_lp64_address.sh` (passes at 32 bits; at 64 an unused table in
  upstream's `port_textures.c` stops its build before the address tests),
  `test_romconv.sh` (the animation tables' type), `test_lp64_typed_reads.sh`
  (the `objecthandler.h` assertion) and `test_lp64_notice.sh` (a missing
  stub for `portCrashCaptureLine`). They were not run before the change,
  so that they failed then too is read from their errors, not measured.
- `lp64_casts.py check` still fails with 66 casts over its list, and
  `lp64_overlays.py check` was not rerun. `narrowing`, `unprototyped` and
  the pointer-type check wait until the trees compile.
- `test_update.sh` was not rerun after the merge of `main`, and CI was
  not started on the branch.

**For the next tasks.**

- Task 4 gets one more first error: `port/src/port_xwayland_pointer.c`,
  which only a Linux video build compiles, still includes SDL2's header
  (`SDL_ShowCursor(SDL_QUERY)` and its harness's stand-in with it).
- Task 5: `audio_bnkf.c`'s three tests, above.
- Task 6: the cast list needs lines for upstream's 32-bit `GBI_PTRWORD`
  and the Xbox line of `port_hostptr.h`, which the check counts whatever
  branch they are in; `sCtxDir` in `port_textures.c` is unused at 64 bits.
- The guides (`linux_64bit.md`, the 64-bit rules) still name `goldeneye`;
  on the branch the image is `goldeneye-ups` until the landing.

**Next:** Tasks 4 to 6 (the types the gate names, one converter per asset
class, the checks).
