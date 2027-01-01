# Upstream 1.1.0 merge plan

Project Midas released 1.1.0 on 2026-12-24. This plan brings it into Iron
Sights: nine upstream commits on top of the fork's inherited baseline, which
between them make the game 64-bit, move it to SDL3, replace the save file,
add a second renderer, and add Co-Op, new multiplayer modes and new option
pages.

**Drafted and accepted on 2026-12-27.** The owner accepted the plan with
its recommendations ("Accept as recommended");
[Owner's decisions](#owners-decisions) lists them with the alternatives not
taken. One question had no recommendation and stays open
([decision 8](#owners-decisions)). **The merge landed on `main` on
2027-01-01** (`524a8057`, FORK-150); the
[milestone status](#milestone-status) table has each stage.

This plan was drafted under `AGENTS.md` (the fork inventory, the comparison
baseline, direct-to-main delivery and its exceptions, the 64-bit rules, the
settings rules), the [64-bit plan](native_64bit_plan.md), the
[macOS](macos_plan.md), [Apple TV](apple_tv_plan.md),
[Windows x64](windows_x64_plan.md) and [web target](web_target_plan.md)
plans, and FORK-026 and FORK-118, the two earlier baseline advances.

## Why

- 1.1.0 has things players of this fork would want and that the fork does
  not have: Co-Op in split screen, four new multiplayer modes, gyro aiming,
  more difficulty options, and fixes to guards and grenades at high frame
  rates.
- Upstream broke up its largest files in this release. Every later upstream
  change will be written against the new shape, so the cost of taking
  upstream work rises with each release the fork stays behind.
- The fork's last two baseline advances were small (1.0.2b, then one pull
  request of eight files). This one is not, and it needs its decisions made
  before any conflict is settled.

## Goals

1. Iron Sights carries all of upstream 1.1.0 except the parts this plan
   names as not taken, on every platform the fork ships: Windows 32-bit and
   x64, Linux i686 and x86_64 with the Steam Deck package, macOS on Apple
   Silicon, Apple TV and the browser.
2. Every fork feature in the inventory still works, or its entry says what
   replaced it.
3. The comparison baseline advances deliberately from `adfbbf81` to
   upstream's `9930e8cc`, recorded in `FORK_CHANGES.md` with both refs.
4. `main` keeps building, passing CI and publishing releases for the whole
   time the merge is in progress.

## Non-goals

- Upstream's 64-bit design ([decision 2](#owners-decisions)).
- Shipping upstream's SDL_GPU renderer (Vulkan) in the first merged release
  ([decision 5](#owners-decisions)).
- An Xbox build. Upstream's sources have `GE_XBOX` paths; the fork takes the
  text and builds none of it.
- Contributing fork work to upstream. That would be its own plan.

## Anti-goals

- A `main` that does not build or does not publish because the merge is
  half done.
- A conflict settled by guessing which side is right. Where the two sides
  built the same feature, the owner chooses
  ([Features both sides built](#features-both-sides-built)).
- A fork feature dropped without its inventory entry saying so.
- Resetting the baseline to upstream's tip without recording what the fork
  changed to carry it.

## What was measured

Measured on 2026-12-26 and 2026-12-27 in a worktree, with upstream fetched
and nothing merged. The trial merges were made in memory (`git merge-tree`)
against `main` at `3e6c59f2`.

**Size.** Upstream is nine commits, all dated 2026-12-24, touching 440 files
(113,754 lines added, 56,499 removed; 164 files added, 38 deleted). The fork
is about 1,200 commits on the same baseline, touching about 2,000 files. 191
files are changed by both.

**Conflicts, stage by stage.** Each row is a trial merge of `main` with
upstream up to that commit, so the counts are running totals.

| Upstream commit | Subject | Files changed | Conflicted files | Conflict hunks |
|---|---|---|---|---|
| `15c5ec45` | Cleanup | 53 | 7 | 4 |
| `9b25caee` | Core: 64-bit, SDL3, new save format | 327 | 127 | 476 |
| `172bc0d3` | Rendering: Vulkan, HDR, HD Font | 31 | 129 | 481 |
| `002c4b4a` | Input and sound: gyro, touchpad, rumble, lights | 28 | 130 | 495 |
| `d3a70df8` | Menus and options: new option and watch pages | 24 | 132 | 511 |
| `01e739bd` | Gameplay: difficulty options, tweaks and fixes | 12 | 132 | 514 |
| `c3b6d65f` | Co-Op and split screen | 24 | 132 | 531 |
| `3263c03d` | Multiplayer: new modes, teams, mirrored arenas | 33 | 134 | 536 |
| `9930e8cc` | Release 1.1.0 | 6 | 137 | 543 |

The Core commit carries 472 of the 543 hunks. The later rows count only
conflicts with `main` as it is today; they do not count conflicts with
whatever the earlier stages' settlements will have written, so they are
lower bounds.

**Files upstream broke up.** The hunk counts understate these: upstream
moved most of each file elsewhere, and the fork's additions sit in text that
is no longer there.

| File | At the baseline | Upstream | Fork |
|---|---|---|---|
| `src/game/front.c` | 19,706 lines | +5,039 / -12,282, menus moved to `port/src/menu_*.c` | +2,263 / -198 |
| `port/fast3d/gfx_pc.cpp` | 8,109 | +239 / -7,610, moved to `gfx_*.inl` | +2,333 / -115 |
| `port/src/input_pc.c` | 8,956 | +1,216 / -7,648, split into eleven `input_*.c` | +858 / -44 |
| `port/src/video.c` | 5,870 | +1,244 / -2,539, split off `video_kbm`, `video_text`, `video_thread` | +916 / -46 |
| `src/game/options.c` | 8,425 | +699 / -4,016 | +139 / -51 |
| `port/fast3d/gfx_sdl2.cpp` | 1,165 | deleted; `gfx_sdl3.cpp` replaces it | +674 / -18 |
| `port/src/main.c` | 863 | +182 / -537 | +653 / -62 |
| `port/src/libultra_shim.c` | 1,787 | +278 / -806 | +111 / -7 |
| `src/game/objecthandler_2.c` | 435 | +638 / -435 | +88 / -29 |
| `tools/GELauncher.cs` | 3,091 | deleted | +20 / -20 |

**The N64-only paths are gone upstream.** Uses of `TARGET_N64` under `src`
and `include` fell from 1,198 at the baseline to 3 across upstream's
commits; the fork has 1,492. Upstream also deleted the N64 build's
makefiles, linker scripts and checksum files. This accounts for much of the
conflict in game files and has nothing to do with features.

**64-bit: the two designs cannot both be kept.**

- Upstream did not widen pointers. Its 64-bit build keeps every pointer in a
  32-bit word (`Gwords` is two `uint32_t`, `Gfx` stays 8 bytes) and requires
  everything such a word can point at to lie in `[0x10000000, 0x80000000)`:
  the executable is linked at a fixed base with address randomisation off,
  the arenas and the ROM image are pinned, and the allocators exit when they
  cannot get an address in that range (`port/include/port_hostptr.h`,
  `port/src/pcsched.c`, upstream's `docs/port/sdl3-x64-migration.md` section
  1.4). Records whose members are real pointers are copied to a host layout
  by `port/src/romfile_widen.c` from tables in `port/generated/layout64.h`
  (709 lines with their generator).
- The fork widened: pointers are 8 bytes, `Gfx` is 16, a host pointer is a
  word with any of its upper 32 bits set, and each ROM asset class has a
  converter (`port/src/romconv_*.c`, 6,925 lines).
- The 64-bit plan measured that a 64-bit ARM program on macOS cannot map
  memory below 4 GB, and that one linked with a smaller zero page is killed
  at launch. Upstream's design therefore cannot run on the Mac or Apple TV.
- Upstream's new code relies on its rule: casts of a pointer into a 32-bit
  word rose from 21 to 59, in 18 files. 41 files that upstream changed carry
  the fork's `IS_64_BIT` or `GE_LP64` code.

**SDL3: there is no SDL2 path left upstream.**

- Per-device keyboards and mice, gyro, controller lights and touchpad,
  `SDL_AudioStream` with an audio thread, and per-player windows are part of
  upstream's input, video and sound code, with no build switch. Only the
  SDL_GPU renderer (`GE_GPU`), `GE_VIDEO` and `GE_HEADLESS` are optional.
- Upstream pins SDL3 3.4.18 and supports Windows (both widths) and Linux.
  Its `CMakeLists.txt` has no Apple or Emscripten branch.
- The fork is on SDL2 2.30.11 (Windows, Linux) and 2.32.10 (macOS, Apple
  TV, browser). Its SDL code is about 700 calls in files upstream rewrote
  and about 257 calls in 26 files of its own.
- The pinned browser toolchain, `emscripten/emsdk:6.0.13`, has an SDL3 port
  (`--use-port=sdl3`), at 3.4.2.
- Fork code that leans on SDL2 specifics: 11 uses of `SDL_syswm`;
  `port/web/lifecycle.c`, which declares four SDL2-internal functions; 14
  lines of `scripts/port/web_asyncify_reviewed.txt` that name SDL2's
  Emscripten internals; the Apple TV build's patch to SDL2's own sources
  (`scripts/port/tvos/sdl2-scene.patch`), `SDL_main` and its virtual
  joystick; the audio queue calls and the browser's macro over them;
  `SDL_RWops` in the weapon icon cache; and the vendored `imgui_impl_sdl2`
  of Pose Lab and Rumble Lab.

**Not measured.** On the real Apple TV: SDL3 with the patch's Menu hunk
rewritten for it, whether the game's `remote` term still matches the remote
as SDL3 reports it, a message box before the window, and the background's
events and the tone, which the simulator answered. How much of upstream's
new code fails the fork's 64-bit gate. What upstream's HD Font, on-screen
keyboard, adaptive triggers, crash reports and render thread do beside the
fork's own; the study read their names and sizes, not their code.

**Measured since, by UPS-000's browser probe (2026-12-27).** A small SDL3
program linked with the game's own browser options runs in Chromium; the
browser build's pauses hold, since SDL3 keeps the hint that turns its own
pauses off and each of its four pauses is behind it; the page keeps its
canvas; and 3.4.18 builds for the browser from source, while the
toolchain's 3.4.2 lacks one name upstream's code uses.
[UPS-000's plan](upstream_1_1_0_ups_000.md#what-the-probes-found) has each
answer and what UPS-004 must still measure on the game itself.

**Measured since, by UPS-000's Mac and Apple TV probes (2026-12-27).** On
the Mac, SDL3 3.4.18 builds as the release's SDL2 does; an OpenGL 4.1
context draws from a second thread under the same dispatch hint; the
`NSWindow` comes from a window property; a float framebuffer comes back
float and keeps values above 1.0; and a hidden window draws a whole picture.
On Apple TV, in the simulator, SDL3 starts with no patch: it has scene
support of its own, so a window appears and a message box shows before any
window, and the background's events arrive, each twice. **One question that
stops the merge was answered "no" there:** SDL3's CMake build leaves OpenGL
ES out on tvOS, the only OpenGL Apple TV has. With two compile definitions
and no change to SDL3's files it is there and draws, and the owner decided
that the merge goes on with that build setting (decision 10). At the owner's
sitting on the Mac the system's fullscreen, entered by the program and by
the green button, reports its state and can be left; and keyboard, relative
mouse, a DualSense with rumble and a trigger effect, the clipboard, a
two-button message box and a dropped file all work. Values above 1.0 show
brighter on the Mac's HDR display once the layer's switch is set with frames
on the screen: the screen's headroom rose from 1.20 to 4.00, as FORK-082
measured through SDL2. Set before the first frame, the switch did nothing,
which UPS-004 checks for a game started with HDR Output saved on. At the
owner's sitting on the real Apple TV a window appears with no patch, OpenGL
ES 3.0 draws with the two definitions, and the remote and a DualSense each
arrive as a gamepad. **The remote's Menu stays in the program with the hint
set:** SDL3's view, like SDL2's, passes a press on to UIKit only while text
input is active, so the second hunk of `sdl2-scene.patch` is still needed,
rewritten for SDL3. That is recorded and is not a stop.

**Measured since, for UPS-002's plan (2026-12-27).** Upstream's nine
commits are one release cut into nine pieces, not nine working games. Its
Core commit leaves out 325 of the baseline's 5,058 functions and answers
for them with stand-ins that do nothing
(`port/src/port_pending.c`): 199 come back with its Menus commit (the
Options sheet, the watch's pages, per-player options, the on-screen
keyboard, the dialogs), 67 with Multiplayer (the multiplayer set-up menu)
and 14 with Input and sound. A game built at any commit before the eighth
lacks something the baseline has. The render thread turned out to be the
baseline's on both sides, moved by upstream and changed in place by the
fork, and upstream's crash report a local file that can stay beside the
fork's Sentry reporting. The save file is text, holds more than the EEPROM
image, and treats a file it cannot parse as empty. Upstream's 64-bit layer
compiles to nothing at 32 bits.
[UPS-002's plan](upstream_1_1_0_ups_002.md#what-was-measured) has the
figures.

## Approaches

**Whether to merge at all.**

| Approach | Outcome |
|---|---|
| Merge 1.1.0 in stages, on a branch | **Chosen.** Each stage is built and checked on its own, and `main` keeps shipping. |
| Merge it in one step | Not taken. 543 hunks and ten broken-up files would be settled before anything could be built or played. |
| Take selected fixes by hand, without merging | Not taken. The gameplay commit is 12 files but sits on the Core commit, and the baseline would stay behind while upstream's files keep their new shape. |
| Stop following upstream | Not taken. The fork already has its own 64-bit port and three platforms upstream lacks, and every later release will need its new code ported to the fork's 64-bit rule. It gives up Co-Op, the new modes and upstream's fixes unless they are written again. |

**64-bit.**

| Approach | Outcome |
|---|---|
| Keep the fork's widening on every 64-bit build | **Chosen.** It is the only one of the two that runs on the Mac and Apple TV. |
| Upstream's design on Windows and Linux, the fork's on Apple | Not taken. Two 64-bit designs in one tree, each with its own gates, and no build could check the other's. |
| Upstream's design everywhere | Ruled out by the measurement above unless the Mac and Apple TV builds are dropped. |

**SDL.**

| Approach | Outcome |
|---|---|
| Move every platform to SDL3 | **Chosen.** Taking upstream's input, video and sound code requires it. |
| Keep SDL2 on the platforms upstream lacks | Not taken. It would need an SDL2 version of every file upstream rewrote, kept in step by hand. |

**The files upstream broke up.**

| Approach | Outcome |
|---|---|
| Take upstream's files and put each fork feature back from its inventory entry | **Chosen** for the ten files in the table above. The inventory says what each feature is and where its source is. |
| Settle them hunk by hunk | Not taken for those files: the fork's text has no counterpart to merge with. It stays the way for every other file. |

## Design

### Branch and delivery

- The merge is made on one long-lived branch, `upstream-1.1.0`, pushed to
  `origin`. This departs from direct-to-main delivery, which `AGENTS.md`
  allows when an external requirement makes it necessary; here the
  requirement is that `main` must keep building.
- The fork's history is kept by merging, as FORK-026 and FORK-118 did.
  Upstream's commits are merged one at a time, in order, each as its own
  merge commit, so that a later fault can be bisected to a stage.
- `main` is merged into the branch at the start of every milestone and
  before the branch lands. The branch lands on `main` as one merge when the
  last milestone is done.
- While the branch lives, a change on `main` to one of the ten broken-up
  files has to be put back by hand on the branch. Sessions working on `main`
  are told so ([decision 4](#owners-decisions)).
- The branch builds in its own trees (`worktree_build.py`), never in the
  main checkout's `build_win`.

### 64-bit

- The fork's design stands on every 64-bit build, and the 64-bit plan's
  decisions are not reopened.
- Upstream's pinning code, its `uint32_t` display-list words, its
  `romfile_widen.c`, `port_widen.h`, `layout64.h` and their generator are
  not taken. Where upstream's files call them, the fork's converters and
  types take their place.
- Upstream's `GE_32BIT` option and the fork's `GE_POINTER_BITS` say the same
  thing. The fork keeps `GE_POINTER_BITS`, which its tools, trees and CI
  already use.
- All of upstream's new code goes through the 64-bit diagnostics gate, the
  cast and overlay checks, the mission smoke and the play harness before a
  stage is called done. New pointer-in-a-word sites are widened as the
  64-bit plan widens them.
- The 32-bit builds take upstream's code as written.

### SDL3

- Every platform moves to SDL3. Windows and Linux use upstream's build
  support at its pinned version. The Mac, Apple TV and the browser get
  fork-written build support beside it.
- The fork's additions to `gfx_sdl2.cpp` (hidden window, the Mac's window
  and fullscreen, HDR Output, the Apple TV context, the browser's canvas and
  swap, the lab panels, the comparison build's fixed forms) are put back on
  `gfx_sdl3.cpp`, each behind the same switch it has today.
- The fork's own 26 files are ported call by call. Pose Lab and Rumble Lab
  move to the SDL3 backend of their vendored interface library.
- The browser build's rule holds unchanged: every pause is reached by direct
  calls, and `web_asyncify.py` passes with its reviewed list rewritten for
  SDL3's internals. A reviewed line is never carried over by name.

### Save file

- Upstream's `Data/Saves/midas.sav` is taken, with its one-time import of
  `eeprom.bin`.
- Everything of the fork's that reads or writes the save is moved to it and
  checked: save backup, restore and transfer, the updater's tests, the
  headshot records and mission statistics beside the save, the browser's
  storage, the Apple TV store, and the equivalence runner's cases.
- A build from before the merge cannot read `midas.sav`. The in-game updater
  only moves players forward, and the old file is kept, so this needs a line
  in What's New and nothing else.

### Settings and menus

- Upstream's new option and watch pages stay where upstream put them. Iron
  Sights keeps its place in both menus.
- `scripts/port/settings_upstream_keys.txt` is refreshed when the baseline
  advances, and only then. A key name that upstream now uses and the fork
  already used is found by the placement check and settled before the
  stage is done; the fork's `midas.ini` keys keep their names wherever that
  is possible.
- Every settings page upstream added gets its section in
  `port/src/port_settings_reset.c` and its Reset This Page row, and its
  rows get help lines where upstream gave none.
- Upstream settings are not the fork's, so they get no line in
  `ra_fairplay_reviewed.txt` by rule. Whether any of them should pause
  achievements all the same is open
  ([decision 8](#owners-decisions)).

### Features both sides built

Each of these is settled in its stage's own plan, after both versions have
been read, and the owner chooses. The study read only the fork's side
of most of them.

| Feature | Upstream 1.1.0 | Fork | Stage |
|---|---|---|---|
| HDR | On the SDL_GPU renderer only | HDR Output on OpenGL, with its own Windows, Mac and Apple TV paths (FORK-082) | UPS-005 |
| Sharp text | HD Font: the player's own font files | Text styles: Original, Enhanced, Iron Sights ([plan](font_styles_plan.md)) | UPS-005 |
| Render thread | `port/src/video_thread.c` | The fork's render thread | UPS-002 |
| Adaptive triggers and rumble | `port/src/input_padfx.c` | DualSense adaptive triggers (FORK-127) and Reload Feel (FORK-128) | UPS-006 |
| On-screen keyboard | `port/src/menu_osk.c` | FORK-142 | UPS-007 |
| Crash reports | `port/src/crash_report.c`, `crash_handlers.c` | Sentry | UPS-002 |
| High-frame-rate fixes | Guards and grenades | Any fork fix to the same code, found when the stage is read | UPS-008 |
| The launcher | Deleted | 20 lines changed | UPS-001 |

### What is not taken

- Upstream's 64-bit layer, as above.
- The SDL_GPU renderer is built off (`GE_GPU=OFF`) in the first merged
  release. The fork's passes, shaders, state shadow and HD textures are
  written for OpenGL; making them work on a second renderer is a later plan.
  The sources are taken, so that later upstream changes to them merge.
- Upstream's per-player windows and audio thread in the browser build, if
  the probe finds they cannot work there; the stage's plan says what the
  browser does instead.

## Verification

Every stage, before it is called done:

1. The 32-bit Windows build is made from the branch's worktree and the
   owner plays it.
2. The harnesses under `scripts/port/test_*.sh` pass at every width they
   offer.
3. The 64-bit gate passes: `lp64_diagnostics.py gate`, `narrowing --check`
   and `unprototyped --check` over both gate trees, `lp64_casts.py check`
   and `lp64_overlays.py check --no-defects`.
4. The mission smoke and the play sets pass on a 64-bit build.
5. The equivalence runner is run. Upstream's gameplay fixes change the
   simulation on purpose, so its expected differences are set again at
   UPS-008 and each one is traced to the upstream change that causes it.
6. The pre-commit checks pass: settings placement and reset, fair play,
   What's New, the inventory, the PERF markers.
7. The hand and arm gallery is rendered before and after, and every changed
   cell is looked at.
8. A smoke benchmark and a profile are taken before and after, and
   `late_load_audit.py` is run, since every stage changes what is drawn or
   loaded.
9. The browser build links, `web_asyncify.py` passes, and the browser
   audits run.
10. The Mac build is made and its checks run; the Apple TV build is made.

Stages UPS-002 and UPS-003 cannot meet every item: UPS-002 ends with only
32-bit Windows restored, and the two stages after it restore the rest. Their
own plans say which items each must meet.

What none of these exercises: Co-Op and the new multiplayer modes with more
than one real player, gyro and touchpad on real controllers, and upstream's
new pages under touch. Those are played by hand at their stages.

## Milestones

Each milestone gets its own detailed plan before it starts, accepted by the
owner, as the 64-bit plan's did.

1. **UPS-000 Probes.** Three small SDL3 programs, none of them the game: one
   in the browser under the fork's own link settings, with a swap, a sleep
   and sound; one on Apple TV with a window, a GL ES context, the remote and
   a controller; one on the Mac with the fork's window and HDR set-up. Done
   when each either works or the reason it does not is written down. A probe
   that fails stops the plan for the owner to decide.
2. **UPS-001 Cleanup.** Merge `15c5ec45`. Done when every build the fork
   ships still passes its checks and the launcher question is settled.
3. **UPS-002 Core on 32-bit Windows.** Merge `9b25caee`: the broken-up
   files taken from upstream with the fork's features put back, SDL3, the
   new save file. Done when the 32-bit Windows build plays the whole game
   with every fork feature in the inventory checked off.
4. **UPS-003 Core at 64 bits.** The fork's 64-bit design under upstream's
   new code, on Windows x64 and Linux. Done when verification 3, 4 and 5
   hold.
5. **UPS-004 SDL3 on the Mac, Apple TV and the browser.** Done when
   verification 9 and 10 hold and each of the three has been played.
6. **UPS-005 Rendering.** Merge `172bc0d3`, with `GE_GPU` off.
7. **UPS-006 Input and sound.** Merge `002c4b4a`.
8. **UPS-007 Menus and options.** Merge `d3a70df8`.
9. **UPS-008 Gameplay.** Merge `01e739bd`.
10. **UPS-009 Co-Op and split screen.** Merge `c3b6d65f`. The first-person
    hands, arms and the fork's HUD additions are checked in every split
    layout.
11. **UPS-010 Multiplayer.** Merge `3263c03d`.
12. **UPS-011 Release and landing.** Merge `9930e8cc`; advance the baseline
    in `FORK_CHANGES.md` with a new entry that records what upstream added
    and what the fork changed to carry it; refresh
    `settings_upstream_keys.txt`; write the What's New lines; land the
    branch on `main`; watch the release run.

Every milestone from UPS-004 on leaves every shipped build passing, updates
the inventory with each change, and updates the status table before handing
off.

**No time estimate is given.** The last baseline advance was eight files
and took a day. Nothing of this size has been done in this repository, and
UPS-000 and UPS-002 decide most of the rest; each milestone's own plan
gives its estimate and what it rests on.

## Owner's decisions

The owner took every recommendation on 2026-12-27. The plan above is
written to them; do not reopen them without the owner.

1. **Merge 1.1.0, in stages, on a branch.** Not taken: merging it in one
   step, taking selected fixes by hand, or no longer following upstream.
2. **64-bit:** the fork's design stays on every 64-bit build, and
   upstream's is not taken. Not taken: upstream's design on Windows and
   Linux beside the fork's on Apple, or upstream's everywhere, which would
   need the Mac and Apple TV builds dropped.
3. **SDL3 on every platform,** with UPS-000's probes first. Not taken:
   keeping SDL2 on the platforms upstream lacks.
4. **`main` while the branch lives:** ordinary work goes on, and changes to
   the ten broken-up files are kept as small as the work allows. Not taken:
   freezing those files on `main` until the branch lands.
5. **The SDL_GPU renderer** is built off in the first merged release. Not
   taken: a plan to bring the fork's rendering to it before release.
6. **32-bit Windows** stays a shipped download, as upstream also ships both
   widths.
7. **Order after the Core commit:** 64-bit and every platform are restored
   (UPS-003, UPS-004) before upstream's next commit is taken, so that each
   later stage is checked everywhere. Not taken: all nine commits on 32-bit
   Windows first, with the rest restored once.
8. **Upstream's new settings and achievements, closed.**
   License to Kill, Dark LTK, Cheat Hints and Skip Intro do not pause
   achievements (UPS-007). Train Patch and Cutscene Actions do, and none of
   the other Tweaks and Fixes does (UPS-008; both accepted on 2026-12-31).
   The multiplayer Cheats page does not (UPS-010's plan): it acts only with
   two or more players, and Co-Op pauses already.
9. **Stock builds for benchmarks:** the benchmark tools' stock build stays
   at 1.0.2b and gains a 1.1.0 build beside it, so that earlier figures
   still compare. The version the fork shows after the merge is settled in
   UPS-011's plan.
10. **OpenGL ES on Apple TV (2026-12-27, after UPS-000's probe):** the
    merge goes on with SDL3's own OpenGL ES code compiled in for tvOS by
    two compile definitions, since SDL3's CMake build leaves it out there
    ("Go on with it"). Not taken: holding the merge.

## Left to the builder

- How the branch gets CI: a workflow trigger for the branch, or runs
  started by hand.
- The order in which the fork's features are put back on a broken-up file.
- Whether a fork feature moves out of an upstream file into a file of its
  own while it is being put back. `AGENTS.md` prefers that where the
  boundary is clear.
- The SDL3 version is 3.4.18, upstream's pin, on every platform. The
  browser build pins it built from source: UPS-000 found that it builds so,
  and that the toolchain's 3.4.2 lacks `SDL_GAMEPAD_TYPE_STEAM`, which
  upstream uses. The Mac and Apple TV builds pin the same release archive
  (SHA-256 `9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3`):
  UPS-000 found that it builds with the configure lines `macos_build.py`
  and `tvos_build.py` give SDL2, and that its headers declare every SDL3
  name upstream's code uses. Apple TV's build turns SDL3's OpenGL ES on
  with `SDL_VIDEO_OPENGL_ES` and `SDL_VIDEO_OPENGL_ES2` defined on the
  compiler's command line (decision 10); where in `tvos_build.py` is the
  builder's.
- Apple TV's patch for SDL3. Of the three hunks of `sdl2-scene.patch` only
  the second, which passes the remote's Menu to UIKit while the hint is
  set, is still needed (UPS-000, T4); where the rewritten patch lives and
  how `tvos_build.py` applies it is the builder's.
- Which of the fork's `TARGET_N64` guards are removed with upstream's.

## Milestone status

Update this table before handing off. Record evidence in the notes; do not
mark a milestone done without it.

| ID | Status | Notes |
|---|---|---|
| UPS-000 | Done (2026-12-27) | [Its plan](upstream_1_1_0_ups_000.md), accepted on 2026-12-27. The browser probe was run on the Windows laptop, in the owner's Chrome and on the owner's tablet against SDL3 3.4.2 and 3.4.18: B1 to B8 are answered with no stop, B8 says pin 3.4.18, and the game sets its canvas size after creating the window. The Mac and Apple TV probes were written and run on the owner's Mac that day against 3.4.18 built as the fork builds SDL2, the Mac's hidden and Apple TV's in the simulator. Mac: M1 to M8 are all answered yes with no stop, M1, M2, M3, M6 and M7 by the hidden run and M4, M5 and M8 at the owner's sitting; M4 needs the layer's switch set once frames are shown (headroom 1.20 to 4.00, and the owner saw it brighter). Apple TV: T1, T2, T3 and T5 yes with no patch, T7's virtual gamepad yes, T8 yes by its queue. **T6 was a stop:** SDL3's CMake build has no OpenGL ES on tvOS; with two compile definitions and no source change it has, and the owner decided the merge goes on with that (decision 10). At the owner's sitting on the real Apple TV, T2, T6 and T7 are yes (the remote and a DualSense each arrive as a gamepad) and **T4 is no with the hint set**: Menu reached the program, which stayed in the foreground, so the second hunk of `sdl2-scene.patch` is still needed, rewritten for SDL3; recorded, not a stop. T3, the background's events and the tone were asked in the simulator only, and the simulator could not answer T4. Left for the Apple TV stage to check on the game: the rewritten hunk, and whether the `remote` term still matches the remote as SDL3 reports it. `build/sdl3-probe` is deleted from the Mac. |
| UPS-001 | Done (2026-12-27) | [Its plan](upstream_1_1_0_ups_001.md). `15c5ec45` is merged on `upstream-1.1.0`, created from `main` at `7e6909a9` and pushed: the merge is `84789c94`, `b6305332` brings `scripts/port/_binutils.py` from upstream's next commit, which five of the Cleanup commit's scripts already import, and `0659c7e1` deletes the launcher, as upstream did (owner decision, 2026-12-27), with what four inventory entries said of it. Three files stopped the merge and were settled (`.gitignore`, `ai_lint.py`, `record_shaders.sh`); `make_icon.py` stays deleted. Kept although upstream deleted them: the three `ge007.*.sha1` records, which the ROM leak guard reads and which Git removed without a conflict, `nat_test.sh` and `tools/Mods_README.txt`. `compare_win32.py commits origin/main upstream-1.1.0` reported the two 32-bit Windows executables identical in loaded code and data, and they are the same byte for byte; that was at `b6305332`, and the game's source folders differ from the branch's base by nine deleted makefiles before and after the launcher's deletion. CI on the branch, started by hand at `b6305332` and again at `0659c7e1`, passed its three test jobs, the Mac's tests and the browser build, with every packaging job skipped. No game was run and no other package was built. For the next stage: `main` is merged into the branch first, and it has changed `src/game/front.c`, one of the broken-up files, since the branch was made. |
| UPS-002 | Done on 32-bit Windows (2026-12-28); the one fault from the owner's play was closed on 2026-12-30 as the original game's behaviour (UPS-005's Task 8) | [Its plan](upstream_1_1_0_ups_002.md), accepted on 2026-12-27, has what each task did and checked. On the branch: the put-back ledger of 847 rows and its tool; upstream's Core commit merged (`0be4ad3b`, Task 4); the fork's changes to the window, renderer and video files back on upstream's files (`fdb9d356`, Task 5); input, start-up and crash reports, the save with a guard for a damaged file, and the menu changes upstream's files can take (`cc0e0850`, Tasks 6 to 8), so the ledger reads 605 rows back, 194 carried, 35 parked for UPS-003, 13 not needed, none pending; the fork's own SDL2 files on SDL3, the tools and harnesses, and 23 shaders added to the prewarm list (`d2fc1dbe`, Tasks 9 to 11). Checked hidden against `main`'s game: the hand gallery changes 0 of 146 cells; the smoke benchmark shows no cost a frame; the missions' late loads are equal; the pool stress test and the sanitizer mission smoke pass; 169 of 185 harnesses and tests pass at 32 bits, five waiting for UPS-003, UPS-004 or UPS-007. A mission loads up to 0.2 s longer, in upstream's code. A driven play then found and fixed four faults of the merge (`ca1d565e`): two in suspend points, scrambled logo pictures and the achievements build. Not checked: any input device, visible play, sound by ear, 64 bits, any other platform, CI. The owner played the fixed build from `build_win\upstream-1.1.0-play` and found it working; open: the watch-raise animation felt twice as fast after a switch from full screen to a window and back. [What it left for later](upstream_1_1_0_ups_002_lists.md). Upstream's Core commit has no Options menu, watch settings pages, on-screen keyboard or multiplayer set-up menu; its fifth and eighth commits bring them back, and the fork carries its present menus through those stages (owner decision, 2026-12-27). |
| UPS-003 | Done on the branch (2026-12-29): Windows x64 and Linux, with the owner's play of the x64 game and the Linux packages built and checked | [Its plan](upstream_1_1_0_ups_003.md). On the branch at `760e407c`: the Windows x64 and Linux x86_64 games link and run on upstream 1.1.0's files under the fork's 64-bit design. On the x64 game the play sets pass (54 of 54 stages; the other sets 94 of 94 after one fix), with the mission smoke 20 of 20 at both widths and under the sanitizers, the pool stress test's 66 runs, the converter oracle for ten classes, the load census equal across widths and saves loading across widths. The comparison builds agree across widths in 97 of 100 streams with video, Jungle's three as recorded with new pins; against `main`, 17 of 21 lockstep cases differ by two upstream changes (automatic fire two thirds as fast in live play; the solo Shoot-Through Fix off by default). The gate and the cast, overlay, pointer-type and link-time checks pass, and 72 of 73 harnesses. The 32-bit game differs in one object. Beside `main`'s x64 game, hidden: render time up 0.02 to 0.06 ms a frame in three of six cells, loading longer (Dam 131 to 315 ms), no new late load; the hand gallery is the same as the 32-bit game's. The Linux packages (x86_64 and i686; tarball, AppImage, Steam Deck zip) were built in the release images after one fix to the 32-bit build, pass the package test and the ROM scan, and their games play Dam in a container; not tried on a desktop or a Steam Deck. CI on the branch passes its three test legs at `cde721c5`, on its second run. The owner played the x64 game from `build_win64\upstream-1.1.0-play` and reported no fault. The render-time rise beside `main`'s x64 game is not traced (owner's decision, 2026-12-29). Next: UPS-004. |
| UPS-004 | Done on the branch (2026-12-30): the browser, the Mac, Apple TV and the aarch64 container on SDL3, each of the first three played by the owner | [Its plan](upstream_1_1_0_ups_004.md), accepted with its recommendations. On the branch at `c9e597c2`: the browser build links SDL 3.4.18 with a sound pump of its own and keeps `midas.sav` (Tasks 1 to 5). The Mac game builds against the pinned SDL3, passes its checks hidden (mission smoke 20 of 20, play sets 117 and 119, the hand gallery 0 of 146 cells changed beside `main`'s) and is packaged and checked, not published. Three faults found and fixed under `__APPLE__`: four pixels a point in a tool's run, a draw seven times slower with upstream's vertex ring on Apple's OpenGL, and a Metal pipeline made in play. Render ms is level with `main`'s Mac game; Dam loads about 21 ms longer, as on the other builds. The Apple TV app builds on a static SDL3 with the Menu patch and, in the simulator, starts, keeps the store and returns from the Home screen; a category in the fork's file lets the tools' bare runs start (its video smoke passes 19 of 20, Frigate one picture short). The aarch64 image has SDL3 and `x64:a64` is identical in every stream. The 32-bit Windows program is identical in loaded code and data. CI on the branch passes whole at `8d700a56`. The owner's sittings (2026-12-29): the Mac passed; fences drew solid black on every platform of the branch, the iPad's browser ran at 5 to 10 frames a second, and the Apple TV skipped its weapon icons. The first is fixed at `17104f84`. The second try (2026-12-30) showed the other two were not: the Apple TV's captures could not be read back with HDR Output on, and SDL3 doubled the iPad's picture, which also broke its menu cursor. Both are changed at `527cc01a`. At the third try the Apple TV passed and the iPad's cursor was still dead: the page's touch event was one SDL3 does not listen to, changed at `19d88bfc`, which the owner confirmed. Not settled: the iPad's speed beside the published game. Next: UPS-005's own plan. |
| UPS-005 | Done on the branch (2026-12-30): merged, checked and built on every platform, with the owner's play on Windows x64 | [Its plan](upstream_1_1_0_ups_005.md). Accepted with its recommendations. HD Font and the fork's Fonts work side by side, and a damaged font file is refused. Pictures without font files, fences and shot glass are the same before and after, and the cost is inside the runs' range. The 64-bit checks and the branch's CI pass. The owner played the x64 game and found it good; the fast watch raise they met again is the original game's own, the same on `main`. Not seen: HDR Paper White on an HDR picture and VRR on a VRR display. The Vulkan renderer is taken and built nowhere. Next: UPS-006's plan. |
| UPS-006 | Done on the branch (2026-12-30): merged, checked and built on every platform, with the owner's play on Windows x64 | [Its plan](upstream_1_1_0_ups_006.md), accepted with its recommendations. On the branch at `ced19cc0`: `002c4b4a` is merged, a DualSense's triggers have one owner at a time, rumble lasts as long at every frame rate, and the gyro's While Aiming works with Aim Down Sights. The owner played it with a DualSense and found no fault. Every platform builds and passes its checks, and the branch's CI passes. Not seen: an Xbox pad, and gyro, touchpad and lights on the Mac and Apple TV. Next: UPS-007's plan. |
| UPS-007 | Done on the branch (2026-12-31): merged, checked and built on every platform, with the owner's play on Windows x64 | [Its plan](upstream_1_1_0_ups_007.md), accepted with its recommendations. On the branch at `bf307e85`: `d3a70df8` is merged, the fork's pages are on upstream's six menu files, and the carried menu code is gone but for the multiplayer set-up (UPS-010). The Achievements and Updates rows, missing on the branch since UPS-002, are back. Every page was compared with `main`'s and walked by pad, keyboard, mouse and touch. Every platform builds and passes its checks. The owner tried most of its list and all of it worked. Next: UPS-008's plan. |
| UPS-008 | Done on the branch (2026-12-31): merged, checked and built on every platform, with the owner's play on Windows x64 | [Its plan](upstream_1_1_0_ups_008.md), accepted with its recommendations. On the branch at `11274764`: `01e739bd` is merged and guards' scripts run half as often, at the N64's pace, proved to be the only change to play. Train Patch and Cutscene Actions pause achievements, and scenarios that cannot be played yet are greyed. Every platform builds and passes its checks. The owner played it and is content with the changes. Next: UPS-009's plan. |
| UPS-009 | Done on the branch (2027-01-01): merged, checked and built on every platform; the owner waived their play | [Its plan](upstream_1_1_0_ups_009.md), accepted with its recommendations. On the branch at `61c7ebff`: `c3b6d65f` is merged and Co-Op can be picked, for two to four players. Achievements pause in it, aim assist never picks a teammate, the weapon strip sits right in every split, and touch works the split-screen pause menus. One player's game is identical before and after in all 38 play cases, and costs the same. Every platform builds and passes its checks. Next: UPS-010's plan. |
| UPS-010 | Done on the branch (2027-01-01): merged, checked and built on every platform; the owner's play is offered | [Its plan](upstream_1_1_0_ups_010.md), drafted and carried out in one go at the owner's word. On the branch at `9935751a`: `3263c03d` is merged. King of the Hill, Pad Intentions, Capture the Flag and Swop 'n' Pop play, with up to four teams and mirrored arenas, at both widths. The last stand-ins and the last carried menu code are gone. The new pages work by pad, mouse and touch. One player's game is identical before and after in all 38 play cases but for objects' tint, which a stand-in had got wrong on the branch since UPS-002, and costs the same. Next: UPS-011's plan. |
| UPS-011 | Landed (2027-01-01) | [Its plan](upstream_1_1_0_ups_011.md), drafted and carried out in one go at the owner's word. `9930e8cc` is merged, the baseline is upstream 1.1.0 (FORK-150), and the branch landed on `main` as the one merge commit `524a8057`. The published SDL2 game updates itself to the merged one in all eight Windows and Linux downloads and keeps its save. First published as `build-928.3-524a80578528`, where the Mac updates itself and Windows and Linux could not for a fault in how releases were named, older than the merge (FORK-139); `build-929.1-3f097881f0e5` has the mend and every download updates itself to it. |
