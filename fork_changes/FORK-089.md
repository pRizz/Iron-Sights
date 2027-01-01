# FORK-089 — Native 64-bit port: accepted plan; LP64-001 scaffolding, LP64-002 type hygiene, LP64-003 addresses and memory, LP64-004 asset converters, LP64-005 first playable, LP64-006 equivalence and LP64-007 shipping done

**Status:** Plan accepted by the owner on 2026-11-15. Every task of milestone
LP64-001 is built (Tasks 1 to 7 were each reviewed before reaching `main`):
the two-tier gallery rule, the container
runner, the layout probe, the diagnostics ratchet, the unchanged-32-bit
comparison, the headless repair, `GE_POINTER_BITS`, and the CI wiring (below).
The milestone is done: the review gallery, pending since Task 5b (be840ef,
the first commit after the 8d6760d regeneration to edit a gallery input,
`CMakeLists.txt` and `port/src/headless_stubs.c`), was regenerated on the
owner's Windows laptop on 2026-11-15 in the commit "Regenerate the review
gallery and close LP64-001",
as the two-tier rule requires at the end of each milestone at the latest.
CI run 43803408580 on f4c2c10 (the last commit before the fix wave) passed
every job; on the runner the layout probe passed at 64 and 32 bits, the
headless configure test passed, and the diagnostics check printed `OK: 1432
diagnostics, baseline 1432`. A whole-milestone review followed the tasks; its
fixes are the commits "Compare the Windows executable's load header and new
untracked files", "Build the headless tree before counting 64-bit
diagnostics", "Assert the light structs in the layout probe and the 32-bit
link options", "Refuse a GE_ROM that is not an existing file" and "Correct the
LP64-001 record after the milestone review", recorded in each task's note
below. CI run
43807622647 on d2feae1, the record commit after those fixes, passed every job:
its tests job built and linked the headless tree on the runner, and the
diagnostics check then printed `OK: 1432 diagnostics, baseline 1432`. No game,
engine or renderer source has
changed; the one port source changed is `port/src/headless_stubs.c` (Task 5b),
which only `GE_HEADLESS` builds compile, so no shipped build's sources changed.
(That paragraph is LP64-001's close.) Milestone LP64-002 (type hygiene) is
done: its eleven tasks and the final-review fix wave are on `main` since
9fdb6ec (2026-11-16). Tasks 1 to 8 went to `main` as they were built. Tasks 9
and 10 and the fix wave change strict-tier gallery inputs, so they were built
on the branch `lp64/types-strict`; the owner's Windows laptop then regenerated
the gallery (no image cell changed), fixed the hook's `main` test (FORK-022)
and landed the branch by fast-forward in the commit "Fix the gallery hook's
main test and regenerate for the strict-tier type fixes". CI on that commit
passed every job
(the task 11 note below has the runs). A 64-bit build now makes every
int/pointer conversion a compile error: C with the three `-Werror=` flags, C++
with `-Werror=int-to-pointer-cast` (it rejects the other two by itself). 64-bit
builds compile and link in the containers. LP64-003 (addresses and memory) is
done: the owner accepted its plan on 2026-11-16, and its twelve tasks and the
final-review fix wave are on `main` since 9abbe58 (2026-11-16). Tasks 1 to 10
went to `main` as they were built; Task 11 and the fix wave change strict-tier
gallery inputs, so they were built on the branch `lp64/addr-strict`, and the
owner's Windows laptop regenerated the gallery (no image cell changed) and
landed the branch by fast-forward. At LP64-003's close a 64-bit headless
executable kept all game memory above 4 GB, proved it at startup, and stopped
with status 5 at a guard naming `animation tables`, the first in-place
conversion of ROM data the boot reaches (the "LP64-003 task 12" note below has
the runs, and "LP64-003 hand-over to LP64-004" what LP64-004 inherited).
LP64-004 (the asset converters) is done: the owner accepted its plan with all
ten recommendations on 2026-11-16
([the plan](../scripts/port/native_64bit_lp64_004.md), written that day from
measurements on `main` at f73382a, which the "Milestone LP64-004" paragraph
below records); its sixteen Mac-side tasks, the commits outside the tasks and
the final-review fix wave went to `main` as they were built, no strict-tier
file was edited, and the owner's Windows laptop regenerated the gallery on
`main` in bbcac00 (2026-11-17, 0 changed image cells). A 64-bit headless
executable now converts all ten ROM asset classes where the 32-bit build
converts them in place, runs the title for 600 frames plain and under the
sanitizers on aarch64 and x86_64, and runs each of the 20 solo missions'
starts for 1800 frames at one field a frame, plain on both and under the
sanitizers on aarch64, loading the same models, setups, collision, background
and text files as the 32-bit build. A file the ROM does not serve stops it by
name. A file a converter refuses stops it by name for six classes (animation
tables, `initanitable.c`; audio banks and music sequences, `audio_stubs.c`;
fonts, `segments.c`; collision tiles, `romfile_stan.c`; backgrounds,
`romfile_bg.c`; setup files, `romdata.c`); a refused text bank is zeroed and
the game carries on (`romdataTextPreprocess`, `port/src/romdata.c`); a refused
model loads with empty tables (`romfileModelConvertWide`,
`port/src/romfile_model.c`), or stops the game by name if even those do not
fit its room; the texture expander has no refusal (its callers in `tex.c` and
`segments.c` have no refusal path), and a room list that does not fit its
block takes the existing room memory failure, as at 32 bits. No 64-bit run has
pressed a button, walked a
display list or synthesised a sound. The "LP64-004 task 17" note below has the
closing runs, and "LP64-004 hand-over to LP64-005" what the next milestone
inherits. LP64-005 (first playable) is planned, accepted and not built:
[its plan](../scripts/port/native_64bit_lp64_005.md), written on 2026-11-17 from
measurements on `main` at 98a76dd, has fifteen tasks, and the owner accepted
all fourteen of its recommendations the same day; the "Milestone LP64-005"
paragraph below records what was measured and decided. Execution starts at
its Task 1. LP64-006 and LP64-007 have not been planned, built
or verified; the plan's milestone status table says so.
What LP64-002 leaves to later milestones is in one list, "LP64-002 hand-off",
at the end of the LP64-002 notes below.

Inherited behaviour: upstream builds only as a 32-bit program (`-m32`, and
32-bit WebAssembly), by design, and this fork inherited that. FORK-031 recorded
a native x86_64 port as assessed and deferred. Upstream has open, unmerged
64-bit macOS pull requests (murkantor/Project-Midas 42 and its rebase 95).

**What was decided** ([plan](../scripts/port/native_64bit_plan.md)):

- **Why.** The owner wants the game on their own Apple TV, buildable by other
  developers for theirs, and native macOS and 64-bit Linux builds. Apple TV and
  Apple Silicon run only 64-bit ARM code. Three projects follow in order: the
  64-bit engine port (this plan), a macOS build, an Apple TV build. The last
  two get their own plans.
- **Approach.** Widen: 8-byte pointers, 16-byte display-list commands, ROM data
  converted to the wider layout at load. The fork writes its own
  implementation, following the Perfect Dark port's mechanisms, and does not
  adopt upstream's open pull requests. If upstream merges its own 64-bit work,
  the next upstream merge will conflict widely with this one; the owner
  accepted that.
- **Scope.** Linux x86_64 is the first shipped 64-bit build, compared with
  Linux i686 in one container; a Linux aarch64 build is a development and
  verification target only. The 32-bit Windows, Linux and web builds keep
  their current loaders and keep shipping. Windows x64, macOS, Apple TV and
  64-bit WebAssembly are outside this plan.
- **Suspend points.** Planned as unavailable on 64-bit builds, because they
  restore raw memory to fixed addresses. Campaign saves are unaffected.
- **Where the work runs.** The owner's Apple Silicon Mac, with the US ROM in
  that checkout's root, ignored by Git.
- **Review gallery rule, two tiers (built in LP64-001 Task 1).** The owner
  chose to loosen the gallery requirement to two tiers: a strict list (the
  fork's hand, arm and wardrobe code, the game files the arm contracts name,
  the renderer, the weapon icons, the capture path and the tool) keeps today's
  rule; every other rendering input may leave the gallery pending, opt-in per
  clone (`midas.galleryDefer`), cleared on the development laptop at each
  milestone's end at the latest. Commits 2a3101e and 2c4d7f1 built it; the
  gallery was regenerated on the owner's Windows laptop in 8d6760d on
  2026-11-15 (only `manifest.json` and `index.html` changed, no image), and
  again there at LP64-001's end, also on 2026-11-15, in the commit
  "Regenerate the review gallery and close LP64-001" (no image changed). The
  rule is in `AGENTS.md` ("Render
  review gallery") and [the gallery guide](../scripts/port/hand_gallery.md).

**Measured while planning** (2026-11-15, not a check of any build):

- A syntax-only 64-bit compile of the 161 game and engine C files reported
  about 1,600 distinct places in 70 files that mix pointers with 32-bit
  integers, and 40 hard errors. The port layer and renderer were not compiled.
- On macOS 27.2 on Apple Silicon, a 64-bit program could not map memory below
  4 GB, and one linked with a smaller zero page was killed at launch.
- A dry-run merge of upstream pull request 95 into this fork conflicted in 24
  of its 200 files. It was not merged.

**Milestone records.** Each milestone's task notes, as they were written, are on
their own pages. They were one page in this order, so "above" and "below" in
them, and in the paragraphs after this list, can mean another page.

- [LP64-001, scaffolding](FORK-089/LP64-001.md)
- [LP64-002, type hygiene, and its hand-off](FORK-089/LP64-002.md)
- [LP64-003, addresses and memory, its hand-over to LP64-004 and the laptop's list](FORK-089/LP64-003.md)
- [LP64-004, asset converters, and its hand-over to LP64-005](FORK-089/LP64-004.md)
- [LP64-005, first playable: tasks 1 to 4](FORK-089/LP64-005-tasks-1-4.md)
- [LP64-005, first playable: tasks 5 to 15](FORK-089/LP64-005-tasks-5-15.md)
- [LP64-006, equivalence](FORK-089/LP64-006.md)
- [LP64-007, shipping](FORK-089/LP64-007.md)
- [The hand-overs from LP64-006 to LP64-007 and from LP64-005 to LP64-006, and the owner's list at LP64-005's close](FORK-089/hand-overs.md)

**Sources:** [plan](../scripts/port/native_64bit_plan.md),
[LP64-001 implementation plan](../scripts/port/native_64bit_lp64_001.md),
[LP64-002 implementation plan](../scripts/port/native_64bit_lp64_002.md),
[LP64-003 implementation plan](../scripts/port/native_64bit_lp64_003.md),
[LP64-004 implementation plan](../scripts/port/native_64bit_lp64_004.md),
[LP64-005 implementation plan](../scripts/port/native_64bit_lp64_005.md),
[LP64-006 implementation plan](../scripts/port/native_64bit_lp64_006.md),
main paths of the gate: `CMakeLists.txt` (`GE_WARNING_OPTIONS`),
`scripts/port/lp64_diagnostics.py`, `scripts/port/abi_probe/probe.c`,
`.github/workflows/windows-release.yml`,
the asset-class guard and boot check: `port/src/port_lp64.c`,
`scripts/port/lp64_boot.py`,
the play check (LP64-005): `scripts/port/lp64_play.py` and its
`lp64_play_cases.py`, `lp64_play_judge.py`,
`lp64_play_run.py`, `lp64_play_traces.py` and `lp64_play_callers.py`,
`scripts/port/lp64_demo_traces.txt`,
`scripts/port/test_lp64_play.py`, `scripts/port/test_lp64_play_options.py`,
`scripts/port/test_lp64_play_traces.py`,
the overlay review (LP64-005 Task 3): `scripts/port/lp64_overlays.py` and its
`lp64_overlays_kinds.py`,
`lp64_overlays_source.py` and `lp64_overlays_types.py`, `scripts/port/lp64_overlays_reviewed.txt`,
`scripts/port/abi_probe/probe_overlays.h`, `probe_stored.h` and
`probe_views.h`, `scripts/port/lp64_model_scan.py`,
`scripts/port/lp64_setup_scan.py`, `scripts/port/lp64_pointer_types.py` and their tests,
the converters' shared helpers and file layouts (LP64-004): `port/include/port_romconv.h`,
`port/src/romconv_common.c`, `port/include/port_romlayout.h`, the audio
classes' `port/include/port_romconv_audio.h`
and `port/include/port_romlayout_audio.h`, the stage classes'
`port/include/port_romconv_stage.h` and
`port/include/port_romlayout_stage.h`,
`scripts/port/test_romconv.sh`, `scripts/port/test_romconv_common.c`,
the converter oracle: `port/include/port_lp64_oracle.h`,
`port/src/port_lp64_oracle.c`, `scripts/port/lp64_oracle.py`,
`scripts/port/test_lp64_oracle.py`,
the audio bank converter (LP64-004): `port/src/romconv_bank.c`, `port/src/romconv_bank_records.c`,
`port/src/romconv_bank_walk.h`, `port/src/romconv_bank_oracle.c`,
`scripts/port/test_romconv_bank.c`,
`scripts/port/test_romconv_bank_checks.c`, `scripts/port/test_romconv_bank_fixture.c`,
the music sequence converter (LP64-004): `port/src/romconv_seq.c`,
`scripts/port/test_romconv_seq.c`,
`src/music.c`, `port/src/audio_stubs.c`,
the display-list expander and the textures class (LP64-004): `port/src/romconv_gfx.c`,
`scripts/port/test_romconv_gfx.c`, `src/game/tex.c`, `scripts/port/test_lp64_textures.c`,
the pool reports (LP64-004): `port/include/port_lp64.h`, `port/src/port_lp64.c`,
`port/src/port_late_loads.c`, `src/libultra/audio/heapalloc.c`, `src/game/bg.c`,
`src/game/dyn.c`, `src/game/image.c`, `scripts/port/test_lp64_address.sh`,
`scripts/port/audit_buffers.py`,
`scripts/port/test_audit_buffers.py`, `scripts/port/test_lp64_boot.py`,
`scripts/port/buffer_audit.md`,
the model converter and its loader (LP64-004): `port/src/romconv_model.c` and its `_walk`, `_refs`
and `_records` files, `port/src/romconv_model_oracle.c`, `port/src/romfile_model.c`,
`src/game/objecthandler_2.c`, `src/game/ob.c`, `src/game/gun.c`,
the 64-bit suspend-point stand-in: `port/src/port_state_unavailable.c`,
the full-width command-word predicates: `port/include/port_hostptr.h`, with
`scripts/port/test_lp64_address.c` and `scripts/port/test_lp64_textures.c`,
`texLoad`'s whole slot: `src/game/image.c`, `src/game/image.h`,
the display-list word accessors: `port/include/port_gfxwords.h`,
[repository rule](../AGENTS.md),
[inherited 32-bit constraints](../docs/port/abi-and-portability.md).

**Validation:** LP64-004's planning paragraph above records its measurement
runs; the Bright Builds checks, the settings placement check and the ROM-free
gallery verification ran for that documentation-only commit and for the one
recording the owner's acceptance; the "LP64-004 task 1" note records what
that task ran. LP64-003's planning paragraph above records the measurement
runs, and the Bright Builds checks, the settings placement check and the
ROM-free gallery verification ran for that documentation-only commit; each
LP64-003 task note above records what that task ran; its close is the
"LP64-003 task 12" note (CI runs 44007720420, 44007721496 and 44007720532 on
9abbe58 passed every job; the 64-bit boot check stopped at `animation tables`,
plain and sanitizer, in the aarch64 and x86_64 containers; no 64-bit stage
load has been run). LP64-002's runs are in its task notes above; its close is
the
task 11 note (CI runs 43918787641, 43918787608 and 43918787764 on 9fdb6ec
passed every job, with the gate's `329 files compiled, 0 failed` and `360
files compiled, 0 failed`; no 64-bit executable had been run when LP64-002
closed). LP64-001 Tasks 2 to 7 have run (Task 1 is recorded in FORK-022 and in
the gallery regeneration 8d6760d); LP64-001 is complete: the gallery was
regenerated on the owner's Windows laptop in the commit "Regenerate the review
gallery and close LP64-001" (0 changed images; `verify` exited 0, fresh). CI
run 43803408580 on f4c2c10 passed every job (layout probe at 64 and 32 bits,
headless configure test, `OK: 1432 diagnostics, baseline 1432`), and CI run
43807622647 on d2feae1, after the fix wave, passed every job (its tests job
built and linked the headless tree on the runner;
`OK: 1432 diagnostics, baseline 1432`). What
ran: the 11 ROM-free tests in `scripts/port/test_lp64_env.py` (passing); on the
Mac, `build-images` (3 min 58 s) and three container checks (`gcc -dumpmachine`
in the aarch64 and x86_64 images, and a `gcc -m32` program in the i686
container, which printed `i686-runs`); and the i686 headless reference build
and 20-mission smoke, which needed two workarounds at the time
(the SDL shim include and a scratch `portRenderAsyncActive` stub); task 5b
repaired the stock configuration. Task 3, in the containers:
`python3 scripts/port/lp64_env.py run --arch x86_64 -- bash scripts/port/test_abi_probe.sh`
exited 0 and printed `ABI probe OK (64-bit)` and `ABI probe OK (32-bit)`; the
same with `--arch aarch64` exited 0 and printed `ABI probe OK (64-bit)`, then
`gcc: error: unrecognized command-line option '-m32'` (the availability
check's own output) and `ABI probe: -m32 unavailable on this host, skipped`.
Changing `sizeof(Vtx) == 16` to `24` temporarily made the x86_64 run fail with
`static assertion failed: "Vertex stride"`; the line was restored. Task 4: the
16 tests in `scripts/port/test_lp64_diagnostics.py` pass with plain `python3`
on the host. In the x86_64 container,
`cmake -S . -B build/lp64/diag -DCMAKE_BUILD_TYPE=Debug -DGE_HEADLESS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_C_FLAGS=-I/home/dev/project/scripts/port/sdl_shim`
configured (the game was not built; the flag was a workaround for the headless
defect that task 5b repaired, and the stock configure now gives the same
count), then `lp64_diagnostics.py update` (about 9 s) recorded 1,432
diagnostics in 93 files with GCC 13: 709 `int-conversion`, 432
`pointer-to-int-cast`, 229 `int-to-pointer-cast` and 62 `error` in 4 files
(`src/game/propobj.c` 59, and one each in `port/crash/reporting_linux.c`,
`port/src/port_startup.c`, `port/src/sysstubs.c`; for example
`initializer element is not computable at load time` in `src/game/propobj.c`).
The largest files are `src/game/front.c` 261, `options.c` 158, `propobj.c`
148, `image_bank.c` 86, `chraction.c` 83. 54 of the 93 files are under
`src/game` and 14 under `port/src`. This is lower than the planning figure
(about 1,600 in 70 files, a different compiler, game and engine files only)
although this run also covers the port C files of the headless configuration
(not the video, input and audio platform files, the vendored C, C++ or
`port/web`; see Task 4's coverage note). These figures were measured without
building; the fix wave re-recorded the baseline from a built tree (Task 4's
note). A second `update` left the file byte-identical and `check` exited 0
(`OK: 1432 diagnostics, baseline 1432`). `check` in the aarch64 container,
reusing the x86_64 `compile_commands.json`, exited 0, and its `count` output
equals the baseline exactly. After adding `errors_by_file`, `update` was
re-run in the x86_64 container (totals unchanged), a second `update` was
byte-identical, `check` exited 0 in the x86_64 and aarch64 containers, and
`check` on a `compile_commands.json` holding only a C++ entry exited 1 with an
error naming the file. Task 5, on the Mac in the x86_64 container (translated
by Rosetta 2): `python3 scripts/port/compare_win32.py commits HEAD HEAD` built
twice at 54 s and 55 s (110 s in all). Without `SOURCE_DATE_EPOCH` the two
builds of one commit were not identical: it exited 1, reporting `.buildid`
(the 16-byte build-id GUID), `.edata` (the export directory's 4-byte
timestamp) and `.rdata` (12 bytes in four places: `__DATE__`/`__TIME__` in
`src/game/compiletime.c` and `port/src/sysstubs.c`, and the ISO build time
shown by the About page, twice). Exporting `SOURCE_DATE_EPOCH` in both builds
made the same command exit 0, "identical", with no byte normalised by the tool
(the build-id matched too). `commits 1e3df59 d76b6cf` (before and after
FORK-088's renderer change) built at 54 s and 55 s and exited 1, reporting
`.CRT`, `.buildid`, `.data`, `.edata`, `.idata`, `.rdata`, `.reloc`, `.rsrc`
and `.text` as different (`.text` 3,312,640 vs 3,319,808 bytes). After review,
the tool also compares section headers, entry point, image base, alignment and
data directories, rejects a PE with two sections of one name, and excludes
`.buildid`; the 22 tests in `scripts/port/test_compare_win32.py` pass.
Debug-only experiment (working tree, not committed, restored with
`git checkout -- src/game/bg.c`, `git status --short` then clean for it): in
`src/game/bg.c` line 1504, `addToByteSetMaxSize15`, `s32 i = 0;` became
`int i = 0;` (`s32` is `typedef int`). `commits HEAD WORKTREE` (54 s and 54 s)
exited 0 and printed `identical in loaded code and data; .buildid differs`.
Measured directly on those two executables: the only differences were 16 bytes
of `.buildid`, 2 bytes in the debug section `/29` (18,481,152 bytes in both),
and the optional header CheckSum; every compared header field, directory and
section header was equal, and the sizes of the executables were equal
(33,288,073 bytes). This edit did not move SizeOfImage or any section offset,
so that experiment does not show the reason given for excluding them. After
the changes: `commits HEAD HEAD` exited 0, `identical in loaded code and data`
(54 s and 54 s); `commits 1e3df59 d76b6cf` exited 1 (55 s and 55 s), listing
for `.text` different bytes and VirtualSize (0x328bf4 vs 0x32a634), and also
`.CRT`, `.data`, `.edata`, `.idata`, `.rdata`, `.reloc` and `.rsrc` bytes,
VirtualAddress differences in every section but `.buildid`, VirtualSize
differences in `.bss`, `.idata`, `.rdata` and `.reloc`, and the Export,
Import, Resource, BaseRelocation, TLS and IAT directories. Task 7's eight CI
lines ran in the x86_64 container, as described above. Nothing else in the
plan has run. The Bright Builds
checks, the settings placement check and the ROM-free gallery verification
were run for the documentation changes.

**Rules for a change (2026-12-05):** the paragraphs of AGENTS.md on the ROM
converters, the play harness, comparison builds, the equivalence runner,
storage sizes, the reviewed overlays, the diagnostics gate and the asset
classes are now sections of
[the 64-bit rules](../scripts/port/native_64bit_rules.md), word for word;
AGENTS.md keeps the rules any C, C++ or build change must follow and says
which section to read before which work (FORK-012).

**The client's pointer-only type (2026-12-26):** the R11 list had been
checked only over trees without the RetroAchievements client (FORK-136),
so its `RaCall` (`port/src/port_ra_client.c`) had no row. It has one now, in
[the R11 table](FORK-089/LP64-005-tasks-1-4.md) (its own record, allocated
by `sizeof(*call)`, which the scan does not count; `typed`, no probe
assertion), and its line in `scripts/port/lp64_pointer_types.txt`, 122
types. CI's `build/lp64/gate-video` is configured with
`-DGE_RETROACHIEVEMENTS=ON` since then, so `lp64_pointer_types.py check`
and the three checks before it read the client's files and a later
pointer-only type there fails the tests job; over a video tree without the
switch the check reports `no longer pointer-only: RaCall`. The run, in the
goldeneye image at `472b2953`: with the switch and before the row, the
check named `RaCall` and nothing else; with the row, `OK: 122 pointer-only
types, as pinned`, and CI's whole step passes (411, 512 and 464 files, no
narrowing, 3 allowed unprototyped calls). FORK-136 has the timings and the
reason the MinGW tree stays without the client; the rules are in
[the 64-bit rules](../scripts/port/native_64bit_rules.md).

Since upstream 1.1.0 (FORK-148, UPS-003 Tasks 1 to 3, 2026-12-28)
the address model and the display-list words above are back at 64 bits, on
upstream 1.1.0's files. Upstream 1.1.0 has a 64-bit design of its own:
pointers kept in 32-bit words, every mapping pinned in `[0x10000000,
0x80000000)`, and pointer-bearing records copied to a host layout
(`port/src/romfile_widen.c`, `port/include/port_widen.h`,
`port/generated/layout64.h`). The fork does not build it (owner decision,
2026-12-28): memory below 4 GB cannot be had on an Apple Silicon Mac, and
the fork's converters already do the work. Its files and lines stay as
upstream wrote them, switched off by `PORT_UPSTREAM_LP64` in
`include/platform_info.h`, which is 0 in every build. They stay so
(UPS-011, decision 3), since a later merge would stop wherever upstream
changes a deleted line. The text above describes the game before it.

- The switch is joined to ten of upstream's thirteen tests of the width
  (`UINTPTR_MAX > 0xFFFFFFFFu`): in `port_hostptr.h`, `port_widen.h`,
  `pcsched.c` (`PORT_PIN64`), `romdata.c` (three), `romfile_bg.c` (two) and
  `romfile_stan.c`. With it `PORT_WIDEN` is 0, so upstream's widening calls
  in `romfile_bg.c`, `romfile_model.c`, `romfile_setup.c`, `romfile_stan.c`
  and `objecthandler_2.c` compile to nothing. The three tests in
  `port/src/audio_bnkf.c` are left for Task 5: they choose upstream's
  rebuild of the sound bank, and the fork's converter for it went with the
  file upstream removed and is not back yet. The one in
  `port/src/port_textures.c` stays a plain test: it says that replacing a
  ROM texture from a file is done by the 32-bit build only, which is true
  of the fork's design too. (It is not: corrected under Tasks 4 to 6
  below, where the test is joined to the switch.)
- `port/include/port_hostptr.h`: at 64 bits `PORT_IS_HOST_ADDR` is the
  fork's test again (any of the upper 32 bits set), where upstream's
  window test had come first, and `PORT_IS_HOST_ADDR32`, upstream's test
  for a pointer that fits a 32-bit slot, is the same test there, since the
  slot it guards is pointer-wide. The 32-bit lines are upstream's.
- `port/src/pcsched.c`: nothing is pinned at 64 bits. The high arena and
  the pool arena are mapped where the system puts them and checked by
  `portAllocHighOrExit`, as on `main`; upstream's window search and its
  `portAllocHighFail` serve the 32-bit build only (there had been two
  definitions of that function at 64 bits). The start-up check that the
  image, the arenas and the ROM sit above 4 GB (`port_lp64.c`) is as it
  was.
- `include/PR/gbi.h`: at 64 bits `Gwords` holds two pointer-wide words,
  `sizeof(Gfx)` is 16 and `GBI_PTRWORD`, upstream's macro for a pointer put
  into a word, keeps the whole pointer; at 32 bits the lines are upstream's
  (8 bytes, a 32-bit cast). `GbiWord` names one word's type, and
  `seg_addr` in `port/fast3d/gfx_interp.inl` takes it, so the renderer's
  three changes that read a pointer out of a word hold again. Upstream's
  assertion that a `Gfx` is 8 bytes is the 32-bit build's; the 64-bit one
  asserts 16.
- The build image. The branch's `Dockerfile` is `main`'s line for line
  with SDL3 3.4.18 added: built from source for Linux at both widths
  (`/home/dev/sdl3-linux-x86_64` with upstream's switches,
  `/home/dev/sdl3-linux-i686` with X11, OpenGL and ALSA), the MinGW
  package (`/home/dev/sdl3-mingw`), and `libxtst-dev` at both widths,
  which SDL 3.4.18's X11 check stops without. SDL2 stays in it until
  UPS-004. The branch's tools build and run it as `goldeneye-ups`, and the
  32-bit video reference as `midas-lp64-i686-video-ups` (owner decision,
  2026-12-28), so `main`'s checkouts on the same machine keep `goldeneye`:
  `lp64_env.py` and its test, `lp64-i686-video.Dockerfile`,
  `worktree_build.py`, `hand_gallery.py`, `bench/stock.py`,
  `bench/bench_profile.py`, and `compare_win32.py`, which now configures
  with the image's SDL3. The names went back at the landing (UPS-011):
  an image from before it has no SDL3 and is built again. `CMakeLists.txt` gives the save transfer and the
  ROM setup window SDL3's headers on Linux (`SDL3_LINUX_ROOT`), where they
  still named SDL2's.
- Checked: `compare_win32.py commits HEAD WORKTREE` built the 32-bit
  Windows game before and after in the `goldeneye-ups` image (117 s and
  110 s) and reported `identical in loaded code and data; .buildid
  differs`. `lp64_diagnostics.py gate` over the three trees, configured in
  that image for the first time with SDL3: 57 files fail of 446 (headless
  Linux x86_64) and 57 of 518 (MinGW x64), where 60 failed before, and 58
  of 565 in the Linux video tree, which had not been configured on the
  branch before. 37 stop at the assertion in `objecthandler.h`; with it
  set aside for one run 35 fail in the headless tree, where 38 did: the
  same errors less three (the second `portAllocHighFail`, a widened model
  record in `romfile_model.c` and a pointer cast in `lightfixture.c`), and
  none on a line this change wrote. A probe
  compiled at both widths passed: a pointer put into a command comes back
  whole, `sizeof(Gfx)` is 16 and 8, and the host-pointer tests give the
  fork's answers. `test_dyn.sh`, `test_harness_widths.sh`,
  `test_lp64_env.py` and `test_compare_win32.py` pass.
- Not checked: nothing was linked or run at 64 bits. Four harnesses fail
  at 64 bits on what this change did not touch and Tasks 4 to 6 cover:
  `test_lp64_address.sh` (passes at 32 bits; at 64 an unused table in
  upstream's `port_textures.c` stops the build before its address tests
  run), `test_romconv.sh` (the animation tables' type),
  `test_lp64_typed_reads.sh` (the `objecthandler.h` assertion) and
  `test_lp64_notice.sh` (a missing stub). `lp64_casts.py check` still
  fails, 66 casts over its list: upstream's 32-bit `GBI_PTRWORD` line and
  the Xbox line of `port_hostptr.h` are two of them, counted whatever
  branch they are in. `port/src/port_xwayland_pointer.c`, which only a
  Linux video build compiles, still includes SDL2's header.

Since upstream 1.1.0 (FORK-148, UPS-003 Tasks 4 to 6, 2026-12-28)
the three 64-bit trees compile again on upstream 1.1.0's files, each asset
class has one converter at 64 bits, and the 64-bit checks pass. Nothing
has been linked or run at 64 bits yet (UPS-003 Task 7). The text above
describes the game before it.

- The types (Task 4). Where a type serves both widths it is used at both;
  where the 32-bit game's code would change, the fork's form is under
  `#if IS_64_BIT` and upstream's line stays in the other branch.
  `src/game/objecthandler.h` no longer has upstream's slot unions: a
  model's object and its read-write data are the record's own pointer
  members (`MODEL_SLOT_OBJ`, `MODEL_SLOT_RWDATA`), and `model.h`'s
  `MODEL_RWDATA_SLOT` counts by slot at 64 bits. `src/game/bondview.h`
  keeps a hand's, the watch's and the body's read-write data in
  `union ModelRwData *` slots (`modeldatas[32]`, `watchrwdata[0x32]`,
  `bodyrwdata[31]`), with the hand's eight console words over a `Model`
  at 64 bits. The monitor scripts' words are `uintptr_t`
  (`port/src/game_monitoranim.c`), the animation tables `intptr_t`
  (`src/game/initanitable.c`), a font glyph's picture a `u8 *` and an
  animation's bit tables pointers (`src/bondtypes.h`), and `model.c`
  promotes offsets as the fork does at 64 bits. The five menu and text
  functions UPS-002 parked have the fork's pointer types again in
  `front.c`, `front.h` and `menu_internal.h`, and `ups_menus.h` declares
  the six `front.c` functions the carried menus call.
  `port/src/port_xwayland_pointer.c` is on SDL3 (FORK-091).
- The converters (Task 5). At 64 bits the fork's converter is called and
  upstream's widening is not, for rooms, models, tiles, setups,
  animations, fonts and text. The music bank and the sequence table go
  through `portBnkfConvert` and `portSeqTableLoad` again (`src/music.c`):
  upstream removed `audio_stubs.c`, which held them, so they are in the
  new `port/src/audio_bnkf_lp64.c`. Two of `audio_bnkf.c`'s three width
  tests, left in Tasks 1 to 3, are joined to `PORT_UPSTREAM_LP64`, and
  its `alBnkfNew` stops the game if a 64-bit build ever calls it; the
  third keeps the in-place patch to the 32-bit build, which is true of
  the fork's design, and stays a plain test. The switch is now joined
  to twelve of upstream's thirteen width tests. Tasks 1 to 3 joined
  nine, not the ten the note above says.
  - A model's inline pictures (the three menu models) are left as the
    cart has them by `port/src/romconv_model_records.c`, as upstream's
    in-place pass leaves them for the game's `portSwapInlineTextures`.
    It had written each word reversed, and the oracle named the three
    files for it. The check on such a picture's depth and place is back
    in the in-place pass (FORK-018), and both passes size the picture
    with its smaller levels (`romconv_model_walk.c` claimed the first
    only), so they refuse the same files: one of more than 32 levels,
    or one whose levels run past the file. `test_romconv.sh`'s 10,000
    mutated files hold them to that at 32 bits.
  - `port/src/romconv_model.c` prints upstream's form of the `converted`
    line, which gained the switch count, so the load census still reads
    the same line at both widths.
  - `port/src/segments.c`: upstream keeps the compiled-in sound when a
    cart's sound banks are missing or not the game's own. A 64-bit build
    has none, so there the game stops and names the segment, as it does
    for every other missing segment.
  - `port/src/port_textures.c`: replacing a ROM texture from a file is
    compiled at 64 bits again. Upstream's test there switches it off for
    its own 64-bit layout, and the note under Tasks 1 to 3 above, that
    this is true of the fork's design too, was wrong: `main`'s 64-bit
    build replaces them, and `test_lp64_address.sh` checks it.
  - The oracle (`lp64_oracle.py`, a 32-bit headless build with
    `-DGE_LP64_ORACLE=ON`, the boot and 20 missions) compared every file
    of ten classes with upstream's 32-bit loaders: 3,633 animation
    tables, 42 audio banks, 45 backgrounds, 47 collision tile files, 63
    fonts, 512 models, 21 music sequences, 54 setup files, 255 text banks
    and 2,521 textures, `0 differ` in each. Upstream's in-place model
    pass takes a seventh argument, which the oracle and three harness
    files now pass.
- The checks (Task 6).
  - `lp64_diagnostics.py gate`: 447, 566 and 519 files compiled, 0 failed
    (headless Linux, Linux video, MinGW x64), where 57, 58 and 57 failed.
    `narrowing --check`: 0. `unprototyped --check`: 1 call in 1 file,
    where the list held 3 (`fabsf` in `bondview2.c` and `texSelect` in
    `model.c` have prototypes in upstream's files).
  - `lp64_casts.py check`: 58 truncating casts in 19 files, all allowed,
    where `main`'s list holds 24 in 11. The 34 more are upstream's
    lines: in its own switched-off 64-bit layer (`romfile_widen.c`,
    `romfile_bg.c`, the keyed block in `objecthandler_2.c`), in the
    32-bit branch of a line that has a 64-bit form (`gbi.h`, `model.c`,
    `prop.c`, `language.c`), the Xbox line of `port_hostptr.h`, its
    in-place passes and their comparisons with a compiled-in copy
    (`romfile_model.c`, `romfile_setup.c`, `romfile_stan.c`), a room
    record's slot in `bg.c`, and its Windows soft reset. Each line gives
    its reason.
  - `lp64_overlays.py check --no-defects`: 1,763 sites, all reviewed.
    181 lines are new (122 typed, 30 dead, 28 same, 1 overlay-64) and 88
    stale ones are gone. The reading found two faults, both fixed: the
    weapon icon's width was read as byte 4 of a record whose width is
    elsewhere at 64 bits (`src/game/gunfire.c`), and a projectile audit
    read a type-0x41 object as a projectile, which it is not at 64 bits
    (`src/game/cleanup_objects.c`). `test_lp64_overlays.py` pins the new
    counts and reads CMake's definitions from `GE_DEFS`.
  - `lp64_pointer_types.py check`: 124 pointer-only types. The two new
    ones, `StandTilePoint` and `cdataCartridge`, are upstream's and have
    their rows in [the R11 table](FORK-089/LP64-005-tasks-1-4.md) and,
    the second, a probe assertion.
  - The layout probe (`test_abi_probe.sh`) passes at 32 bits, 64 bits and
    Windows x64, rewritten where it pinned the fork's model storage for
    upstream's records. It also asserts that the nine pointer-bearing
    records of upstream's served C tables (`port/src/romdata_tables.c`)
    are the size `port/generated/cdata_tables.h` gives for the width. A
    member moved inside a record of the same size would not be caught.
  - Upstream's Windows soft reset (`port/src/softreset.c`) keeps the
    game's addresses in 32-bit words. It says so and does nothing in a
    64-bit build, until its list holds offsets from the image's base
    (Task 7).
  - `scripts/port/harness_widths.sh` has `harness_sdl3_flags` and
    `harness_sdl3_libdir`, which find the image's SDL3 for a width; the
    on-screen keyboard and Start harnesses use them (FORK-142, FORK-122).
  - Of the 73 harness scripts, run at every width each offers in the
    branch's image, 71 pass; of the nine that failed on the tree before
    the step, seven pass now. The two that fail are
    `test_gfx_digest.sh`, whose list lacks upstream's five new renderer
    entries (Task 9), and `test_web_touch.sh`, which needs the browser
    toolchain. Of the 112 Python tool tests, two fail as
    they did before the step, on work later stages own:
    `test_tvos_menu_rows.py` (the menus, UPS-007) and `test_web_logo.py`
    (the browser build, UPS-004). `test_line_endings.py` no longer pins
    `objecthandler_2.c`, which upstream stores with LF.
- The 32-bit game. `compare_win32.py commits HEAD WORKTREE` built the
  32-bit Windows game before and after in the branch's image and, as
  expected this time, reported them different. Object by object, 5 of 487
  differ, each on purpose, and `audio_bnkf_lp64.c` is new and empty at 32
  bits. `front.c` (224 bytes of code more), `ups_menus_front.c` and
  `ups_menus_options.c` (16 more each) differ by the menu and text
  functions' pointer types and the six prototypes: the same calls, with
  registers used differently and one block and one call laid out twice
  by the compiler. `textrelated.c` (the same size) differs by the glyph
  pointer's type, one instruction in `textRenderGlyph`.
  `romfile_model.c` (288 bytes more) has the inline picture check. Three
  changes that would have altered other objects were written so that
  they do not: a local `snprintf` declaration in place of `stdio.h` in
  `cartconst.c` and `cheat.c`, and 64-bit guards on `strpbrk`'s
  prototype and on two in `port_profiles.c`. The game built from the
  worktree with no warning, toured Dam and Facility room by room hidden
  (`late_load_audit.py`, no shader compiled during play) and opened
  eleven menu screens hidden, each run exiting with status 0.
- Not checked: nothing was linked or run at 64 bits, so the three menu
  models' pictures, the sound, a replaced ROM texture and the named stops
  are checked only by the oracle and the harnesses. Upstream's paths for
  a modified cart are unread at 64 bits. `embed_state_layout.py` still
  names `audio_stubs.c` among the files whose data a suspend image
  holds; whether `audio_bnkf.c`'s belong there is for Task 7's suspend
  check. Not run under clang or on a Mac. CI was not started on the
  branch.

Since upstream 1.1.0 (FORK-148, UPS-003 Tasks 7 to 9, 2026-12-28)
the 64-bit builds link and run on upstream 1.1.0's files, the missions and
the pools are checked at 64 bits, and the comparison builds agree across
widths as before the merge. The text above describes the game before it.

- Linked and run. The headless Linux x86_64 game, the Linux x86_64 game
  with video and the Windows x64 game (the worktree's `build_win64`) link.
  `lp64_boot.py --expect-run` passes on both Linux trees (600 frames) and
  the Windows x64 game runs 600 frames hidden and exits with status 0.
  Three faults met on the first runs are fixed:
  - `include/PR/gbi.h` includes `platform_info.h`. The renderer includes
    `gbi.h` before its own include of that header, so `IS_64_BIT` was not
    yet defined there and its `Gfx` stayed 8 bytes while the game wrote 16:
    the first frame stopped at an unknown opcode.
  - `gfx_sp_moveword` (`port/fast3d/gfx_rdp_state.inl`) takes a `GbiWord`,
    so a segment's base keeps its upper half, and upstream's debug check
    that every pointer a word resolves to lies in its pinned window
    (`seg_addr_checked`, `port/fast3d/gfx_interp.inl`) is compiled only at
    32 bits or under `PORT_UPSTREAM_LP64`. Each comment sits on its code
    line, so no later line moves: the files' messages carry line numbers,
    and the 32-bit object is the same as before.
  - `lp64_boot.py` names SDL's offscreen video driver on Linux when no
    display is set. SDL3 uses that driver only when it is named.
- Suspend points. The stage plan's item for them at 64 bits was wrong: this
  fork's 64-bit builds have none, on `main` as here.
- Soft reset. Upstream 1.1.0's soft reset (Windows) works at Win64:
  `gen_softreset_ranges.py` writes a 64-bit image's ranges as link
  addresses with the image's link base, `port/src/softreset.c` moves each
  range to where the system loaded the image, and `softreset_name.py`
  reads both forms. A reset at frame 600 of Dam, hidden, restored 9 ranges
  at each width (5,716,936 bytes at x64, 4,342,620 at 32 bits). The cast
  allowlist's line for the file falls from 3 to 1.
- The crash handler at Win64 is upstream's walk and address types with the
  fork's thread label, access kind and Sentry frames on top (FORK-030). A
  forced crash (`GE_CRASHTEST`) and a parked main thread (`GE_STALLTEST`)
  in the x64 game each wrote a report with module offsets.
- One more of upstream's stand-ins is changed in `port/src/port_pending.c`,
  the sixth: `portModeSpawnPad` returns -1 (no fixed pad) where it returned
  0, which put every multiplayer player on start pad 0. The play case
  `strafe-temple-2p` found it. Upstream's Multiplayer commit deletes the
  line. Two-player Temple, hidden, starts the players on different pads at
  both widths.
- Missions and memory.
  - The play harness on the Windows x64 game, hidden: `stages` 54 of 54
    (4 min 10 s), and `demos,stops,menus,tours,attract,input,sound` 93 of
    94 before the stand-in above, whose case then passed; `input` was
    played again on the final build, 29 of 29. The harness's `ge: play:`
    lines are not in a 32-bit build, so it says nothing of that game.
  - On the Linux x86_64 game with video, in the branch's image on Mesa's
    software renderer: `stage-dam` and `stage-jungle` pass (1,791 and
    1,789 pictures). The full sets were still running when this was
    committed; the stage's record on `main` has their result.
  - The mission smoke under the sanitizers (headless Linux x86_64): 20 of
    20, in 1 min 20 s.
  - The pool stress test (FORK-146) on the x64 game, hidden: 66 runs, no
    failure, 689 s. The fullest pools: room memory 61% (the Depot tour),
    the gun room's weapon 47%, props 46%, characters 40%, the
    synthesizer's parameters 38%.
  - Budgets. Upstream 1.1.0 makes three pools larger than this fork's
    64-bit budgets: the graphics buffer and the vertex pool are never
    under 1,048,576 bytes a half (`PORT_DYN_HALF_MIN`, `src/game/dyn.c`)
    and the music heap is 1,130,496 bytes (six times 0x2E000, where it was
    four). `scripts/port/lp64_budgets.txt` lists those sizes, written by
    `lp64_budgets.py` from the x64 play runs and the comparison cases
    (388 logs), with the sizes no build makes any more retired; no pool
    the file budgets is past half. `lp64_play.py peaks --budget` still
    fails, on the four tables FORK-146 added to the report (`audio
    commands`, `characters`, `props`, `visible rooms`), which the file has
    never listed. `main`'s own x64 game at 6ad60551, built for the
    purpose, fails on the same four: left for `main`.
- The comparison builds.
  - The digest wrapper (`port/src/port_gfx_digest.cpp`) hashes upstream's
    five new renderer entries (`present_rect`, `set_decal_params`,
    `set_xlu_pass`, `poll_error`, `retained_stats`) and the `mip` argument,
    so every digest differs from `main`'s. `test_gfx_digest.sh` has a case
    for them and passes at 32 and 64 bits.
  - A build with video on upstream's sound thread: the sound lock, never
    run since it was rewritten in UPS-002, holds. The 38 cases run and
    repeat at both widths under both profiles, once
    `portPoolSynthParamRefused` no longer logs in a comparison build
    (FORK-146).
  - Across widths, with video: 97 of 100 streams identical under each
    profile, and headless 37 of 38. The three that differ are Jungle's,
    from the same first tick, frame and place in the recording's order as
    on `main`: the 32-bit special-portal walk. The scratch patch that ends
    that walk at the array's own end
    (`scripts/port/lp64_patches/portal-end-32bit.patch`) again made
    Jungle identical across widths in `sim`, `gfx` and `snd` under both
    profiles.
  - Jungle's six `i686:x64` pins in `scripts/port/lp64_equiv_expected.txt`
    are new, because the streams themselves changed with upstream 1.1.0.
    Against a headless x64 comparison build of `main` (6ad60551), the 14
    demos and 4 of the 21 lockstep cases are identical and 17 differ. Two
    of upstream's changes account for all 17: the fire cycle's cadence of
    3 fields where the baseline had 2 (`portGunFireCadence`,
    `src/game/gun.c`; automatic fire in live play is two thirds as fast,
    demos keep the old rate), and the solo Shoot-Through Fix, off by
    default since 1.1.0 (`port/src/video.c`). A scratch build with both
    put back matched `main` in all 21. The sound's first differing sample
    moved from 522,003 to 522,740 (default) and from 433,923 to 449,893
    (all settings). The `i686:a64` and libm lines are `main`'s still: the
    aarch64 container is UPS-004's.
- The 32-bit game. `compare_win32.py commits HEAD WORKTREE` reports the
  32-bit Windows game different in one object of 488,
  `port_pending.c`, by the stand-in above. On the final build, hidden:
  the suspend-point audit passes its six steps with and without the
  render thread, and the Dam soft reset, the mission smoke and the local
  Sentry test pass as said here.
- The 64-bit checks. The gate compiles 447, 566 and 519 files with none
  failing; the narrowing, unprototyped and pointer-type checks (124 types)
  pass in the branch's image; `lp64_casts.py check` passes with 56 casts in
  19 files and `lp64_overlays.py check --no-defects` with 1,764 sites
  reviewed and no defect line.
- The link-time type check (`lp64_lto.py check` over the headless and
  video trees linked with `-flto`, CI's link leg) was run on the branch
  for the first time and passes with 5 mismatches allowed, where `main`
  allows 12. Ten of `main`'s are gone with upstream 1.1.0's prototypes
  and files. Three are new and upstream's own, each the same size and
  layout at both widths and holding no pointer: `cartconst.c` declares
  the cast's two gun tables as `s32` arrays and `animdata.c` reads the
  intro animation rows as `int32_t` words; each has its line in
  `lp64_lto_allowed.txt`. A fourth was a fault at 64 bits and is fixed:
  the renderer's unknown-opcode message declared title.c's
  `barrelDisplayListPtr` as upstream's `int` where this fork keeps a
  pointer (`port/fast3d/gfx_interp.inl`, on its own two lines; the
  32-bit object is unchanged).
  Of the 73 harness scripts, 72 pass at every width each offers;
  `test_web_touch.sh` needs the browser toolchain.
  `test_whats_new_game.sh` failed once while two builds shared the tree
  and passed four times alone; why was not traced.
- Converters. The oracle build passes for the ten asset classes on the
  final sources: boot and 20 missions, no file differing (3,633 animation
  tables, 2,521 textures, 512 models, 255 text banks, 63 fonts, 54 setup
  files, 47 collision tiles, 45 backgrounds, 42 audio banks, 21 music
  sequences). The mission smoke at one field a frame passes 20 of 20,
  hidden, on the Windows x64 game and on the 32-bit one (2 min 42 s
  each), and `lp64_census.py compare` finds every mission loading the
  same at both widths.
- Saves across widths. `test_save_widths.sh` passes; the folder each
  width keeps was played by the other width's comparison game (`saves`
  set, `saves-depot`), the two runs identical in `sim`; and in the
  Windows games, hidden, the 32-bit game loaded the `midas.sav` the x64
  game wrote and the x64 game the 32-bit one's, each leaving the file as
  it was. The two files are the same bytes. `lp64_equiv_cases.py`
  accepts upstream 1.1.0's wording of the line that says `eeprom.bin`
  was read (it names the folder now).
- Not checked: `GE_WATCH` at Win64 was not run. Nothing was built with
  clang or on a Mac. CI was not started on the branch.

**Since upstream 1.1.0 (FORK-148, UPS-004 Task 10):** the aarch64
image has SDL3. `scripts/port/lp64-arm64.Dockerfile` builds SDL 3.4.18 from
the pinned source archive, checked against the SHA-256 the other builds
pin, into `/home/dev/sdl3-linux-aarch64`, beside the SDL2 packages it had
(the development images keep both, for the benchmark tools' builds of older
commits). The image was `midas-lp64-arm64-ups` during the merge and is
`midas-lp64-arm64` again.
`harness_widths.sh` names the 64-bit SDL3 prefix by the machine
(`sdl3-linux-x86_64` or `sdl3-linux-aarch64`) and, on a Mac, the checkout's
`build/mac/deps/sdl`; [the 64-bit Linux guide](../scripts/port/linux_64bit.md)
names the image and the prefix. The image was built on the Mac on top of
the existing one (apt's lists, 37.6 MB, and four packages, 368 kB; SDL's
archive copied from the laptop), with the recipe's own SDL3 lines; the
recipe's build from Ubuntu's base image was not run.

Checked in that image, native on an M4 Max (2026-12-29): the gate compiles
447 and 566 files with 0 failed, `narrowing --check` finds none,
`unprototyped --check` the 1 call allowed, and `test_osk_typing.sh` and
`test_start_input.sh` pass at 64 bits. The comparison trees `cmp-a64` and
`cmp-a64-video` build with the 2 and 12 warnings the x86_64 ones have.

The equivalence runner's 38 cases, each run twice, on the 32-bit, x86_64
(the laptop, native in Docker on WSL2) and aarch64 builds, headless, with
video and with video under `--profile all`: every run agrees with itself.
`x64:a64` is identical in `sim`, `gfx` and `snd` under both profiles and in
the headless `sim` (38, 38 and 24 streams). `i686:x64` and `i686:a64`
differ in `stage-jungle` alone, as recorded. In
`scripts/port/lp64_equiv_expected.txt`:
- the six `i686:a64` lines carry the `i686:x64` lines' indexes and pins,
  which `lp64_equiv.py pins` prints from the aarch64 runs: UPS-003 had
  pinned that pair to the streams upstream 1.1.0 changed (its fire cadence
  and its Shoot-Through default) and left this one at `main`'s;
- the libm pairs (`-DGE_COMPARE_LIBM=ON`, the two x86 widths) follow the
  branch's streams: with video the pair lost `stage-dam` and
  `stage-surface2` in `sim`, identical now, and gained `dam-twice` in `sim`
  and `gfx`, `walk` in `gfx` and `stage-jungle` in `snd`; headless it lost
  `dam-twice` and gained `stage-egypt`. The removing runs are the two
  widths of a build with the in-tree `tanf` and libm's `atanf` and `cosf`
  (`lp64_patches/libm-cosf-atanf-scratch.patch` on an export of the
  branch's tree, which since MAC-001 also has Arm's `sinf`, `expf` and
  `powf`): headless and with video they match in all 38 cases but
  `stage-jungle`, in `sim`, `gfx` and `snd`. So libm's `tanf` alone was not
  shown again, as the older lines have it; what was shown is that the
  differences go with libm's maths replaced.
`test_lp64_equiv*.py` (seven files) and `test_lp64_env.py` pass in the
image. The trees and run folders were deleted after the task. FORK-093 has
the Mac's own comparison runs.

On the laptop with these changes: the gate over `gate`, `gate-video` and
`gate-mingw` compiles 447, 566 and 519 files with 0 failed, 0 narrowings,
1 unprototyped call allowed; `lp64_casts.py check` (56 casts in 19 files)
and `lp64_overlays.py check --no-defects` pass; `compare_win32.py commits
HEAD WORKTREE` finds the 32-bit Windows program identical in loaded code
and data.

**UPS-005 Task 5 on the `upstream-1.1.0` branch (2026-12-30):** upstream's
HD Font (`port/src/port_fonts.c`) added five reads for the overlay check,
all `typed` (a float comparator, glyph pixels as bytes, a hash over three
words), and two pointer-only types, `fontset` and `fontpic`, with their row
in [the R11 table](FORK-089/LP64-005-tasks-1-4.md). The overlay check had
also stopped on "the listing repeats a key" during the merge, over the two
files still in conflict, which Git lists more than once; on the committed
branch it lists each site once. The gate over `gate`,
`gate-video` and `gate-mingw` compiles 448, 567 and 520 files with 0 failed.

**UPS-006 Task 5 on the same branch (2026-12-30):** upstream's Input and
sound commit adds one read, `typed`: the text buffer of its saved pad
layouts (`portInputLayoutDelete` in `port/src/input_devrec.c`), so
`test_lp64_overlays.py` pins 351 `stored` sites. Its table of special room
portals, read from the cartridge, replaces this entry's repair of the same
two reads in `src/game/bg.c`. `test_lp64_typed_chraction.c` has the four
special guard ids that `chrResolveId` now takes from the cartridge. The gate
compiles 448, 570 and 523 files with 0 failed. `a64:mac` is identical in all
100 streams with video, once a Mac's tool runs saw no real controller
(`MAC_NO_CONTROLLER` in `scripts/port/lp64_play_run.py`): with one connected
to the Mac, `bunker2` and `walk` drew its buttons and differed.

**UPS-008 Task 4 on the same branch (2026-12-31):** upstream's Gameplay
commit adds nothing for the 64-bit checks to record. The gate compiles 454,
576 and 529 files with 0 failed, and 454 and 576 on aarch64.

The 38 cases were run twice each at both x86 widths, headless, with video
and with video under `--profile all`, and on aarch64 and the Mac under the
default profile. Every run agrees with itself, and **the two widths are
identical in every case, Jungle among them**. Jungle's twelve lines in
`scripts/port/lp64_equiv_expected.txt` are gone. Their cause was the 32-bit
special-portal walk, which ended at the variable after its table and so never
marked Jungle's portals. Upstream's Input and sound commit, merged in UPS-006,
ends the walk at the table's own end at both widths. `main`'s 32-bit game
still has the fault.

The libm pairs were set again: pacing guards' scripts (FORK-148) changes the
simulation of every single-player case, so libm's rounding parts the widths
in other cases and at other ticks. The same commit's ordinary comparison
builds, on the in-tree maths, are what removes each difference.

**UPS-009 Task 6 on the same branch (2026-12-31):** upstream's Co-Op commit
added six pointer casts in `src/game/bondview2.c` that failed at 64 bits, now
mended. The gate compiles 457, 579 and 532 files with 0 failed, and 457 and
579 on aarch64. `scripts/port/lp64_overlays_reviewed.txt` takes eight lines:
seven text strings on Co-Op's watch (`port/src/menu_coopwatch.c`) and the walk
of a teammate's keys (`src/game/bondinv.c`).

`scripts/port/lp64_equiv_cases.py` has a new set, `coop`, with one case at two
players and one at four. With it 40 cases run, twice each. Every
run agrees with itself. i686 and x86_64 are identical in all 40 in state,
pictures and sound, the 38 older ones also without pictures and with
`--profile all`, and so are aarch64 and the Mac under the default profile. The
libm pair differs only as recorded.

The browser's linker refused a call that every other build accepted:
`gunRequestHandWeaponChange` had no prototype in `menu_coopwatch.c`, and
wasm-ld compares a call's signature with the definition's.

Since upstream 1.1.0 (FORK-148, UPS-010, 2027-01-01) upstream's
mirrored arenas (`port/src/level_mirror.c`) have two 64-bit forms.
`portLevelMirrorGdl` counts a room's display list in `sizeof(Gfx)`, not
eight bytes. And the mirror is undone at the next load from the portals'
corners, which are kept in a list of their own (`sCorners`): the room and
portal tables are made anew in the stage's memory at each load here
(`portBgTablesLoad`), so the last level's are gone by then, and upstream's
undo would have written through them. The corners are the level file's own.
