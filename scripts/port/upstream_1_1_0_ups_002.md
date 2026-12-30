# UPS-002: Core on 32-bit Windows

The third milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's second commit, `9b25caee` "Core: 64-bit, SDL3, new save format",
merged on the `upstream-1.1.0` branch and made to work as the 32-bit Windows
game. UPS-003 restores the 64-bit builds and UPS-004 the Mac, Apple TV and
the browser; until then those do not build on the branch.

**Status:** accepted on 2026-12-27; its twelve tasks done on the 32-bit
Windows build on 2026-12-28 ([What was done](#what-was-done)), with the
branch at `d2fc1dbe`. Four faults found by driving the game were fixed
(`ca1d565e`), the owner played that build from its own folder on
2026-12-28 and found it working, and the stage is done on the 32-bit
Windows build. The one fault from that play was closed on 2026-12-30 as the
original game's behaviour (the last block of
[What was done](#what-was-done)). Nothing was built at 64 bits or for
another platform, and CI was not started on the branch.

**One finding changes what this stage is** ([decision 1](#decisions)):
upstream's Core commit leaves out the Options menu, the watch's settings
pages, the on-screen keyboard and the multiplayer set-up menu. Later
commits of the series bring them back. The fork carries its own through.

## What the commit does

327 files: 110 added, 3 deleted, 214 modified; 75,414 lines added and 48,135
removed. In its own words it is "Core: 64-bit, SDL3, new save format". It
also does three things its title does not say.

- **64-bit, upstream's way.** Pointers stay in 32-bit words and memory is
  pinned low (`port_hostptr.h`, `port_widen.h`, `romfile_widen.c`,
  `port/generated/layout64.h`, the pinning in `pcsched.c`). The merge plan's
  decision 2 does not take this design.
- **SDL3.** `gfx_sdl2.cpp` is deleted for `gfx_sdl3.cpp`; input, video and
  sound are rewritten for SDL3, with no SDL2 path.
- **The save file.** `Data/Saves/midas.sav` replaces `eeprom.bin`
  (`port/src/port_save.c`, 672 lines).
- **Files broken up.** Nine files the fork changed heavily are cut into
  many (the table below).
- **N64 paths removed.** Uses of `TARGET_N64` under `src`, `include` and
  `port` fall from 1,212 in 114 files to 112 in 15. The fork has 1,526 in
  125.
- **Stand-ins for what later commits add.** `port/src/port_pending.c` (274
  lines) holds functions that do nothing, "so that every commit links and
  runs"; each later commit takes its own out, and the file is empty at
  upstream's eighth commit.

## What was measured

Measured on 2026-12-27. The trial merge is the branch at `1e4db261` with
`main` at `4691d362` merged in, then `9b25caee`, all in memory
(`git merge-tree`). Counts that sort hunks or map functions come from text
rules and are close, not exact.

**Conflicts.** 120 files: 115 with content conflicts (470 hunks), two added
by both sides (`cmake/mingw-x86_64.cmake`, `port/include/port_options.h`)
and three deleted by one side and changed by the other
(`port/fast3d/gfx_sdl2.cpp` and `port/src/audio_stubs.c`, which upstream
deleted; `.github/workflows/main.yml`, which the fork deleted).

| Where | Hunks | Files |
|---|---|---|
| `src/game` | 266 | 69 |
| `port/src` | 117 | 19 |
| `port/fast3d` | 35 | 6 |
| `CMakeLists.txt` | 11 | 1 |
| Elsewhere | 41 | 20 |

The files with most: `gunfire.c` 28, `gfx_opengl.cpp` 21, `input_pc.c` 21,
`bg.c` 20, `video.c` 18, `bondview2.c` 18, `romdata.c` 14, `front.c` 14,
`stan.c` 13, `pcsched.c` 12, `propobj.c` 12.

| What a hunk is about | Hunks | Files |
|---|---|---|
| 64-bit code on one side or both | 110 | 41 |
| N64 guards upstream removed | 82 | 34 |
| Inside a broken-up file | 79 | 8 |
| A fork feature beside an upstream change | 76 | 36 |
| SDL | 13 | 4 |
| Other | 95 | 53 |

(455 of the 470 were sorted; the rule missed 15.)

**The broken-up files.** The conflict hunks understate these: the fork's
changes sit in text that upstream moved. What has to be put back is the
fork's own difference from the baseline.

| File | Fork hunks | Fork lines added | Where upstream put the code the fork changed |
|---|---|---|---|
| `src/game/front.c` | 253 | 2,263 | 81 hunks still in `front.c`; 9 in `harness_launch.c`; about 120 in menus that are absent at this commit |
| `port/fast3d/gfx_pc.cpp` | 164 | 2,333 | `gfx_interp.inl` 22, `gfx_texture.inl` 17, `gfx_geometry.inl` 12, `gfx_rect.inl` 10, six more `.inl` files; 51 at file scope |
| `port/src/video.c` | 100 | 916 | 38 still in `video.c`; `video_kbm.c` 23, `video_thread.c` 11, `video_text.c` 7 |
| `port/src/input_pc.c` | 94 | 858 | 28 still in `input_pc.c`; `input_mouse.c` 19, `input_kbm.c` 12, `input_layouts.c` 8, `input_names.c` 6 |
| `port/src/main.c` | 72 | 653 | 24 still in `main.c`; 42 in `crash_handlers.c` |
| `src/game/options.c` | 53 | 139 | 31 still in `options.c`; 10 in menus absent at this commit |
| `port/fast3d/gfx_sdl2.cpp` | 53 | 674 | 42 in functions `gfx_sdl3.cpp` still has by the same name |
| `src/game/objecthandler_2.c` | 42 | 88 | 36 still in the file |
| `port/src/libultra_shim.c` | 16 | 111 | 10 still in the file |

847 hunks and 8,035 added lines in all. 118 of the inventory's 148 entries
name one of these files; 17 more name another conflicted file; 13 name
nothing the commit touches.

**What upstream's Core commit lacks.** 325 of the baseline's 5,058 functions
are not defined at `9b25caee`: 209 from `front.c`, 58 from `options.c`, 17
from `input_pc.c`. Stand-ins in `port_pending.c` answer for them.

| Brought back by | Functions | In |
|---|---|---|
| `d3a70df8` Menus (upstream's fifth commit) | 199 | `menu_sheet.c` 84 (the Options sheet), `menu_watch.c` 42 and `menu_watchmouse.c` 15 (the watch's pages), `menu_ppo.c` 35 (per-player options), `menu_osk.c` 14 (the on-screen keyboard), `menu_dialog.c` 9 |
| `3263c03d` Multiplayer (the eighth) | 67 | `menu_mpsetup.c` 65, `menu_mpcheats.c` 2 |
| `002c4b4a` Input and sound (the fourth) | 14 | `input_devrec.c` |
| Never | 45 | 14 from `gfx_pc.cpp`, 5 from `audio_pc.c`, the rest in ones and twos |

Those menu files are 10,696 lines when they arrive at Menus and 3,320 more
at Multiplayer. So a game built from upstream's Core commit has no Options
menu, no settings pages on the watch, no on-screen keyboard and no
multiplayer set-up menu, and the fork's Iron Sights pages have nowhere to
be. The entry points keep their baseline signatures in upstream's headers
(`constructor_menu1C_portsheet`, `portOskTick`, `portWatchDrawRows` and the
others checked), which is what makes decision 1's first choice possible.

**The render thread is one, not two.** The baseline already has it. Upstream
moved it to `port/src/video_thread.c` (393 lines) with SDL3 names, a note
for its crash report, a stop for exit and soft reset. The fork changed it in
place (`video.c`): a busy flag and stall watch (FORK-094), a state barrier,
the play harness's prints, a join before every `exit()` on Windows
(FORK-132), and off in the browser and under lockstep. Both define the same
symbols, so they cannot both be kept.

**Crash reports are two things that can both stay.** Upstream moved the
baseline's handlers out of `main.c` into `crash_handlers.c` (959 lines) and
added a local report (`crash_report.c`, 595 lines): one file a crash in
`Data/Logs`, 30 kept, holding the build, the level, the cause, named frames,
all of `midas.ini` and the last log lines. Nothing is sent. The fork's
Sentry reporting (FORK-030, FORK-094) sends a stack-only event with the
player's consent and installs over the same handlers. Taken unedited,
upstream's file breaks Sentry in four places: signal handlers at Win64 that
exit before any filter runs, a stack walk that alters the context Sentry
reads, a watchdog that exits without reporting the stall, and a filter
`portCrashInit` can no longer name.

**The save file is text.** `midas.sav` is an INI file: `[save] version`,
then four folders with each mission's best time. It holds times up to 3,599
seconds where the 512-byte EEPROM image stops at 1,023, and records the
image has no place for. It is rewritten whole on every save, through a
`.tmp` and a `.bak`. The first start without it reads `eeprom.bin` the old
way and writes `midas.sav`; `eeprom.bin` is kept and never written again.
A file that opens but does not parse loads as four empty folders, and the
next save replaces it; the `.bak` is never read.

| Fork feature | Follows by | Stage |
|---|---|---|
| Backup, restore and transfer (FORK-034) | Format: an exact 512-byte check and a list of names | UPS-002 |
| Mission records, headshots, reinforcement records, the HUD's best time | Meaning: they treat 1,023 as the cap | UPS-002 |
| The fork's folder hooks in `file.c` and `file2.c` | By hand, beside upstream's | UPS-002 |
| The updater, packaging, shader recording, Rumble Lab | Name only | UPS-002 |
| Width test and the equivalence runner | Format: a byte-equal `eeprom.bin` | UPS-003 |
| Browser storage; the Apple TV store | Format and name | UPS-004 |

**Upstream's 64-bit layer is inert at 32 bits.** Its switch is the
compiler's pointer width. At 32 bits `PORT_WIDEN` and `PORT_PIN64` are 0,
`romfile_widen.c` compiles to three empty functions, and 141 of the layer's
149 uses sit inside width conditionals. `Gfx` is 8 bytes either way.
`IS_64_BIT` is the same macro on both sides, so in the fork's 64-bit builds
upstream's 13 pinned-memory branches would turn on beside the fork's
converters: UPS-003's work, and the reason no 64-bit build is made here.

**SDL3 for the Windows build.** Upstream uses SDL's prebuilt MinGW archive
at 3.4.18, unpacked beside the toolchain, as the fork does SDL2 2.30.11
today. About 45 fork places name SDL2 for the Windows build, its package and
its tools (`CMakeLists.txt`, the `Dockerfile`, `worktree_build.py`, the
packagers, the benchmark and audit tools, the release workflow). 15 fork
files that the Windows game compiles call SDL, at 287 places; the heaviest
are `port_baked_trace.c` 55, `weapon_cache.cpp` 51, `port_update_ui.c` 37,
`port_rom_setup.cpp` 36, `port_trigger_sdl.c` 35 and `save_transfer.cpp`
23. Calls that returned 0 for success return `true` in SDL3, so each test of
a result is read, not renamed.

**Checks that name the broken-up files.** `settings_placement.py` and
`settings_reset.py` read `front.c`; 92 of the 1,710 lines of
`lp64_overlays_reviewed.txt` and 10 of the 32 of
`web_asyncify_reviewed.txt` name them; `gfx_pc.cpp` holds 14 PERF markers
and `gfx_sdl2.cpp` 5; the file-length baselines name eight of them. There
are 72 shell and 106 Python harnesses, and how many stop compiling is not
known until the first build.

**Not measured.** How many harnesses fail. Whether upstream's new
memory scan, which stops at 2 GB, suits the fork's 32-bit game. What the
merged game costs a frame. Whether Sentry's handlers call the earlier ones
after a capture on Linux and the Mac.

## Decisions

1 to 5 are the owner's, accepted as recommended on 2026-12-27. The rest
are the builder's, written down so that the owner can change one.

1. **The menus upstream's commit lacks.** Three ways; the first is taken,
   and its trial passed (Task 3).
   - **Carry the fork's present menus through.** The fork's own code for
     the Options sheet, the watch's pages, per-player options, the
     on-screen keyboard, the dialogs and the multiplayer set-up menu (the
     baseline's with the fork's changes) moves out of the fork's `front.c`
     and `options.c` into one fork file, takes the place of upstream's
     stand-ins, and is deleted when upstream's own files arrive at UPS-007
     and UPS-010, where the fork's rows are put on them. The game is whole
     at every stage, and the settings checks, the pool stress, the audits
     and the owner's play keep working. Its price is carrying about 11,000
     lines of old menu code through four stages. Whether it compiles against
     upstream's headers is not known, so Task 3 tries it first, for one
     session.
   - **Park them.** The branch's game has no Options menu, watch pages,
     on-screen keyboard or multiplayer set-up until UPS-007 and UPS-010;
     settings are changed in `midas.ini`. Cheapest. The settings checks
     would have to read parked text, the Apple TV and browser stages would
     be checked without their menus, and the owner would play for five
     stages without them. The fallback if the first way fails its trial,
     and then asked of the owner again.
   - **Take upstream's Rendering, Input and Menus commits on 32-bit Windows
     before the 64-bit and platform stages.** Reopens the merge plan's
     decision 7. Not recommended: three more commits would be carried
     before any 64-bit build is checked.
2. **Where the owner plays the branch's game.** In a folder of its own with
   a copy of the saves, never over the main `IronSights.exe`
   (recommended). The first start writes `midas.sav` and stops writing
   `eeprom.bin`, so a game installed over the main one would split the
   owner's progress between two files. This sets aside, for this branch
   only, the usual way of testing a build (`worktree_build.py --install`).
3. **A damaged save.** Upstream loads a `midas.sav` that does not parse as
   four empty folders and overwrites it at the next save. Recommended: a
   small fork addition, in a file of its own, that sets such a file aside
   and reads the `.bak`, since a player's whole progress is at stake. Not
   recommended: upstream's behaviour as written.
4. **Crash reports: both.** Upstream's local report file is taken, and the
   fork's Sentry reporting is put back on `crash_handlers.c` with its four
   changes, installed after upstream's handlers as today. Nothing of
   upstream's report is sent anywhere: Sentry keeps its stack-only event.
   The fork's single `Data/Logs/crash.log` gives way to upstream's dated
   files. Upstream's report names frames from fixed addresses, so on the
   64-bit builds, which load at a random base, frames stay unnamed until
   UPS-003 subtracts the base.
5. **Downloads.** The stage needs SDL's MinGW development archive,
   `SDL3-devel-3.4.18-mingw.tar.gz` from SDL's release page (upstream pins
   its SHA-1, `b3ff857db027b77c2e046902a136fa2c42da5283`), and, for Pose
   Lab and Rumble Lab, the SDL3 backend file of the vendored interface
   library at the vendored version. The builder asks before each.
6. **The render thread is upstream's file** with the fork's five additions
   put back. Both exit joins are kept, the fork's before every `exit()` on
   Windows and upstream's three; each is safe to call twice. Upstream's
   crash note and the fork's stall watch are both kept: they tell two
   different reports which thread is the renderer.
7. **The merge commit links and starts.** It takes upstream's version of
   each broken-up file. A fork function that lived in one and is called
   from elsewhere gets a stand-in in `port/src/ups_pending.c`, as upstream
   did for its own series, and the commit that puts a feature back takes
   its stand-ins out. The stage is not done while that file exists.
8. **A ledger of what is put back.** `scripts/port/upstream_putback.tsv`,
   on the branch: one row for each of the 847 fork hunks, with its file,
   its function, where the code is now, the inventory entries its text
   names, and its state: pending, back (with the commit), not needed (with
   the reason: upstream did the same, or removed what it changed), carried
   (in the game in the fork's own menu file, with the stage that moves it
   onto upstream's), or parked for a named stage. A small tool makes it from the fork's
   difference from the baseline and checks it. The stage is not done while
   a row is pending.
9. **64-bit code in this stage.** Where a conflict has upstream's pinned
   branch and the fork's widened one, the fork's 64-bit branch and
   upstream's 32-bit code are kept, and the place is listed for UPS-003.
   `Gwords` keeps the fork's `uintptr_t`, which is upstream's `uint32_t` at
   32 bits; upstream's assertion that `Gfx` is 8 bytes is kept for 32-bit
   builds only. Upstream's widening and pinning files stay in the tree as
   written, inert here; UPS-003 decides each. `GE_POINTER_BITS` stays the
   fork's option and sets upstream's `GE_32BIT` from it. No 64-bit build is
   made or checked.
10. **N64 guards.** Upstream's removals are taken. A guard the fork added in
    its own code stays.
11. **SDL3 in this stage** covers what the Windows game, its package and
    this stage's tools need. Files only the Mac, Apple TV, Linux or the
    browser compile, and the release workflow, wait for their stages.
12. **`main` is merged into the branch** at the start and after each group
    of tasks, not continuously. A change `main` made to a broken-up file in
    between is put back by hand and gets its ledger row.
13. **Nothing lands and nothing is announced.** No `WHATS_NEW.md` line is
    written on the branch; the list under
    [For the landing](#for-the-landing) collects what players will see.

## Tasks

Each ends with the 32-bit Windows game built from the branch's own tree and
started hidden to the title screen, and with the ledger and this plan's
record brought up to date.

1. **Ready the branch.** Merge `main`. Make the ledger and its tool from the
   fork's difference from the baseline.
2. **SDL3 for the build.** With the owner's yes, the MinGW archive, checked
   against upstream's SHA-1 and recorded with a SHA-256; the `Dockerfile`,
   `CMakeLists.txt` and `worktree_build.py` for 32-bit Windows.
3. **Try the carried menus** (decision 1), on a scratch branch: upstream's
   Core commit's menu headers with the fork's menu code beside them. One
   session. It either compiles with changes that can be listed, or the
   owner is asked to choose between parking and reordering.
4. **The merge.** `9b25caee` as one merge commit: the 391 hunks outside the
   broken-up files settled one by one (decisions 9 and 10 cover 192 of
   them), upstream's version of the nine files, the stand-ins of decision
   7, and the carried menus if Task 3 passed. It builds, links and reaches
   the title screen.
5. **The window and the renderer.** The fork's changes to `gfx_sdl2.cpp` on
   `gfx_sdl3.cpp` (hidden window, HDR Output on Windows, screenshots, the
   lab's panels' hooks); `gfx_pc.cpp`'s on the `.inl` files with their PERF
   markers; the render thread and the rest of `video.c`.
6. **Input.** `input_pc.c`'s changes on upstream's input files; adaptive
   triggers and Reload Feel on SDL3's gamepad calls.
7. **Start-up, crashes and the save.** `main.c`, Sentry on
   `crash_handlers.c`, `libultra_shim.c`, `objecthandler_2.c`; the save
   file with backup, restore and transfer, the mission records and
   decision 3.
8. **Menus and options.** What remains of `front.c` and `options.c`; the
   carried menus or the parked list.
9. **The fork's own files on SDL3:** the 15 files, with every result test
   read.
10. **The tools that follow:** the packager and the benchmark, audit and
    gallery tools that copy `SDL2.dll` or name a moved file; the settings
    checks; the file-length baselines; the PERF marker check. Pose Lab and
    Rumble Lab last, with their self-tests.
11. **Verify,** as below, and hand the game to the owner to play.
12. **Record:** this plan, the merge plan's status table, FORK-148, and
    each inventory entry whose sources moved.

The owner hears at the end of Tasks 3, 4, 8 and 11, and whenever a
[stop](#stops) is met.

## Verification

Of the merge plan's ten items this stage meets five; the others belong to
UPS-003 (the 64-bit gate, the mission smoke and play sets, the equivalence
runner) and UPS-004 (the browser, the Mac and Apple TV).

- **The build.** The 32-bit Windows game from the branch's own tree, in the
  container, with no new warning class.
- **The ledger** has no pending row and `ups_pending.c` is gone.
- **Harnesses** at the 32-bit width, for code the Windows game compiles.
  One that cannot pass until a later stage is listed with its stage, not
  switched off.
- **The checks:** settings placement and reset, fair play, pool stress
  settings, the inventory, the PERF markers, the arm contracts' ROM-free
  regressions, Pose Lab's tests.
- **Pictures.** The hand gallery from `main`'s build and from the branch's,
  on this machine, and every changed cell looked at. Upstream changed
  `gunfire.c` and `bondview2.c`, where the hands are drawn, so changed
  cells are expected and each is traced to its cause.
- **Cost.** A smoke benchmark and a profile of `main`'s build and the
  branch's in one hidden session, and the browser is not measured here. A
  cost beyond the runs' range is traced to upstream's code or the fork's
  before anything is done about it.
- **Loads and pools.** `late_load_audit.py` over every stage against
  `main`'s report; `pool_stress.py` for ten minutes; `audit_buffers.py`.
- **Sound** is recorded, not judged by ear alone: `GE_AUDIO_CAPTURE` on
  `main`'s build and the branch's over the same route.
- **The save.** On copies only: a first start that imports an `eeprom.bin`,
  a second start that reads `midas.sav`, a backup and a restore of each
  kind, and a damaged file.
- **The owner plays** the game from its own folder (decision 2): a mission
  through, the menus, a controller, a suspend point, and what the owner
  chooses besides.

Not checked here: multiplayer with more than one player, anything at 64
bits, any other platform, and CI, whose jobs build the widths and platforms
this stage leaves broken. The standards check still runs on each push.

## Stops

The builder stops and asks the owner when:

- the carried menus fail their trial (decision 1);
- a fork feature cannot be put back without changing a first-person hand,
  arm or wardrobe contract, or a picture the owner has approved;
- putting a feature back would need a change to upstream's new code large
  enough that upstream's later commits would conflict with it;
- upstream's code, with nothing of the fork's in the way, costs more per
  frame or loads later than `main` does, beyond the runs' range;
- a fork feature and an upstream one turn out to do the same job and are
  not in the merge plan's table.

## Estimate

About 30 working sessions, and it could be 20 to 45. This is a guess: the
only earlier baseline advance was eight files in a day, and UPS-001, with
seven conflicted files, took one session with its checks. It rests on a
session settling 30 to 60 hunks when each is read and built: 470 conflict
hunks, 847 to put back, the 15 SDL files, the menus and the verification.
The first figure worth trusting comes at the end of Task 4, when the game
first builds, and the builder gives a new one then and after Task 5.

## For the landing

What players will see from this commit, kept here for UPS-011's
`WHATS_NEW.md` lines; nothing is written there before the branch lands.

- The save moves to `Data/Saves/midas.sav`, and a game from before the
  update cannot read it; `eeprom.bin` is kept as it was.
- Best times above 17:03 are kept exactly.
- A save file the game cannot read is kept as `midas.sav.damaged` and the
  last backup is loaded, where the game would have started over.
- A crash writes a dated report in `Data/Logs`, 30 kept, in place of
  `crash.log`.
- The game runs on SDL3, and `SDL3.dll` replaces `SDL2.dll` beside it.
- A mission takes up to a fifth of a second longer to load (upstream's
  measure of shared floors), if it is still so at the landing.

## What was done

**Accepted on 2026-12-27** as drafted, with the recommendations of
decisions 1 to 5 (the owner's "Do step 6" on the plan).

**Tasks 1 to 3, 2026-12-27.** Four commits on the branch, pushed. Nothing of
upstream's Core commit is merged yet.

| Commit | What |
|---|---|
| `dcaf044e` | `main` (`53f52220`) merged in: 14 commits, no conflict |
| `7452b7ce` | The put-back ledger and its tool |
| `0e4645d7` | SDL3's MinGW package in the build image |
| `ccfd4bc2` | The tool tells a prototype from a definition; a row can be carried |

**Task 1, the ledger.** `scripts/port/upstream_putback.tsv` has 847 rows,
all pending, from the nine files at `dcaf044e`. By where upstream's Core
commit has the function a row sits in: 543 defined there, 143 at file
scope, 134 absent there and defined by a later commit, 27 absent upstream.
247 rows name an inventory entry in their own text.
`scripts/port/upstream_putback.py` makes it, adds rows for what `main`
changes later, and checks it (`--done` for a stage, `--final` for the end
of the merge); `test_upstream_putback.py`, nine tests, is named in the
release workflow.

**Task 2, SDL3 for the build.** With the owner's yes,
`SDL3-devel-3.4.18-mingw.tar.gz`: 5,294,572 bytes, SHA-1 as upstream pins,
SHA-256 `049b9dd711e3fb3f8d84feb998dfec54a75e17cf539c4a80ff4d058d839771cf`
as GitHub lists. It is unpacked in the worktree's ignored
`third_party/SDL3-3.4.18`, where upstream's `CMakeLists.txt` looks first.
The container's i686 MinGW (GCC 13) compiled, linked and ran a small
program against it, which reported 3.4.18 compiled and linked. The
`Dockerfile` has upstream's own step for the package, beside SDL2's.

- Not done: the image was not rebuilt, so that step has not run here.
- Changed from the plan: `CMakeLists.txt` and `worktree_build.py` move to
  Task 4. The branch compiles SDL2 code until the merge, and pointing its
  build at SDL3 before then would only break it.

**Task 3, the carried menus: the trial passed.** Decision 1 stands at its
first way, and the owner is not asked again.

Upstream's Core commit was exported unchanged into a scratch tree and built
for 32-bit Windows in the container (about 85 seconds; it needs
`-DGE_VIDEO=ON` and the locally extracted `assets`). Then `front.c` and
`options.c` were added a second time as two new files, with every function
upstream's Core commit defines taken out of them, and the stand-ins those
files now answer for were taken out of `port_pending.c`. This was done
twice: with the baseline's two files, and with the fork's at `dcaf044e`.

| | Baseline's menu code | The fork's |
|---|---|---|
| Functions carried (`front.c` + `options.c`) | 209 + 58 | 246 + 58 |
| Lines of the two files, as cut | 13,827 | 15,538 |
| Compile errors against upstream's headers | 0 | 2 |
| File-scope objects then defined twice | 180 | 180 |
| Carried functions the rest of the game calls, `static` today | 28 | 28 |
| Size checks on a table defined elsewhere | 1 | 1 |
| Fork functions called that live in other fork files | none | 21 |
| Stand-ins taken out of `port_pending.c` (of 132) | 67 | 67 |

- **The changes that made each link** are mechanical: the 180 objects
  become declarations of upstream's definitions (33 are arrays that lose
  their size in the declaration), the 28 functions lose `static` (upstream's
  `menu_internal.h` already declares them), and the one size check moves
  beside its table.
- **The fork's two compile errors are not about menus.** Both are the
  fork's 64-bit changes to shared headers, which decision 9 keeps:
  `ptr_menu_videobuffer` is a pointer in the fork's `front.h`, and
  `WATCH_MODEL_SCALE` is the fork's name in `bondview.h`.
- **The 21 fork functions** are 12 in files only the fork has
  (`port_settings_reset.c` 4, `port_crosshair.c` 3, `port_menu_rows.c` 2,
  `port_whats_new.c`, `port_hd_download.c`, `about.cpp`), 2 in
  `port_watchpages.c`, 2 in `input_pc.c`, which Task 6 puts back, and 5
  whose file the search did not find; all are fork names. The merged tree
  has them; the scratch tree got stand-ins that do nothing.
- **Both builds ran:** hidden, silent, in a folder of their own, 620 frames
  with upstream's menu harness opening the Options sheet
  (`GE_MENU=gameplay`), ending with exit code 0. The picture at frame 400
  shows the sheet's Gameplay section with its three pages. That page looks
  the same from the baseline's code and the fork's, so for the fork's code
  the picture shows that it runs, not that its rows are right.
- **Two statics are shared:** `port_filesel_btn_bound` and
  `port_filesel_options_selected` are used by carried functions and by
  functions upstream kept in `front.c`, so they need one definition there:
  two changes to upstream's file. Eight other statics exist on both sides
  and are used on one only.
- **For the ledger:** 134 rows sit in carried functions, 121 of
  `front.c`'s 253 and 13 of `options.c`'s 53, with 1,146 added lines. They
  become `carried`, each naming the stage that moves it onto upstream's
  file.

Not shown by the trial: the carried menus with the fork's other files in
place, which needs the merge; any page but the Gameplay section; the
on-screen keyboard, the watch's pages, the dialogs and the multiplayer
set-up menu, which compile and link but were not opened; any input in
them. Upstream's Core commit with nothing added was built, not run.

Found on the way:

- The carried files are larger than the 11,000 lines this plan guessed:
  the cut keeps all of `front.c`'s file-scope tables, of which upstream's
  kept functions use some. Task 4 trims what the carried code does not use.
- Upstream's Core commit has the menu, picture and frame switches the
  fork's harnesses use (`GE_MENU`, `GE_SHOT`, `GE_FRAMES`, `GE_ROM`), and
  shows its window at one line of `gfx_sdl3.cpp`. The fork's hidden window
  (`GE_WINDOW_HIDDEN`) goes back there; the trial did it in one line.
- The ledger tool took a prototype with a comment after it for a
  definition, so `portWatchWheelScroll` was first left out of the carried
  code. Fixed in `ccfd4bc2`, with a test; 23 rows name a different place.
- The estimate of two to four minutes for building upstream's commit was
  high: 85 seconds over three starts, two of them stopped by a missing
  switch and the missing assets.

The scratch tree, its builds and pictures, and the downloaded archive are
deleted; the unpacked SDL3 package stays in the worktree for Task 4. The
scripts that made the cut were scratch and are not in the repository; Task
4 makes the cut again on the merged tree.

**Task 4, 2026-12-27.** Upstream's Core commit is merged on the branch:
merge commit `0be4ad3b`, pushed, with parents `27b7e250` (the branch with
`main`'s `f79f78b6` merged in) and `9b25caee`. 341 files differ from the
branch before it. The 32-bit Windows game builds, links and starts.

What the merged tree is:

- **The broken-up files are upstream's text:** the eight that survive
  (`front.c`, `gfx_pc.cpp`, `input_pc.c`, `video.c`, `options.c`, `main.c`,
  `libultra_shim.c`, `objecthandler_2.c`) and `gfx_roomcache.inl`.
  `gfx_sdl2.cpp` is deleted; `gfx_sdl3.cpp` is upstream's with the fork's
  hidden window (`GE_WINDOW_HIDDEN`) at its one line. The fork's changes to
  them are the ledger's rows: of 847, 649 pending, 194 carried, 4 back. The
  four were read by hand; a row of one `#endif` matches anywhere and was
  not counted.
- **The carried menus** (decision 1) are `src/game/ups_menus_front.c`,
  11,708 lines and 246 functions, and `src/game/ups_menus_options.c`, 3,828
  lines and 58. `port/src/port_pending.c` is upstream's less the 67
  stand-ins the carried code replaces. 179 objects both files define are
  `extern` in the carried files and 28 functions lost their `static`. Four
  names in `front.h` have upstream's 32-bit types.
- **The fork's files that call SDL2 are left out of the build** by a CMake
  switch, `GE_UPS_SDL2_PENDING`, on for a desktop build with video:
  `about.cpp`, `weapon_cache.cpp`, `weapon_worker.cpp`, the DXGI HDR
  target, `port_baked_trace.c`, `port_trigger_sdl.c`,
  `port_whats_new_ui.c`, `port_ra_site.c`, and the save-transfer, ROM-setup
  and updater blocks. What they define has stand-ins that do nothing in
  `port/src/ups_pending.c` and `port/fast3d/ups_pending_gfx.cpp`, with the
  fork functions upstream's files no longer hold (decision 7). Both files
  say that UPS-002 is not done while they exist.
- **The fork's three display-list commands have new numbers.** Hit marker,
  HUD vector and weapon export were `0x4d` to `0x4f`; upstream 1.1.0 gave
  those to its own three. The fork's are `0x70` to `0x72`
  (`gbiex_compat.h`, `port_hud.c`, `port_weapon_export.c`, `gunfire.c`,
  `test_hud_vector.inl`), and upstream's interpreter steps over them until
  Task 5 puts their handlers back: no hit marker, HUD vector shape or
  weapon icon capture is drawn meanwhile.
- **Key actions:** the fork's follow upstream's 28 in `PORT_ACTIONS`, so
  their numbers changed, and `PORT_BIND_MAX` is 64 where upstream has 32.
- **The build:** `CMakeLists.txt` finds SDL3 by `SDL3_MINGW_ROOT` and sets
  upstream's `GE_32BIT` from `GE_POINTER_BITS`; `worktree_build.py` mirrors
  the SDL3 root and installs `SDL3.dll`. Only upstream's copy of `puff()`
  is built. The Apple and tvOS branches still name SDL2.

Changed from this plan:

- `CMakeLists.txt` and `worktree_build.py` moved here from Task 2.
- Where upstream moved or replaced code and the fork's change there was
  for 64 bits only, upstream's was taken and the place listed for UPS-003.
  Decision 9 had the fork's 64-bit branch kept at every such conflict.
- The SDL2 switch and its stand-in files extend decision 7 from functions
  to whole files, until Task 9.
- The eight broken-up files were first kept as Git merged them. The first
  compile, 2,221 errors, showed half-merged code, and they were replaced by
  upstream's whole files, as Task 4 says.
- Two settings checks hold three findings until Task 8
  (`MERGE_HELD` in `settings_placement.py` and `settings_reset.py`): Skip
  Intro (FORK-121) is now also on upstream's watch page Tweaks, and
  upstream's new watch pages Fixes and Tweaks have no reset section. Each
  held finding is printed at every run and fails the check when it stops
  occurring. The owner can reject this; the other way is to do that part of
  Task 8 first.
- File-length baseline lines cover upstream's long new files and the two
  carried files; 11 inventory links to `gfx_sdl2.cpp` point at
  `gfx_sdl3.cpp`.

Checks, all on the 32-bit Windows build from the branch's own tree:

- **Build and link:** exit 0, no error, no symbol defined twice or
  missing. A full build took about three minutes, a changed file one.
- **Hidden, silent runs** from a folder of their own with a new
  `midas.ini`: 900, 3,600, 4,800 and 8,400 frames, each ending at the frame
  limit with exit code 0 and its pool peaks printed.
- **Pictures:** the Nintendo logo, the Rare logo, the gunbarrel and Bond's
  walk draw as they should. In the cast intro the names draw and the
  characters are stretched horizontal bands. Upstream's own `9b25caee`,
  built unchanged in a scratch tree but for the hidden window's line, draws
  the same bands at the same frames: it is upstream's state at this commit
  and not the merge's. Whether a later commit of upstream's mends it was
  not looked up.
- **Menus** (`GE_MENU`): the file select draws as upstream's does; the
  Options folder draws from the carried code, Iron Sights its fourth
  row. No row was opened and no input was sent.
- **Two faults found by running and fixed:** the fork's key actions fired
  by themselves (tone mapping, the Graphics keys, a suspend slot), because
  the poll read past upstream's 32 binding slots; and the file select
  stopped on "Unknown GBI opcode 0x3f", the command numbers above.
- **Harnesses and checks:** `test_hud.sh` in the container,
  `test_worktree_build.py`, `test_settings_placement.py`,
  `test_settings_reset.py`, `test_upstream_putback.py` and the ledger's
  check pass; the worktree's pre-commit hook passes on the merge.

Not verified, and not claimed:

- No 64-bit, browser, Linux, macOS or Apple TV build was made; the Apple
  and tvOS branches of the merged `CMakeLists.txt` still name SDL2. CI was
  not started on the branch for this commit.
- The other harnesses were not run. Many compile a broken-up file or one
  of the files left out and are expected to fail until Tasks 5 to 10.
- No mission was loaded, nothing was played, no sound was heard, and the
  title screen after the cast was not captured: the last picture, at drawn
  frame 4,800 of an 8,400-frame run, is still the cast.
- The PERF marker check passes at 38 markers because it counts what is
  there; the fork's 14 in `gfx_pc.cpp` are gone with that file's text and
  come back with Task 5.
- 19 inventory entries still name `gfx_sdl2.cpp` in their prose.

What the merge left for later is on [its own page](upstream_1_1_0_ups_002_lists.md):
27 places where the two 64-bit designs meet, for UPS-003, and 26 notes on
features both sides built, on what does nothing until it is put back (the
fork's shader text for MSDF fonts and the browser, the browser's audio, the
mip and X-ray switches) and on what is unsure.

The run folders, the scratch tree of upstream's commit and the pictures are
deleted. The unpacked SDL3 package stays in the worktree for the build.

**Task 5, 2026-12-27.** The fork's changes to the window, the renderer
and the video files are back on upstream's files: commit `fdb9d356` on the
branch, pushed, over a merge of `main`'s `dd41476d` (`42bf8c6b`). The
32-bit Windows game builds with no warning and now draws a mission.

What was put back:

- **The ledger's three files, 317 rows:** `gfx_pc.cpp` 164, `video.c` 100,
  `gfx_sdl2.cpp` 53. 314 are back and 3 are not needed (a blank line; the
  macOS-only high-density guard, which upstream now sets on every
  platform; the screenshot's row repack, which upstream's own loop does).
  The ledger stands at 332 pending, 318 back, 3 not needed, 194 carried.
- **203 rows were placed by a tool** written for the task. It takes each
  fork change with the baseline lines around it, and applies it where
  those lines are found once in upstream's files and once in the
  baseline: 114 of `gfx_pc.cpp`'s, 70 of `video.c`'s, 19 of
  `gfx_sdl2.cpp`'s. 21 of the 203 rested on one line of context each
  side; they were not read one by one.
- **111 rows were settled by hand,** by four helpers working on separate
  files, each reporting a line a row. Where upstream had changed the
  code around a change, the change was fitted to upstream's form; the
  ones that are judgments are listed on
  [the lists page](upstream_1_1_0_ups_002_lists.md#added-by-task-5).
- **`gfx_sdl3.cpp`** has the fork's code on SDL3's names: atomics,
  window properties in place of `SDL_SysWMinfo`, the two-call fullscreen
  with `SDL_SyncWindow`, key and modifier names, window events as a
  range. `video_thread.c` and `video_kbm.c` had three SDL2 names in
  placed lines, renamed.
- **`gfx_hdr_dxgi.cpp`** (HDR Output on Windows) is on SDL3 and back in
  the build; its six stand-ins are gone.
- **The fork's shader text** is back in upstream's `gfx_cc_glsl.cpp`: the
  Enhanced font's MSDF branch, the border sampler of the browser and
  Apple TV, their precision lines and GLSL ES's `float()`. Each is
  written only for the build or the draw that asks for it.
- **Stand-ins removed:** `port/fast3d/ups_pending_gfx.cpp` is deleted, and
  `ups_pending.c` lost `portRenderStateBarrier`, `gfx_memstats` and
  `ge_mip_active`.
- **The three display-list commands** (hit marker, HUD vector, weapon
  export, `0x70` to `0x72`) have their handlers back; the step-over of
  Task 4 is gone.
- **PERF markers:** the 14 of `gfx_pc.cpp` and the 5 of `gfx_sdl2.cpp` are
  back with their code, the same in number (3 in `gfx_pc.cpp`, 1 in
  `gfx_pc_internal.h`, 6 in `gfx_tri.inl`, 2 in `gfx_rect.inl`, 2 in
  `gfx_texture.inl`, 5 in `gfx_sdl3.cpp`), and one of `gfx_opengl.cpp`'s
  four moved to `gfx_cc_glsl.cpp`. FORK-130 and FORK-123 name the new
  files on the branch.

Two corrections to Task 4's record:

- **`gfx_roomcache.inl` had lost the fork's changes.** It is not one of
  the nine files, so it has no ledger rows, and the merge took upstream's
  text for it. A three-way merge of the baseline, the fork and upstream
  put them back, with one conflict at the sampler call.
- **The cast intro's bands were a stand-in of upstream's, and so was a
  black mission.** Upstream's Core commit stands in for its Co-Op view
  layout with functions that return 0. `portCoopPartShape` multiplies the
  3D's width, so 0 drew every 3D scene of the intro as bands; and
  `lv.c` draws `portPassPlayerCount()` players, so 0 drew no mission at
  all. In `port_pending.c` those now give what the baseline asked at the
  same places: 1 for the shape, `getPlayerCount()` for the three counts
  and `get_cur_playernum()` for the slot. Upstream's Co-Op commit deletes
  the lines. This changes a file of upstream's; the owner can reverse it,
  at the price of no mission being drawn until that commit.

Changed from this plan:

- `LoadedTexture` keeps `raw_tex_metadata`'s width and height, which
  upstream removed and the fork's generated HUD images use.
- Two checks follow the code to its new files, ahead of Task 10:
  `test_glyph_border.py` reads the frontend's files and
  `gfx_combiner.inl`, and `test_enhanced_fonts.sh` reads `gfx_rect.inl`.
- `video_thread.c`, 393 lines as upstream's and 648 with the fork's render
  thread code, has a file-length baseline line.
- The inventory's FORK-130 and FORK-123 were edited on the branch, a
  closing paragraph each, so that the marker check passes there.

Checks, all on the 32-bit Windows build from the branch's own tree, hidden
and silent, from a folder of their own with a new `midas.ini`:

- **Build and link:** exit 0, no warning. The first build after the
  put-back had five errors, at the two members upstream removed from the
  texture record and a local copy of its flags.
- **Intro, 8,400 frames:** the logos, the gunbarrel, the cast with its
  characters whole, and a demo mission in its 4:3 frame.
- **Menus:** the file select and the carried Options folder draw as in
  Task 4.
- **Dam and Facility,** started by `GE_STAGE` for 2,400 frames each: the
  level, the sky, the gun and hand, the fork's HUD (health arcs, hints,
  weapon row, ammunition) draw. `GE_GLSHADOW_CHECK=1` reported 0
  mismatches in both (208,279 and 59,743 queries answered from memory).
  Neither logged a late load, in a folder where earlier runs had recorded
  their shaders; the late-load audit was not run.
- **Harnesses and checks:** `test_hud.sh` and `test_enhanced_fonts.sh` in
  the container, `test_glyph_border.py`, `test_perf_markers.py`,
  `test_upstream_putback.py`, `test_settings_placement.py`,
  `test_settings_reset.py`, `perf_markers.py` (58 markers in 25 files),
  the ledger's check and the worktree's pre-commit hook pass.

Not verified, and not claimed:

- **Nothing was timed.** The render performance rule asks for a smoke
  benchmark and a profile of a change to the triangle, draw and shader
  paths; this task changes all three and ran none. Task 11 measures the
  stage against `main`'s game.
- **No picture was compared with `main`'s game.** A copy of the main
  executable on the same Dam route plays the mission's intro where the
  branch skips it, so the frames do not match. What is said above is
  that the scenes look right, not that they are the same.
- No hit marker, tracer, weapon icon, glass, X-ray, HD pack, Enhanced
  font or HDR Output was drawn in a run; no row of a menu was opened, no
  input was sent and no sound was heard.
- The code under `__APPLE__`, tvOS and `__EMSCRIPTEN__` in
  `gfx_sdl3.cpp`, the video files and `gfx_cc_glsl.cpp` was not compiled:
  no 64-bit, browser, Linux, macOS or Apple TV build was made. One Apple
  function, `videoMacSystemExercise`, still uses SDL2's window info.
- The late-load audit, the hand gallery review and the other harnesses
  were not run. CI was not started on the branch.

The estimate given at the start, several hours, was too high for the
placing by hand: three of the four helpers reported 10 to 12 minutes each.

The run folders, the copy of the main executable and the pictures are
deleted. The unpacked SDL3 package stays in the worktree for the build.

**Tasks 6 to 8, 2026-12-27.** The rest of the fork's changes to the files
upstream broke up are back on upstream's files, on the branch as
`cc0e0850`, pushed, after `main` (`c2dbe0ac`) was merged in as `721966a5`.
The 32-bit Windows game builds with no warning, starts hidden and draws
the file select, the Options folder and two missions.

The ledger's last 332 pending rows, the changes to `input_pc.c`, `main.c`,
`libultra_shim.c`, `objecthandler_2.c`, `front.c` and `options.c`, are
settled: 287 back, 10 not needed and 35 parked. The placing tool put 203
in place by their surrounding lines; seven of those came out again (below).
Four helpers placed the other 129 by hand, reading each against upstream's
code and moving SDL2 names to SDL3. The ledger now reads 847 rows: 605
back, 13 not needed, 194 carried, 35 parked, none pending.

- **Parked for UPS-003, 35 rows.** 28 are lines of the crash handler that
  upstream rewrote with its own address types, 64-bit stack walk and stack
  sampling; the fork's Win64 form of them meets upstream's there. Two are
  comments on the model loader's 64-bit path. Five are pointer types in
  `front.c` (`ptr_menu_videobuffer`, `frontPrintText`, two of
  `display_aligned_white_text_to_screen`,
  `frontGetPlayersFavoriteWeaponInHand`): `front.h` has upstream's `s32`
  on the branch since Task 4, so the tool's placements were taken out.
- **Not needed, 10 rows.** Upstream does the same itself (its action list,
  its controller hint, its model loader's `fromRom`, its Erase dialog, its
  own typedef in `options.c`), or the change would break a build upstream
  has (a browser guard around a variable upstream reads everywhere).

**Task 6, input.** The fork's changes are in `input_pc.c`, `input_kbm.c`,
`input_mouse.c`, `input_assign.c`, `input_layouts.c`, `input_names.c`,
`input_rebind.c`, `input_options.c` and `input_internal.h`.
`port_trigger_sdl.c` and its header call SDL3 (`SDL_Gamepad`,
`SDL_SendGamepadEffect`, `SDL_RumbleGamepad`) and are back in the build, so
Adaptive Triggers, Trigger Break Point, Automatic Rattle, Reload Feel and
the two stick scales are read from `midas.ini` and the menus again; the
"unknown control" lines of Task 4's log are gone.

**Task 7, start-up, crashes and the save.**

- **Crash reports (decision 4).** The fork's crash text, thread labels,
  stall report and Sentry hand-off are on `crash_handlers.c`, after
  upstream's handlers, and its `exit()` wrapper on `main.c`;
  `video_thread.c` gets `PORT_WRAP_EXIT`, since the join the wrapper calls
  moved there. Of the four breakages the plan named, three are dealt with
  at 32 bits: the filter `portCrashInit` names is no longer static, the
  watchdog reports the stall before it leaves, and upstream's `signal()`
  calls sit under the fork's `#ifndef _WIN64`. The fourth, a stack walk
  that alters the context Sentry reads, is Win64's and is among the
  parked rows.
- **A damaged save (decision 3).** `port/src/port_save_guard.c`, a fork
  file of its own, is called where `port_save.c` opened the save. A
  `midas.sav` with a NUL byte or with no `[folder1]` to `[folder4]`
  heading is renamed to `midas.sav.damaged` (`-2` to `-9` after it), and
  a whole `midas.sav.bak` is copied into its place. With no whole backup
  no save is left, and the game starts as on a first start. A log line
  says which happened; nothing on screen does yet.
- **Mission records.** The fork's best-time code follows the save in
  use: under `midas.sav` a time of 17:03 or more is a time, to 59:59, and
  "completed, no time kept" is the save's own mark; the stock save's
  rules are unchanged (FORK-098).
- **Backup and restore.** A backup takes `midas.sav`, checked by the
  guard's rule, beside the 512-byte `eeprom.bin` (FORK-034). The window
  code that offers the backup is an SDL2 file and returns in Task 9.

**Task 8, menus and options.** The fork's changes to the functions
upstream's `front.c` and `options.c` still have are back: the file
select's build line and What's New notice, the mission select's cheat
summary and record cells, the briefing and debrief changes, the watch's
drawing changes. What they share with the carried menus is declared in
`src/game/ups_menus.h`, which goes with the carried files.
`port_whats_new_ui.c` calls SDL3 and is back in the build. The carried
menus stay carried until upstream's own menu files arrive.

`ups_pending.c` has no stand-in left for a broken-up file. What remains
there stands in for the fork's SDL2 files of Task 9 (About, the baked
light trace).

Changed from this plan:

- **The held settings findings stay held.** Task 4 said Task 8 would give
  upstream's two new watch pages, Tweaks and Fixes, their reset section.
  It cannot: ten of their keys have no option row until upstream's Menus
  commit (`d3a70df8`, UPS-007), and a reset section cannot name a key
  that is no option. The checks' reasons now say so.
- **Skip Intro's page is the owner's to say.** Upstream took the fork's
  Skip Intro and shows it on Tweaks; the fork shows it on Iron Sights >
  System. Both rows are on the watch now, and both sides read the key.
- **Two of Task 9's files moved early,** `port_trigger_sdl.c` because
  Task 6 names it and `port_whats_new_ui.c` because the file select calls
  it: three SDL calls between them.
- **A new harness,** `test_save_guard.sh`, named in the release workflow.
- The inventory's FORK-034, FORK-098, FORK-117 and FORK-127 each got a
  closing paragraph on the branch.

Checks, all on the 32-bit Windows build from the branch's own tree, hidden
and silent, each run in a new folder of its own:

- **Build and link:** exit 0, no warning.
- **From boot, 8,400 frames:** the logos, the gunbarrel and the cast.
- **Menus:** the file select, with the fork's build line, and the carried
  Options folder with its Iron Sights row.
- **Dam and Facility,** started by `GE_STAGE` for 2,400 frames each: both
  exit 0 and draw the level; Facility shows the gun, the health arcs and
  the fork's hints naming the keyboard's keys. `GE_GLSHADOW_CHECK=1`
  reported 0 mismatches in both. The mission intro now plays under
  `GE_SKIPINTRO`, as it does in `main`'s game; Task 5's build skipped it.
- **A damaged save in the game:** a folder seeded with a `midas.sav` of
  one line of text and a whole backup: the log names the file kept as
  `midas.sav.damaged` and the backup restored, and the save loads.
- **The stall report:** `GE_STALLTEST=1` writes upstream's dated report
  with the stall samples and exits 3.
- **Harnesses, in the container:** `test_save_guard.sh` and
  `test_mission_times.sh` at both widths, `test_save_transfer.sh` (13
  tests, 64-bit), `test_hud.sh`, `test_trigger_feel.sh`,
  `test_link_pointer.sh`, `test_stick_scale.sh`,
  `test_whats_new_game.sh`, `test_enhanced_fonts.sh` and
  `test_harness_widths.sh` pass. `test_mission_times.sh` had not linked
  since Task 4; it has the new save's stand-ins now.
- **Checks:** the ledger's check, `perf_markers.py`, the settings
  placement and reset checks and their tests, the fair-play and pool
  stress lists, the inventory check and the worktree's pre-commit hook
  pass.

Not verified, and not claimed:

- **No input device was used.** No key, mouse, controller or touch was
  sent to a run, so the input changes are known to compile and to leave
  the game starting, no more. No DualSense was connected.
- **No Sentry report was made,** and none was tried: a run has no
  address to send to and no consent. `GE_STALLTEST=exit` was not run; a
  helper reads upstream's watchdog as ending that case after ten seconds
  with status 0 and no report.
- **No mission was completed,** so no best time was written, shown or
  compared in the game, and no record card was opened. No backup or
  restore was made in the game.
- `test_save_widths.sh` and `test_inputrec_headless.sh` fail, as they
  did before this change, on upstream's save and input code (Task 10).
  Other harnesses were not run.
- The runs logged late shader loads, in new folders with no recorded
  shaders; the late-load audit was not run.
- Code under `__APPLE__`, tvOS, Linux and `__EMSCRIPTEN__` in the input
  and start-up files was moved to SDL3 by reading and never compiled. No
  64-bit, Linux, macOS, browser or Apple TV build was made.
- Nothing was timed, no sound was heard and no picture was compared with
  `main`'s game. CI was not started on the branch.

The estimate given at the start was a few hours. The helpers reported 9
to 12 minutes each and a build took two to three minutes; the whole was
not timed.

The run folders and the pictures are deleted. The unpacked SDL3 package
stays in the worktree for the build.

**Tasks 9 to 12, 2026-12-28: the stage's work on 32-bit Windows is done
and waits for the owner's play.** One commit on the branch, `d2fc1dbe`,
on a merge of `main` (`c7a30143`, `b8e2c261`, no conflict).

**Task 9, the fork's own files on SDL3.** Every fork file the Windows game
compiles calls SDL3: the updater's window files, the achievements site
file, the save transfer and ROM setup windows, the weapon icon cache and
its worker, the baked lighting trace and About. `GE_UPS_SDL2_PENDING` and
`port/src/ups_pending.c` are gone, so the save transfer, ROM setup and the
updater are built again. Each result test was read against SDL3's `bool`.

- **Two `puff()`s.** Upstream's `port/src/port_puff.c` takes five
  arguments and has no caller in its 1.1.0; the fork's readers call their
  own with four. Upstream's had been linked for them since Task 4 and the
  ROM setup window crashed. The fork's file is built again and upstream's
  is left out of the video build.
- **Dropped files.** SDL3 on Windows takes them through an OLE drop
  target, so `rom_setup_audit.py` accepts that window property or
  `WS_EX_ACCEPTFILES`.
- **Pose Lab and Rumble Lab** use Dear ImGui's SDL3 backend:
  `imgui_impl_sdl3.cpp` and `.h` at v1.93.1, downloaded with the owner's
  yes and checked against GitHub's hashes (`VENDORED.md` has them), in
  place of the SDL2 pair. Upstream's post-link tool,
  `gen_softreset_ranges.py`, failed the lab's link on objects from a
  folder it did not know; it knows the labs' now.

**Task 10, the tools.** `package_windows.py`, `package_release.ps1`,
`START-HERE.txt`, `README.md`'s Windows lines and `test_distribution.py`
name `SDL3.dll`; 13 audit scripts, `run_copies.py`, `lp64_boot.py`, the
benchmark's plan and `update_e2e.py` copy whichever SDL library sits
beside the game; `stock.py` builds a commit from before the merge with
SDL2 and one from after with SDL3. Nineteen harness sources got stand-ins
or new expectations for upstream's code, among them the fork's action
numbers (upstream's 28 keep 0 to 27, the fork's follow) and one changed
expectation: at 32 bits upstream steps past WATCH and CREDITS records by
their own size, so `test_lp64_typed_respawn.c` expects one item added.
Sixteen inventory entries got a note on the branch.

**Task 11, verification.** All on the 32-bit Windows build from the
branch's own tree, hidden and silent, each run in a folder of its own;
"`main`'s game" is `origin/main` (`e88994ac`) built by `stock.py` in the
same session.

- **Build:** exit 0, no warning, no undefined reference. The ledger has
  no pending row.
- **Pictures:** `hand_gallery.py review` against `origin/main`: 0 of 146
  cells changed.
- **Cost, smoke benchmark** (hidden, 1920x1080, fixed tick, unpaced,
  medians of 3; before is `main`'s game, after the branch's):

  | Route, default preset | Render ms | Game ms | Draws | Load ms |
  |---|---:|---:|---:|---:|
  | cradle-fight | 0.89 to 0.81 | 0.31 to 0.33 | 245 to 238 | 98 to 141 |
  | dam-walk | 0.53 to 0.51 | 0.30 to 0.29 | 122 to 125 | 155 to 376 |

  No cost a frame. The frame rate doubles (341 to 710 on Dam), and the
  profile puts all of that in the hidden window's buffer swap and event
  pump under SDL3 (3.5 ms a frame to 1.1), not in the game or the
  renderer (`gfx_run_dl` 0.557 to 0.540 ms): it says nothing about
  visible play, which was not timed. The four-player route is not like
  for like (one player and three "PRESS START" quarters on the branch).
- **A longer load, upstream's.** A mission loads 8 to 130 ms longer in
  the audit (Dam 121 to 239 ms) and about 190 ms longer in a profiled
  Dam run. The profile of the load's ticks puts it in upstream's
  `bgPadOverlapBuild` (`src/game/bg.c`, unchanged by the fork), which
  tests every floor tile of the level against every other at the level's
  first frame, and in its room cache's `fprintf` on the render thread. It
  is in the loading frame, before play. Left as upstream's.
- **Late loads:** `late_load_audit.py` over all 26 stages on both games.
  The first run found 1 to 12 shaders a mission compiled during play on
  the branch and none on `main`: upstream's solid-core translucent pass
  has a shader option bit the recorded list had no lines for.
  `tools/shaders_base.txt` has them now (96 to 119 programs: 20 from the
  audit's runs, 3 from `record_shaders.sh` over every stage, screen and
  demo). Run again: no shader compiled during play, and all 20 missions
  have the same late events as `main`, to the count; the arenas differ by
  a few room and upload events. Three frames cross the audit's 12 ms line
  on the branch (Bunker 2 12.1, Train 12.0, Caverns 13.1) where `main`'s
  same frames took 11.9, 8.9 and 9.9: each is that stage's one heaviest
  frame in both games, with no load work in it. One run each; not traced.
- **Pools:** `pool_stress.py`, 66 runs in 556 seconds, no failure. Fullest:
  the held gun's memory 65%, room memory 57% (Aztec), synthesizer
  parameters 52%, props 45%: the figures FORK-146 records for `main`,
  within a few points.
- **Buffers:** the headless sanitizer build did not link: upstream's
  stand-ins lack `g_portCoopWatchArm`, and the carried menus defined 62
  names upstream's files define too, which `-fno-common` refuses. The
  stand-in is added and the carried definitions are declarations now
  (`extern` only; the Windows game's sections keep their sizes). Then
  `audit_buffers.py --mission-smoke`: all 20 missions pass under
  AddressSanitizer, at 32 bits.
- **Sound:** upstream mixes on a thread of its own at the clock's pace,
  so a capture from an unpaced run holds the run's seconds, not its
  frames. From a paced Dam run of 2,400 frames on each game: 39.6 and
  41.0 seconds, peak 15,042 and 15,702, and the first 19 seconds agree
  second by second within 3% in level; after that the two fights differ
  and so do the recordings (level 1,740 and 1,581 over the whole). Not
  heard by ear.
- **The save, on copies:** a first start with a copy of the owner's
  `eeprom.bin` imported it into `midas.sav` and left `eeprom.bin`
  byte-identical; a second start loaded `midas.sav` and left it
  unchanged; a damaged `midas.sav` with a whole backup was set aside and
  the backup loaded. The Import and Export dialogs were not opened.
- **Other runs:** the ROM setup audit passes in every case; the icon
  worker prepared 38 icons and wrote its cache; Baked Lighting on
  Facility logs the same line as `main`'s game (25,493 vertices, mean
  ratio 0.853); the updater refuses a local build; Pose Lab builds on
  SDL3 and its three tests pass, the self-test with the ROM.
- **Harnesses, in the container at the 32-bit width, and the Python
  tests:** 169 of 185 pass. Eleven of the 16 that fail do so on `main` in
  the same container too: the three Sentry tests, `test_distribution`,
  `test_fork_inventory`, `test_line_endings`, `test_lp64_overlays`,
  `test_save_transfer`, `test_weapon_icons`, `test_web_touch` (no
  compiler for it there) and `test_harness_widths`, which passes run
  alone. Five fail on the branch only and wait for a stage:
  `test_tvos_menu_rows` (UPS-007), `test_web_logo` (UPS-004),
  `test_abi_probe`, `test_gfx_digest` and `test_romconv` (UPS-003). The
  wardrobe and ADS regressions pass. The harnesses' 64-bit halves were
  not run in the sweep; several fail where the two 64-bit designs meet.
- **Checks:** the ledger's, the settings placement and reset checks with
  their three held findings, fair play, pool stress settings, the
  inventory, the PERF markers and the worktree's pre-commit hook pass.

Not verified, and not claimed:

- **The owner's play:** a mission through, the menus, a controller, a
  suspend point, the Import and Export dialogs. No input device was used
  in any run.
- **Visible play was not timed,** and no sound was heard by ear.
- **Multiplayer with more than one player** does not exist on the branch
  until upstream's later commits.
- **Nothing at 64 bits, no other platform, no browser build.** The Mac,
  Linux and browser branches of the files Task 9 moved were changed by
  reading. Rumble Lab was not built. CI was not started on the branch.
- The build image was not rebuilt with its SDL3 step.

The estimate was several hours. Builds took about three minutes, the
helpers 5 to 10 minutes each, the smoke benchmark 7 minutes, each
late-load audit 10 (20 was the estimate), the pool stress test 9 and the
shader recording 45, as estimated.

**For the owner to say:**

- Upstream's 32-bit respawn walk replaces what the owner decided on
  2026-11-20; the comment in `bondview2.c` and FORK-089's record still
  describe the old walk.
- Upstream's longer load (`bgPadOverlapBuild`) is left as it is.
- The comparison build's digest wrapper lacks upstream's new renderer
  entries; adding them changes every digest (UPS-003).

The owner's play folder is `build_win\upstream-1.1.0-play` in the main
checkout, with copies of the owner's settings, saves, controller files
and font pack; the main `IronSights.exe` is untouched. The run folders,
`main`'s comparison build, the reports and the scratch files are deleted.

**The driven play, 2026-12-28: four faults of the merge found and fixed
(branch commit `ca1d565e`).** The step was written as the owner's play. The
owner pressed it, so the session did the part a session can: it drove the
branch's 32-bit Windows game hidden and silent with the game's own harness
switches, from run folders of its own, beside a copy of `main`'s game
(build 1271, `dca1e9f3c`), and fixed what was plainly the merge's. The play
folder's data was read and not changed.

The owner did play, once, before the fixes: the play folder's log has one
start at 12:36 with no switch set, keyboard and mouse, the save imported
from the copy of `eeprom.bin`, Dam on Agent finished in 53 seconds with 7
kills at 120 frames a second, the time recorded, `midas.sav` written, and a
clean exit after 79 seconds. That build drew the scrambled logos below.

Found and fixed:

- **A suspend point loaded in a newly started game crashed** at the first
  room query (`audit_states.ps1`'s `read` step: a read through a stale
  pointer in `chrpropUpdateRoomList`). Upstream keeps its portal cache
  (`bg.c`) and its Co-Op target tables (`chr.c`) on the host heap, with
  their pointers in files the image saves. Their ten statics are cut from
  the image (`embed_state_layout.py`, with a test).
- **A suspend point saved and loaded straight back was sometimes refused
  as damaged.** Upstream's sound thread writes the sound library's state
  while the game thread sums and writes it. The capture, the restore's copy
  and the audit's sums now hold the sound frame's lock
  (`portAudioStateBarrier`).
- **The legal screen's logo, rating badge and signatures and the Nintendo
  logo were scrambled, and the GoldenEye title purple without its red
  ring.** Both sides had repaired the three menu models' inline pictures,
  the fork in the converter and upstream in the game, and the Core merge
  kept both, so each picture was converted twice. Upstream's repair is the
  one kept. This corrects Task 4's and Task 11's records above, which say
  the logos drew as they should: the Rare logo did, the others have been
  wrong since the Core merge and were not looked at closely enough.
- **A build with the achievements client did not compile or link.** CMake
  dropped the `-include` of rcheevos' prefix header as a repeat of
  upstream's new one, and the console's `ra` command used a compare
  upstream renamed. No tree of the branch had been built with the client.

Compared with `main`'s game and the same:

- **Dam finished and Facility begun:** Bond walked off the dam by
  `GE_GOTO`, then Start presses through the outro, the report, the
  statistics, Facility's briefing and its intro to play, and the watch
  opened and closed. The log lines and 13 pictures match. The branch wrote
  `midas.sav` and its backup with Dam's time; `main` wrote `eeprom.bin`.
- **The front end from boot,** by Start presses: the file select, the
  folder menu, the mission select, the difficulty page with the fork's two
  rows, the briefing, Dam's intro, play and the watch. After the fix the
  legal screen and the three logos match as well, and a texture dump has
  the logo picture's bytes equal.
- **The suspend image's contents:** 97 regions and 17,751,573 bytes
  against `main`'s 91 and 15,165,272. What left it is harness state, the
  multiplayer weapon sets, two tables and the sound listener cache, which
  upstream moved to files outside the registry; none is a solo mission's
  state. No other host allocation was found in the files it saves.

Checks, all on the 32-bit Windows build:

- **Build:** exit 0, no warning, in the ordinary tree and in a tree with
  `-DGE_RETROACHIEVEMENTS=ON`. The second one's game was not started.
- **`audit_states.ps1`:** all six steps pass in seven runs, two with the
  render thread, the last on the final build.
- **Harnesses:** `test_states.sh` and `test_state_layout` pass.
  `test_romconv.sh` fails as before, in `romconv_anim.c` (UPS-003).
- **The worktree's pre-commit hook** passes.

Not done, and not claimed:

- **No input device, no visible window, no sound by ear.** Every input was
  the harness's. The owner's play still stands for those, for a
  controller, the Import and Export dialogs and About.
- **The watch's settings pages were not compared.** Neither way tried of
  opening the watch from a switch worked in a run that also parks it on a
  page; not traced.
- **The fork's key actions and mouse look were not driven,** and the
  owner's save was not looked at on the file select of both games.
- A folder with no save logs "imported eeprom.bin" on its first start
  though there is no such file; upstream's wording, left.
- CI was not started on the branch.

The play folder's game is now build 1368, `ca1d565e`; its saves and
settings are as the owner's play left them. The run folders, the audit
folders, the achievements tree and the scratch files are deleted.

**The owner's play of the fixed build, 2026-12-28 (build 1368,
`ca1d565e`): UPS-002 is done on the 32-bit Windows build, with one fault
open.** The owner played the game from `build_win\upstream-1.1.0-play`
and tested most of what the driven play could not reach (a controller,
mouse look and the key actions, a suspend point, sound by ear, the
fork's features in a mission, the settings pages, the window, the save,
a second mission): it worked well. The play's log shows Runway played,
a quicksave and two suspend slots written and a slot and the quicksave
loaded in the running game, display settings changed and saved, and the
window's place saved at the end.

- **Closed on 2026-12-30, the original game's behaviour: the watch-raise
  animation after a window switch.** Each opening of the watch in a mission
  is a tenth faster than the last, up to 1.7 times, on `main`'s game too;
  [UPS-005's Task 8](upstream_1_1_0_ups_005.md#task-8-done) has the
  measurement. As it stood after this play: after
  switching from full screen to a window and back, Bond's watch-raise
  animation at a pause felt about twice as fast (the owner's report; the
  owner is not sure whether `main`'s game does it too). Not reproduced
  and not traced. What the log has: the display settings are saved at
  about frame 28,020 with the game paused, a frame of 1,011 ms follows,
  and on several frames after it the pacer waited 0.0 ms, where a
  paused game's frames otherwise wait about 16 ms (60 frames a second);
  the next ten-second stats line reads 60 frames a second again. That
  the log's settings save is the switch, that the unpaced frames are the
  cause, and whether `main`'s game does the same are all unknown. The
  window switch is in upstream's SDL3 window file on the branch and the
  pacing is the fork's. To trace, on both games, before the branch
  lands.
- **Seen in the log, not judged:** three of the sound's ten-second
  lines say the device drained less than the stream's rate (x0.940 to
  x0.975, "WRONG RATE"), each in a window that holds a suspend save or
  load and its 336 to 640 ms frame. The earlier play's log and `main`'s
  last log have no such line, and neither has a suspend save or load in
  it. The owner did not report the sound. The `MODEL AUDIT` lines (40)
  are of a kind `main`'s last log has too (10).

Not covered by the play: whatever of the list the owner left out, which
was not said; multiplayer with more than one player, 64 bits and every
other platform, as before. CI was not started on the branch.

**Next:** UPS-003's plan: the two 64-bit designs.
