# UPS-004: SDL3 on the Mac, Apple TV and the browser

The fifth milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148): the
three builds upstream does not have, brought to SDL3 and to upstream's
Core commit, `9b25caee`, on the `upstream-1.1.0` branch. It follows
[UPS-003](upstream_1_1_0_ups_003.md), which left Windows and Linux
building at both widths. Until this stage is done the Mac, Apple TV and
the browser do not build on the branch.

**Status:** accepted on 2026-12-29 with its recommendations: the owner
asked for Tasks 1 to 5 "once its plan is accepted", which was taken as
the acceptance. Tasks 1 to 10 are done on the branch at `8d700a56`
([What was done](#what-was-done)): the browser build, the Mac game and
the Apple TV app in the simulator link SDL 3.4.18 and play, the Mac
package is built and checked, and the aarch64 container has SDL3.
Task 11's three sittings were held on 2026-12-29: the Mac passed, and
three faults were found elsewhere and changed on the branch at `17104f84`. A
second try on 2026-12-30 found the Apple TV's icons still skipped, the
iPad's menu cursor dead and the iPad still slow; both causes are changed at
`527cc01a`. At the third try, the same day, the Apple TV passed and the
iPad's cursor was still dead, from a second cause changed at `19d88bfc`,
which the owner then confirmed. **The stage is done** (2026-12-30); what it
leaves is under
[Task 12](#task-12-the-stages-close-2026-12-30).

**What the measuring found** ([What was measured](#what-was-measured)):
most of each build already compiles against SDL3's headers. The browser
tree fails in 3 of 455 files, the Mac's in 24 of 572 and Apple TV's in 36
of 498, from seven causes in all, and four of the seven are upstream's own
new lines that no Apple compiler had read. That is compiling only: none of
the three was linked or run. One thing the count cannot show was found by
reading: the browser's own sound output, which the fork built on SDL2's
queue calls, is not connected on the branch at all.

## What the stage does

- **Moves the browser build to SDL3 3.4.18,** built from source by the
  pinned toolchain, with the fork's canvas, pause, touch, storage and
  sound code on it, and `web_asyncify.py` passing against a reviewed list
  written anew for SDL3.
- **Moves the Mac build to SDL3:** the development trees, the release
  tree and its package, the window, the system's fullscreen, HDR Output,
  the hidden window, the file panels and the updater's dialogs.
- **Moves the Apple TV build to SDL3:** a static SDL3 with OpenGL ES
  turned on by two compile definitions (the merge plan's decision 10) and
  one hunk of the old patch carried over, the remote, the store and the
  life-cycle events.
- **Brings the aarch64 development container to SDL3,** which UPS-003
  moved here, and with it the `i686:a64` lines of the equivalence
  runner's expected differences.
- **Carries the new save file to the two places that keep saves their own
  way:** the browser's storage and backup, and the Apple TV store.
- **Brings back the checks that were switched off on the branch** for
  these builds: CI's Mac job, the browser workflow's run on the branch,
  `test_web_logo.py` and `test_web_touch.sh`.

It does not take upstream's next commit, publish a package, deploy the
browser build to Pages, or change what the 32-bit Windows and the Linux
and Windows 64-bit programs do.

## What was measured

On 2026-12-29, with the branch at `34de3c9e`.

**How.** Each tree was configured as its build tool configures it, and
every file was then compiled for syntax alone with SDL3 3.4.18's headers
where the tree had SDL2's. Nothing was downloaded: the headers are the
ones in the branch's `third_party` folder. The browser's tree was done in
the pinned `emscripten/emsdk:6.0.13` image on the Windows laptop with no
network. The Mac's and Apple TV's were done on the owner's Mac over
`ssh mac` (macOS 27.2.1, Xcode 27.3), at low priority, in a scratch folder
under `/tmp` holding a copy of the branch's files; the folder was deleted
afterwards and the Mac's clone was not touched. A file that stops at a
missing include shows nothing after it, and a syntax pass sees no link
fault, no pause and nothing of what the program does.

| Tree | Files | Compile | Want a header the build writes | Fail |
|---|---:|---:|---:|---:|
| Browser, video | 455 | 446 | 6 | 3 |
| Mac, video | 572 | 539 | 9 | 24 |
| Apple TV simulator, video | 498 | 456 | 6 | 36 |

The middle column is `port_buildinfo.h` and `port_whats_new_data.h`,
which a real build makes first; those files are not faults.

**The browser's three files.**

- `port/web/lifecycle.c` (34 errors) includes `<SDL.h>`, declares four of
  SDL2's internal functions (`SDL_ResetKeyboard`, `SDL_SetKeyboardFocus`,
  `SDL_SetMouseFocus`, `SDL_SendMouseButton`) and uses SDL2's names for
  relative mouse mode and button state.
- `port/web/audio_output.c` (28 errors) is the layer that stood in for
  SDL2's audio queue calls.
- `port/src/romdata_tables.c` (3 errors) declares three tables as bytes
  that upstream's headers now declare as records (`headHat_array_8003E464`,
  `c_item_entries`, `PitemZ_entries`). It fails in the browser tree alone;
  why it does not fail in the others was not traced.

**The browser's sound is not connected.** On `main`, `port/src/audio_pc.c`
includes `port/web/audio_config.h` and `port/web/audio_bridge.inl` under
`__EMSCRIPTEN__`: the first sets the browser's period and queue depths and
renames six SDL2 queue calls to the fork's own output
(`port/web/audio_output.js`, FORK-041), the second is the page's bridge
to it. On the branch `audio_pc.c` is upstream's rewrite on
SDL3's audio streams with 5 of `main`'s 10 browser guards put back, and it
includes neither file. Upstream's code calls `SDL_OpenAudioDeviceStream`,
`SDL_PutAudioStreamData` and `SDL_GetAudioStreamQueued`, which the old
renaming would not catch. As it stands the browser game would play through
SDL3's own browser sound at upstream's desktop period.

**Seven causes on the Mac and Apple TV.** The first four are in both
trees.

| Cause | Files | Whose line |
|---|---:|---|
| `port/include/port_game.h` declares `sprintf`, which Apple's headers define as a macro | 21 | Upstream's, new in `9b25caee` |
| `port/src/harness_level.c` declares `strchr` inside a function, against the SDK's | 1 | Upstream's, new in `9b25caee` |
| `port/src/crash_handlers.c` includes `<ucontext.h>`, which Apple's SDK refuses without `_XOPEN_SOURCE` | 1 | Upstream's new file |
| `port/src/video_thread.c` asks SDL2's `SDL_SysWMinfo` for the Mac's window | 1 | The fork's |
| `port/include/port_tvos_remote.h` includes `<SDL.h>` | 10 | The fork's (Apple TV only) |
| `port/src/port_tvos_remote.c` includes `<SDL.h>` | 1 | The fork's (Apple TV only) |
| `port/src/port_tvos.m` includes `<SDL.h>` | 1 | The fork's (Apple TV only) |

UPS-000's Mac probe found the window through SDL3's window property, so
the fourth has its answer already.

**The platform guards came across the merge.** Counted in `port`, `src`
and `include`: `__EMSCRIPTEN__` 172 times on the branch and 175 on `main`,
`__APPLE__` 246 and 242, the Apple TV tests 183 and 180, moved with
upstream's break-up of the files they were in. One guard `main` has is not
on the branch: the form `src/game/stan.c` takes on Apple for clang's
sanitizer (`main`, line 3472). The count sees a guard that is gone, not
one whose body no longer fits.

**What still names SDL2**, by the count of lines that do:

| Where | Lines |
|---|---:|
| `Dockerfile` (the development image still builds SDL2 beside SDL3) | 24 |
| `CMakeLists.txt` (the Mac's and Apple TV's branches: `SDL2_MACOS_ROOT`, `SDL2_TVOS_ROOT`) | 21 |
| `scripts/port/tvos_build.py` and its two tests | 32 |
| `scripts/port/macos_build.py`, `package_macos.py`, its checks and test | 35 |
| `.github/workflows/windows-release.yml` (the Mac job) | 12 |
| `port/fast3d/gfx_hdr.inl`, `gfx_sdl3.cpp` (comments and the Mac's HDR notes) | 21 |
| `tools/pose_lab/pose_lab.cmake`, `tools/rumble_lab/rumble_lab.cmake` (the lines off Windows) | 5 |
| `cmake/emscripten.cmake` (`--use-port=sdl2`), `scripts/port/web_build.py` (the licence notice) | 4 |
| `scripts/port/lp64-arm64.Dockerfile` (`libsdl2-dev`) | 1 |

`scripts/port/web_asyncify_reviewed.txt` has 32 lines, 14 of them naming
SDL2's internals. `scripts/port/tvos/sdl2-scene.patch` is a patch to
SDL2's sources.

**The save file.** Ten files of the web app name `eeprom.bin` and none
names `midas.sav`: `web/src/backup.ts`, its test and
`persistent-files.ts`, six audits under `web/tools` and
`web/tests/filesystem.c`. The Apple TV store keeps every file of
`Data/Saves`, so `midas.sav` falls in its set by its folder, and so would
the `.bak` and `.tmp` files upstream's save code writes beside it; their
size against the store's 400 KB was not measured.

**What the machines have.**

- The laptop has the browser toolchain's image and its cache volume, and
  SDL 3.4.18's source archive inside the `goldeneye-ups` image. The
  branch's worktree has no `web/node_modules`.
- The Mac has Xcode, CMake and Ninja from Homebrew, Homebrew's SDL2,
  Docker, and SDL2 built for both Apple TV SDKs under its clone's
  `build/tvos/deps`. The SDL3 the probes built there is gone. Its clone is
  on `main`, 63 commits behind, and its disk has 14 GB free.

**Carried from UPS-000's probes** ([its record](upstream_1_1_0_ups_000.md#what-the-probes-found)),
each to be checked on the game itself:

- Browser: more functions reach a pause on paper with SDL3 (201 of 1,030
  in the probe, 62 of them through a pointer), nearly all through SDL's
  delay; a message box with two buttons needs SDL's pauses on, which the
  build keeps off; a canvas sized by CSS does not keep the size asked at
  creation; a touch also arrives as a mouse; the wheel's mouse id is not
  fixed; SDL3 sets the page's title.
- Mac: the layer's HDR switch does nothing when set before the first
  frame; the float attribute cannot be read back; a hidden run stays out
  of the Dock with `SDL_HINT_MAC_BACKGROUND_APP`.
- Apple TV: each background event arrives twice; SDL3 supplies the scene
  delegate, where the app's `Info.plist` names the fork's own; the
  remote's Menu needs the second hunk of the old patch; whether the game
  still knows the remote by its shape was not asked; the link line comes
  from `sdl3.pc`.

## Decisions

1 to 6 are the owner's, and were accepted as recommended on 2026-12-29.
The rest are the builder's, written down so that the owner can change
one.

1. **Where the Mac and Apple TV work is done.**
   - **From this session, over `ssh mac` (recommended).** Sources are
     edited on the laptop and a copy of the working tree is sent to a
     folder of its own on the Mac to build and run; commits are made on
     the laptop, so one session writes to the branch. The final builds are
     made from a checkout of the pushed commit, a linked worktree of the
     Mac's clone in a folder of its own. The owner's clone, its `build`
     folder and the other checkouts on the Mac are left alone.
   - **A session on the Mac,** as UPS-000's probes had. It works on the
     files directly. It starts without this session's history of the
     merge, and two sessions then write to one branch.
   Either way a run on the Mac is hidden and out of the Dock, no run reads
   or writes the player's folders, and a game the owner is playing there
   is never stopped ([the 64-bit rules](native_64bit_rules.md#macos-trees-and-checks)).
2. **SDL3 for the Mac's trees.**
   - **3.4.18 from the pinned archive in every tree (recommended),** as
     the release tree and Apple TV take SDL2 today. Every build of the
     fork then has one SDL version, nothing is installed on the owner's
     Mac with Homebrew, and CI's Mac job builds it once and caches it.
   - **Homebrew's `sdl3` for the development trees,** as they take
     Homebrew's SDL2 today. Less to build; its version moves with
     Homebrew and would differ from the release's.
3. **The browser's sound.**
   - **The fork's own output, put back on SDL3's stream calls
     (recommended).** The same seam as before: open, put, queued, clear
     and pause go to `port/web/audio_output.c` in the browser build, with
     the browser's period and queue depths. FORK-041 records why the
     fork does not play through SDL's browser sound: SDL2's ran on the
     game's own thread, so a long frame or a level load buzzed. The
     sound audits are written against the fork's output.
   - **SDL3's own browser sound.** UPS-000's probe heard a tone through
     it. It would retire the fork's output and its audits' figures.
     Whether SDL3's still runs on the game's thread was not read, and
     nothing has measured it on the game.
4. **What is built, and where it goes.** Recommended: nothing is
   published and nothing replaces what the owner has installed.
   - The Mac's release package is built and checked on the Mac and not
     published. The game for the owner's play runs from a folder of its
     own with a copy of the owner's saves. A local build is never offered
     an update ([the update plan](self_update_plan.md)).
   - The Apple TV app goes on the owner's Apple TV under a bundle
     identifier of its own, so the installed game and its saves stay as
     they are. The ROM reaches only that install
     ([the Apple TV plan](apple_tv_plan.md)).
   - The browser build is served on the laptop's network for the sitting
     and is never deployed to Pages from the branch.
5. **The owner's sittings.** The merge plan asks that each of the three be
   played. Recommended, three sittings of about 15 to 20 minutes each:
   - **Mac:** a mission with keyboard and mouse and with a controller,
     the system's fullscreen by the game and by the green button, a
     second start with HDR Output saved on, on the HDR display.
   - **Apple TV:** the remote through the menus and a mission, Menu
     leaving to the Home screen from the game's first screen, a
     controller, the TV button and back.
   - **Browser:** Chrome on the laptop and Chrome on the tablet: a
     mission with sound, touch on the tablet, a save that is still there
     after the page is loaded again.
6. **Downloads, asked before each.** Expected:
   - the Sentry SDK's pinned commit on the Mac, if the release tree's
     copy there is not that commit (a `git fetch`, a few kB to 15 MB);
   - the web app's packages in the branch's worktree
     (`bun install --frozen-lockfile`; from bun's cache on the laptop
     where it has them);
   - the Ubuntu packages an aarch64 image build fetches on the Mac, every
     layer counted.
   SDL 3.4.18's source archive is copied from the laptop to the Mac and
   into the browser build, so it is not downloaded again. CI fetches it by
   its SHA-256 on GitHub's runners.
7. **Order of the work.** The browser first, since it is built on the
   laptop and its sound is the stage's largest unknown; then the Mac;
   then Apple TV, which shares the Mac's fixes; then the aarch64
   container.
8. **Shared files.** A change for one of these builds goes behind
   `__EMSCRIPTEN__`, `__APPLE__` or the Apple TV test, or in a platform
   file, and upstream's line stays as written for the others. After each
   task that touches a shared file the 32-bit Windows program's loaded
   code and data are compared with the task's start, and the 64-bit gate
   is run. UPS-003's last fix showed why: an include moved for every
   platform changed the Windows program.
9. **Upstream's lines that Apple's compiler refuses.** `port_game.h`'s
   `sprintf`, `harness_level.c`'s `strchr` and `crash_handlers.c`'s
   include are guarded for Apple and left as written elsewhere. Whether
   upstream's crash report file is built on the Mac at all, beside the
   fork's Sentry reporting, follows what UPS-002's decision 3 has on
   Windows.
10. **Apple TV's patch.** The second hunk of `sdl2-scene.patch`, written
    again for SDL3's `SDL_uikitview.m`, lives beside the old one as
    `scripts/port/tvos/sdl3-menu.patch`, and `tvos_build.py` applies it
    whole or stops. The old patch goes with SDL2.
11. **The browser's pauses.** The reviewed list is written from SDL3's
    own call graph, each line read against SDL3's source, and no line is
    carried over by name. A function that really pauses is never
    reviewed away. If more of the build is instrumented than with SDL2
    and Render ms rose, SDL's delay is kept out of the instrumented set
    before anything else is tried.
12. **The saves of players who already have one.** The game imports
    `eeprom.bin` the first time it finds no `midas.sav` (UPS-002). The
    browser's storage and the Apple TV store keep both files, a backup
    made by the branch's web app holds `midas.sav`, and a backup made
    before the merge still restores.
13. **CI for the branch.** The Mac test job's condition comes off, its
    SDL3 built from the pinned archive and cached. The browser workflow
    is started by hand on the branch; its deploy runs on `main` alone
    already. `main`'s workflows are not touched before the landing.
14. **SDL2 in the images.** The development image keeps SDL2 beside SDL3
    until the landing, for `main`'s checkouts and the benchmark tools'
    builds of commits from before the merge.
15. **The inventory** is updated on the branch with each change, in the
    entries the change touches (FORK-027, FORK-041, FORK-082, FORK-123
    and FORK-130 above all), and the record of the stage is kept on
    `main`, as in UPS-003. No `WHATS_NEW.md` line is written before the
    landing.

## Tasks

1. **Ready the branch.** Merge `main`. Put SDL 3.4.18's archive where the
   browser build and the Mac's tools take it. Make the folder on the Mac
   (decision 1). Build `main`'s browser build and `main`'s Mac game as
   the "before" of the measurements.
2. **The browser links.** `web_build.py` builds SDL 3.4.18 for the
   browser from the archive, once, in the toolchain's cache;
   `cmake/emscripten.cmake` links it in place of the SDL2 port; the
   licence notice is SDL3's. `port/web/lifecycle.c` on SDL3's public
   calls, with what it took from SDL2's internals done another way;
   `romdata_tables.c`.
3. **The browser's sound** (decision 3).
4. **The browser's pauses** (decision 11): the reviewed list,
   `web_asyncify.py` passing, `test_web_asyncify.py`.
5. **The browser's page.** The canvas's size set after creation, touch
   and mouse told apart as `port/web/touch.c` expects, the two-button
   boxes, the page's title; `midas.sav` in the web app's storage, backup
   and restore (decision 12); the web app's type check, tests and audits;
   `test_web_logo.py`, `test_web_touch.sh`; the room.
6. **The Mac compiles and links.** `macos_build.py` and the Mac's
   branches of `CMakeLists.txt` and the two labs on SDL3 (decision 2);
   the four causes (decision 9); `stan.c`'s guard; the link and
   `macos_link_check.py`; the headless and video trees.
7. **The Mac's window.** The window from SDL3's property, the system's
   fullscreen, HiDPI, the hidden window out of the Dock, HDR Output from
   the first frame, the ROM and save panels and the dropped file, the
   updater's dialogs, the controller's trigger effect. Each Mac branch
   UPS-002 moved by reading is compiled and exercised here.
8. **The Mac's checks and package.** `macos_harnesses.sh`, the gate and
   the clang narrowing list on the Mac tree, `lp64_boot.py`, the platform
   cases, the mission smoke and the play sets; `package_macos.py`, its
   checks and test; CI's Mac job (decision 13).
9. **Apple TV.** `tvos_build.py` builds a static SDL3 with the two
   definitions and the Menu patch (decision 10); the three files on
   SDL3's header; `SDL_main` and the virtual joystick under their SDL3
   names; the scene delegate the `Info.plist` names; a life-cycle handler
   that does nothing the second time; the remote's shape; the store with
   `midas.sav` and its neighbours measured against the limit; the app in
   the simulator; `test_tvos_build.py`, `test_tvos_cmake.py`.
10. **The aarch64 container.** `lp64-arm64.Dockerfile` with SDL3 from the
    pinned archive, built on the Mac under the branch's own image name;
    the gate there; the `i686:a64` and libm lines of
    `lp64_equiv_expected.txt`; the guides that name the `goldeneye` image.
11. **Verify** as below, with the owner's three sittings (decision 5).
12. **Record.** The inventory on the branch, this plan's record, the
    merge plan's status row, FORK-148, the Mac, Apple TV and web target
    plans' status tables, and what is left for UPS-005.

## Verification

Of the merge plan's ten items this stage must meet 9 and 10, with 2, 3 and
6 still holding everywhere, and 7 and 8 as below.

- **Nothing else moved.** The 32-bit Windows program is identical in
  loaded code and data at the stage's end to its start
  (`compare_win32.py`), or each difference is explained. The 64-bit gate
  and the harnesses pass as UPS-003 left them.
- **Browser:** `web_build.py video` and `files` link; `web_asyncify.py`
  passes; the web app's type check and tests; the workflow's audits
  (launcher, room, startup, stage, touch, storage, filesystem, sampler);
  the sound audits; a ROM smoke of the core build. Render ms on the
  branch beside `main`, played twice in opposite order.
- **Mac:** the headless and video trees build with no new warning; the
  gate, `narrowing --check` and `lp64_boot.py --expect-run`;
  `macos_harnesses.sh`; the platform cases with the Dock watch on; the
  mission smoke 20 of 20 and the play sets; the hand gallery beside
  `main`'s Mac game on the same Mac, every differing cell looked at; a
  hidden smoke benchmark and `late_load_audit.py` beside `main`'s Mac
  game; the package's checks.
- **Apple TV:** the device's and the simulator's SDL3 build; the app
  builds and starts in the simulator and plays a stage there; the build
  tool's tests.
- **Saves:** a browser storage and an Apple TV store that hold only
  `eeprom.bin` come up with the player's game; a `midas.sav` written on
  one platform loads on another.
- **aarch64:** the gate in the container, and the equivalence runner's
  `i686:a64` cases with every expected difference's cause named.
- **The owner's sittings** (decision 5).

Not checked in this stage: a published package, the Pages site, a Steam
Deck, multiplayer with more than one player, and the Menus stage's rows
on Apple TV (`test_tvos_menu_rows.py`, UPS-007).

## Stops

The builder stops and asks the owner when:

- SDL3 lacks something one of the three builds needs and the only way to
  it is a change to SDL3's own files beyond the Menu hunk;
- a function the browser build calls through a pointer really pauses;
- the browser's Render ms, or the Mac game's frame cost or load, is worse
  than `main`'s beyond the runs' range and keeping SDL's delay out of the
  instrumented set does not settle it;
- a player's existing save would not come across in the browser, on Apple
  TV or on the Mac;
- a fix for one of these builds cannot be had without changing the 32-bit
  Windows program or the Linux and Windows 64-bit ones;
- the Mac's free disk, 14 GB today, will not hold the trees;
- signing or installing on the Apple TV needs more of the owner's Apple
  account than `tvos_build.py` uses today;
- a download is needed that decision 6 does not name.

## Estimate

About 6 working sessions, and it could be 4 to 10, with the owner's three
sittings beside them. It is a guess, resting on: 63 failing files in
seven causes, most of them one line each; UPS-003, guessed at 8 sessions
and done in the sessions of two days; and three things whose size is not
known until they run, the browser's sound, the browser's pause list and
what each game does when it first starts on SDL3. The first figure worth
trusting comes when the browser build first plays, at the end of Task 3.

Jobs measured so far: the syntax pass over the browser tree took 34
seconds on the laptop, and over both Apple trees 15 seconds on the Mac
with the copy of the files. CI's browser run takes about 9 minutes and its
Mac job about 16. A browser build, a Mac release tree, an SDL3 build for
Apple TV and the aarch64 image are not timed on this branch; each gets its
estimate when it starts.

## For the landing

- SDL2 leaves the development image, `tvos_build.py`'s old patch and the
  workflows (decision 14).
- The Mac's package holds SDL3's library in place of SDL2's. That the
  in-game update from the last SDL2 release carries it is checked before
  the merged release, in UPS-011.
- The Apple TV app goes back to its own bundle identifier.
- A browser player's stored `eeprom.bin` is imported at the first start
  on the merged build; the Pages site is deployed from `main` only.
- The render time measured beside `main`'s x64 game in UPS-003 is not
  traced (owner's decision, 2026-12-29).
- The fault from the owner's play of UPS-002 (the watch-raise animation
  after a window switch) is still to trace, and the Mac game is checked
  for it at its sitting.

## What was done

### Tasks 1 to 5: the branch readied, the browser build on SDL3 (2026-12-29)

On the branch at `4a87a7a8`, after a merge of `main` (`3a667363`, no
conflict). The browser build links SDL 3.4.18, plays with sound, passes
the pause check and keeps the new save. Nothing was downloaded, nothing
is deployed, and the Mac and Apple TV are untouched: Task 1's folder on
the Mac and `main`'s Mac game are left for Task 6.

**Task 1, the branch readied.** SDL 3.4.18's source archive was copied out
of the `goldeneye-ups` image to `build/web/downloads` and checked against
the pinned SHA-256. `main`'s browser build was made from an export of
`3a667363` as the "before" (its runtime 4,228,675 bytes). The worktree's
`web/node_modules` was a directory junction to the main checkout's
installed packages (the same `bun.lock`), and the audits ran in the
installed Chrome, so neither `bun install` nor a Playwright browser was
fetched (decision 6).

**Task 2, the browser links.**

- `scripts/port/web_build.py` builds SDL 3.4.18 from the archive with the
  pinned toolchain, static and without threads, once into the toolchain's
  cache volume (about 20 seconds), fetching the archive only when
  `build/web/downloads` has none with the pinned hash; every container
  runs without a network. `cmake/emscripten.cmake` takes it from
  `SDL3_WEB_ROOT` in place of `--use-port=sdl2`; the notice names SDL
  3.4.18.
- `port/web/lifecycle.c` is on SDL3's calls, with 3.4.18's internals
  declared for the focus code as SDL2's had been.
- Not in the plan: six functions upstream 1.1.0 calls without a prototype
  joined `port/generated/web_prototypes.json` (211 declarations), since
  WebAssembly refuses a call whose signature differs; `romdata_tables.c`
  is compiled without that header; and `portInputMouseLocked`, which only
  the browser's menus call, was lost when upstream broke up `input_pc.c`
  and is in `lifecycle.c` now.

**Task 3, the browser's sound** (decision 3). The plan understated this.
Upstream 1.1.0 does not only call SDL3's streams where 1.0 called SDL2's
queue: it took the mixing off the game's thread, to a thread of its own
that mixes by the wall clock. A page has no threads. The browser build
therefore keeps a pump on the game's thread, as before the merge
(`port/web/audio_bridge.inl`, called once a field), mixing with
upstream's `portAudioRenderFrame` and queueing to the fork's worklet
output, whose calls in `port/web/audio_output.c` are its own now. The
hooks in `port/src/audio_pc.c` are all under `__EMSCRIPTEN__`. FORK-041
has the detail.

**Task 4, the browser's pauses** (decision 11). The first link had 505
functions reaching a pause, 104 of them called through a pointer. Three
causes, none a review:

- SDL3's delay pauses when its Asyncify hint is on. `portWebSwapYield`
  turns the hint off at the top of `main`, before SDL's first call, and
  the link is told the delay never pauses, from a new list
  (`scripts/port/web_asyncify_removed.txt`) that `web_asyncify.py` checks:
  a listed function must be in the runtime and call a pause itself.
- Upstream's `main` calls `setjmp` for the soft reset, which makes every
  later call in `main` a call through a pointer. The soft reset works on
  Windows only; the browser build compiles the `setjmp` out.
- The second player's window's swap, called through a pointer, reached the
  icon capture's pause. A page has one canvas; it is compiled out there.

The reviewed list is written anew: 13 lines where `main` has 23. The
check reads 143 functions reaching a pause by direct calls, 13 called
through a pointer, all reviewed (`main`: 163, 23). A recorded run made
25,940 pauses on 6 stacks, all of direct calls. FORK-130 has the detail.

**Task 5, the browser's page.**

- The page keeps, backs up and restores `Data/Saves/midas.sav` beside
  `eeprom.bin` (decision 12): a backup takes it only when it is whole (no
  NUL byte, a folder heading), and a restore removes the writer's `.bak`
  and `.tmp`. A backup exported from `main`'s build and imported into the
  branch's came back with `eeprom.bin` unchanged and a whole `midas.sav`
  made from it.
- **A fault from UPS-002, fixed.** `frontWebFileMenuMetric`, which tells
  the page the file screen is up, had been carried into
  `ups_menus_front.c` beside copies of two of `front.c`'s variables that
  nothing sets, so the page never showed Import Save and Export Save. It
  is in `front.c` again. The dead copies, and four more unused ones
  there, are left for the menus' stage.
- **A fault of SDL3 in a page, fixed.** SDL3's own borderless mode puts
  the canvas alone in the browser's fullscreen at the player's next key
  or tap, over the page's buttons, whenever `midas.ini` has no
  `fullscreen=windowed`, as a backup from the desktop game has not. In a
  page the game no longer asks SDL for fullscreen (`borderless_emulated`
  in `gfx_sdl3.cpp`, as on the Mac).
- The probes' page items, on the game: the page's title and the canvas's
  size are the same on both builds (1440x900 asked and shown), and the
  file screen's audit passes with a touch screen as with a mouse, on both.
  Not opened in a page: the boxes with more than one button (About, the
  consent for Enhanced text). With SDL's pauses off a box is the page's
  `alert`.

**Checked** on the laptop, in headless Chrome, on the final runtime
(4,899,489 bytes):

- `web_build.py video` with the pause check and the logo audit;
  `--callback-types` (455 of 455 units) and `files` before the last two
  fixes.
- The web app's type check, its 320 unit tests, `verify:site`, and CI's
  eight site tests (launcher, room, startup, stage, touch, storage,
  filesystem, sampler).
- With the builder's ROM, read by local pages only: the launcher's game
  audit (ROM recall, reload, Dam with sound, focus and the watch, no
  upload), the file screen's save audit, and the two sound audits: the
  output on the render thread, twelve seconds of Dam with no gap and no
  jump and one underrun, a silent pause, the sound back after it, and of
  three forced stalls only the 600 ms one leaving a fault, a soft silence.
- `test_web_asyncify.py` (14), `test_web_logo.py`, `test_web_logo.sh
  --web`, `test_web_touch.sh`, `test_web_spike.py`,
  `test_web_prototypes.py`, `test_web_menu_pointer.sh`,
  `test_save_transfer.sh`, `native-backup-audit.ts`, the marker check.
- The other builds: the 32-bit Windows game is identical in loaded code
  and data with these changes and without (`compare_win32.py commits HEAD
  WORKTREE`); the 64-bit gate compiles 447, 566 and 519 files with none
  failed, `narrowing` 0, `unprototyped` 1 allowed; `lp64_casts.py check`
  and `lp64_overlays.py check --no-defects` pass.

**Cost**, `bench-audit.mjs` in headless Chrome on ANGLE's Direct3D 11,
the three smoke scenarios, three repeats, each build played twice in the
order branch, `main`, `main`, branch:

| Scenario | Render ms, `main` | branch | Game ms, `main` | branch | Draws | Load ms, `main` | branch |
|---|---:|---:|---:|---:|---:|---:|---:|
| Cradle | 1.34, 1.36 | 1.24, 1.21 | 0.50, 0.53 | 0.51, 0.50 | 208 to 203 | 99, 125 | 104, 112 |
| Dam | 0.88, 0.89 | 0.82, 0.82 | 0.49, 0.50 | 0.49, 0.51 | 94 to 96 | 127, 123 | 206, 205 |
| Temple, four players | 1.18, 1.19 | 1.04, 1.04 | 0.78, 0.78 | 0.79, 0.78 | 165 to 130 | 61, 62 | 62, 64 |

Render ms is 7 to 12% lower on the branch, beyond the runs' range, and
Game ms is level. The draw counts move as the desktop game's did in
UPS-003, so this is the merge as a whole and not SDL3 alone. Dam loads 80
ms longer, as on the desktop: upstream's work at load, before play.

**Not verified:** a tablet, a phone, a real touch screen or a controller;
the sound by ear; SDL3's own sound output, which no run reached; a visible
browser window; another browser than Chrome; CI's browser run, which
runs on `main` and on pull requests and so has never built the branch,
where the tool fetches SDL3's archive itself. `web/tools/runtime-audit.mjs`,
which no workflow runs, fails the same way on `main`'s build and was left.

**Estimates.** A browser build was guessed at 5 to 10 minutes and takes
about 2 (3 with `--callback-types`). A benchmark pass of nine runs takes 7
minutes, the 32-bit comparison 4 and the gate with its checks 5.

**Next:** Tasks 6 to 8, the Mac.

### Tasks 6 to 8: the Mac on SDL3 (2026-12-29)

On the branch at `c9e597c2`, after a merge of `main` (`7dc4e1a5`, no
conflict). The Mac game builds against SDL 3.4.18, plays, and is packaged
and checked. All of it was done from the Windows laptop over SSH
(decision 1), on a copy of the sources in a folder of its own on the Mac
(M4 Max, macOS 27.2.1, Xcode 27.3); every run was hidden and out of the
Dock, with folders of its own. The owner's clone and its `build` folder
were read (the ROM, SDL's archive, the Sentry SDK's checkout) and not
written. Nothing is published or installed.

**Task 6, the Mac compiles and links.** Every Mac tree links the SDL
3.4.18 that `macos_build.py` builds from the pinned archive
(`--sdl-only` for a development tree); `CMakeLists.txt` looks in
`build/mac/deps/sdl` and nothing comes from Homebrew (decision 2). The
causes the plan counted were guarded for Apple and left as written
elsewhere (decision 9): `port_game.h`'s `sprintf`, `harness_level.c`'s
`strchr`, `crash_handlers.c`'s `<ucontext.h>`. Three more showed once the
files compiled that far: `watch_internal.h` names a structure before the
two prototypes that take it (for every build; no program changes), and
under `__APPLE__` `front.c`'s file-select function returns a value and
`propobj.c`'s monitor audit turns `-Wformat` off around one `fprintf`.
`stan.c` needed nothing: the debug block its Apple guard sat in on `main`
is gone with upstream's file. `build/mac/headless` and `build/mac/video`
build with the two warnings `main` has, and `macos_link_check.py` passes
(706 and 702 weak references, 0 strong).

**Task 7, the window.** The `NSWindow` for the system's fullscreen comes
from SDL3's window property (`video_thread.c`); the rest of the Mac's
window code had come across in UPS-002's `gfx_sdl3.cpp`. What a hidden
run can show passed: the platform cases with the ROM (`OK (16 checks)`,
the Dock watched, HDR Output's case among them), the window exercise
under the Main Thread Checker, and 40 of 40 quit runs joining the render
thread. The panels, a dropped file, the fullscreen seen, HDR Output on
the screen, the updater's dialogs and the trigger effect are a person's
checks and wait for the sitting.

**Three faults the checks found, each fixed under `__APPLE__`:**

1. *Pixels a point.* Upstream 1.1.0 sets `allow_hidpi` on every platform,
   which overrode the fork's rule that a run with `GE_WINDOW` set draws
   one pixel a point: the hand gallery refused its captures, which came
   out 3840 x 2160. The block is compiled out on Apple (`video.c`).
2. *The draw was seven times slower.* Upstream 1.1.0 streams vertices
   into a ring with `glBufferSubData`. Apple's OpenGL is drawn through
   Metal, and that call into a buffer a queued draw still reads waits for
   the GPU at every draw: Cradle took 10.3 ms a frame to draw against
   1.4. A Mac and an Apple TV keep the per-draw `glBufferData` they had
   (`gfx_opengl.cpp`); `GE_GLSTREAM=1` is the ring. `GE_GLSTREAM=2`
   measured about a fifth quicker than the per-draw upload and is left
   for a change of its own.
3. *A pipeline made in play.* Upstream's solid-core pass draws a blending
   program with blending off, which on a Mac is a second Metal pipeline
   the warm-up did not make: 52.6 ms in play on Bunker 1. The warm-up
   draws it too (`gfx_mac_pipelines.inl`).

A fourth was in a tool: the hand gallery's frame cap, which counts the
pump's retraces, was reached at 84 of 108 views, since the merged game
pumps about twice as many while it loads. The cap is a hundred times
higher.

**Task 8, checks and package.** Gate: 450 and 503 files, 0 failed;
`narrowing --check` passes with 31 narrowings in 18 files (two fewer).
`lp64_boot.py` ran 600 frames; `macos_no_rom.sh` passes;
`macos_harnesses.sh` 71 passed, 2 skipped by name, 0 failed. Mission
smoke: 20 `PASS` headless and with video. Play sets: 117 of 117 headless
and 119 of 119 with video, both sound captures with signal. The budget
check fails only on four FORK-146 tables with no budget line, as on
`main`. Rumble Lab builds and its hidden self-test passes.

*Pictures:* the hand gallery of the branch's game beside `main`'s, both
rendered on the Mac: `Changed cells: 0 of 146`.

*Frame cost* (`bench.py run --smoke --hidden`, three repeats, `main`
built against SDL2 then the branch, one session; hidden figures):

| Scenario | Render ms, `main` | branch | Load ms, `main` | branch |
|---|---:|---:|---:|---:|
| Cradle, default preset | 1.40, 1.46, 1.43 | 1.33, 1.36, 1.38 | | |
| Dam, default | 1.29 | 1.27 | 48 | 69 |
| Temple, four players, default | 1.93 | 1.87 | 26 | 27 |
| Cradle, matched preset | 0.73 | 0.66 | | |
| Dam, matched | 0.44 | 0.43 | 30 | 51 |
| Temple, matched | 0.57 | 0.52 | | |

Frames a second differ by less than the runs' own range (3 to 11%).
**Dam loads about 21 ms longer,** the rise the Windows game and the
browser build show since the merge. It is the one figure worse than
`main`'s. The plan's stop names a worse load, so it is put to the owner
here; it is before play, and it was not traced.

*Late loads* (`late_load_audit.py --no-pack`, 26 stages, cold, beside
`main`'s game): 16 stages log the same late events, 10 log fewer (the
six arenas 4 fewer uploads each), none logs more, and the branch logs no
late pipeline where `main` logs five.

*The package:* `macos_build.py` built the release tree and
`package_macos.py` the image, 4,523,154 bytes, and the update archive,
4,476,197 (the published release's are 3,849,149 and 3,792,948).
`package_macos.py check` `OK (6 checks)` with the ROM and `OK (5 checks)`
without; `rom_leak.py scan` `OK: no ROM in 67 files`. Not published.
On this Mac the tool's `xcrun --show-sdk-version` fails while the
selected SDK is the Command Line Tools', so the first run stopped after
the link; with `SDKROOT` naming Xcode's SDK it runs whole. `main`'s tool
makes the same call and would stop the same way; the tool is unchanged.

*CI:* the Mac job of `windows-release.yml` runs on the branch again,
builds the pinned SDL3 before the video tree and installs no SDL from
Homebrew (decision 13). It has not run with these changes.

**Downloads** (asked first, decision 6): the Sentry SDK's pinned commit,
fetched by the release build tool, twice since the tool ran twice; the
commit was already there.

### Tasks 9 and 10: Apple TV and the aarch64 container (2026-12-29)

**Task 9, Apple TV, in the simulator.** `tvos_build.py sdl` builds a
static SDL 3.4.18 for the device and the simulator, with OpenGL ES put
back on the compiler's line (SDL's CMake turns it off for tvOS) and
`scripts/port/tvos/sdl3-menu.patch`, one hunk written again for SDL3
that passes the remote's Menu on to UIKit while the game asks (decision
10). The app's scene delegate is SDL3's own and the fork's is gone.
SDL3 sends each life-cycle event twice, so the handler takes a repeat as
nothing. The remote's code has SDL3's names.

*A fault found and fixed:* the tools run the bare video executable in
the simulator, and SDL3 starts the game only when a scene connects,
which a process the system did not launch as an app never gets. Every
video mission sat until its 953 s limit with an empty log. A category in
the fork's `port_tvos.m` on SDL's scene delegate gives no delegate name
when the bundle's path does not end in `.app`, and SDL then takes its
delegate without scenes, as SDL2 did. No file of SDL's is changed for it,
so it is not the plan's stop.

*Checked:* the four trees build with the two linker warnings `main` has;
the app builds; no ROM in it; it stops without a ROM; `lp64_boot.py` ran
600 frames; the headless mission smoke 20 `PASS`. The app starts on a
3840 x 2160 drawable with OpenGL ES 3.0, keeps the store (`OK: restored
3 files`, 2,446 bytes against the 400 KB limit), and comes back from the
Home screen drawing, with one flush of the store on the way out and one
in the background. The eleven `test_tvos_*` scripts pass on the Mac. At
90 s the app is still at "Preparing weapon icons", whose stage the
simulator's renderer fails, as `main`'s record has it.

*One mission short in the simulator's video smoke:* at 10,000 frames,
where `main`'s record has 20 `PASS`, the branch has 19, twice: Frigate
draws 29 of the 30 pictures asked, at about 7 s a picture in Apple's
software renderer. Frigate alone on `main`'s build and the branch's,
started together, drew 18 pictures against 17, twice, so the branch is
about one picture behind there. Not traced; the longer load is one
candidate. Single runs were no guide (`main`'s build drew 33, then 19,
with the Mac in other use). CI does not make this run.

**Task 10, the aarch64 container.** `lp64-arm64.Dockerfile` builds SDL
3.4.18 into the image, which on the branch is `midas-lp64-arm64-ups`. It
was built on the Mac on top of the existing image: apt's lists, 37.6 MB
(the guess was 35 to 60), and four packages, 368 kB; SDL's archive came
from the laptop. The recipe's build from Ubuntu's base image was not
run. In it: the gate compiles 447 and 566 files, 0 failed; the narrowing
and prototype checks pass.

*The comparison runs* (38 cases twice, every run agreeing with itself):
`x64:a64` is identical in `sim`, `gfx` and `snd` under both profiles
and in the headless `sim`. `i686:x64` and `i686:a64` differ in
`stage-jungle` alone, as recorded. In `lp64_equiv_expected.txt` the six
`i686:a64` lines took the `i686:x64` lines' pins, and the libm pairs'
lines follow the branch's streams (three removed, five added), each with
a removing run: the two widths of a build with libm's `atanf` and `cosf`
and the in-tree rest match in all but Jungle.

*A fault of `main`'s, found and left:* the Mac's comparison build
matches the aarch64 one in `sim`, `snd` and default `gfx`, but under
`--profile all` every case's `gfx` differs in one call, the colour
grade's settings: with HDR Output on, a Mac's peak is 1 and Linux's is
the profile's 5. `main`'s two builds, made for this, differ in the same
call with the same digests. The guide says that pair must be identical;
no line was written for it.

**The other builds:** the 32-bit Windows program is identical in loaded
code and data with and without the two steps' changes
(`compare_win32.py`); the 64-bit gate over the three laptop trees
compiles 447, 566 and 519 files with 0 failed.

**Not verified:** anything a person must see or hear on the Mac (the
panels, the fullscreen, HDR Output, the updater's dialogs, the trigger
effect, sound, the watch-raise speed after a fullscreen switch);
anything on the Apple TV itself (the remote, HDR Output, sound, the
store, the weapon icons, the frame cost); the simulator's video play
sets and an `a64:tvos` comparison; `test_sentry_macos.py`, which
downloads `sentry-cli`.

**Found and left for a later stage:** a multiplayer stage's log line
"cheats from the Cheats page:" prints uninitialised bytes, since the
function that fills the names is an empty stand-in on the branch
(`port_pending.c`); fixing it changes the 32-bit Windows program.

**Estimates.** The first Mac job was guessed at 65 minutes and took
about 50. A pass of the Mac's measurements was guessed at 45 and then 25
minutes and takes about 9. The simulator's video smoke takes about 14
minutes, as `main`'s record says, once it runs at all.

**CI on the branch.** `Native builds and provenance` was started by
hand on the branch (it publishes nothing off `main`) and passes whole
at `8d700a56`: the Mac job, with its release tree, package, crash
cases and the tvOS simulator app, and the three Linux test legs. It
took three runs and two fixes, both on the branch. At `a88a2ad7` the
Mac job failed in two cases of `test_tvos_cmake.py` that configure a
macOS video tree: the workflow built the pinned SDL3 after that step,
so the step was moved ahead of it (`dacc7c74`). At `dacc7c74` the Mac
job passed and the Linux harness leg failed in
`test_lp64_overlays.py`: the cast Task 6 put around
`harness_level.c`'s `strchr` for Apple is a new stored site, which
now has its reviewed line and the test's pinned count of 348
(`8d700a56`). The step's own run of `lp64_overlays.py check` had
printed that site as unreviewed and it was missed.

### Task 11, the first sittings (2026-12-29 and 2026-12-30)

| Sitting | The owner's words | What followed |
| --- | --- | --- |
| Mac, on a copy of their saves | "Nothing, Mac was fine" | Passed. The log shows three starts, no crash, 120 frames a second and HDR Output on from the second start. The owner did not answer the list line by line |
| Browser, Chrome on the laptop | the fence near the end of Dam "showed black boxes where it should be transparent" | Fixed |
| Browser, Chrome on an iPad | "super laggy on iPad even in menus of like maybe 5-10 fps" | Cause measured on a Mac, changed; wants the iPad |
| Apple TV, its own app | "The icon generation step was at 0 then skipped" | Cause found in the simulator, changed; wants the Apple TV |

**1. Black boxes in fences, on every platform of the branch.** Upstream's
solid-core pass draws a railing or a chain-link fence solid and leaves the
holes to a discard in the shader. Its Core commit has the discard but not
the line of `gfx_cc.cpp` that turns it on, which comes in its Vulkan, HDR
and HD Font commit (`172bc0d3`, UPS-005). The branch has that line now,
word for word. It was missed in UPS-002 and UPS-003, whose pictures showed
no fence up close. Seen right after it on the 32-bit Windows game, the Mac
game and in Chrome, against `main`'s picture (FORK-057).

**2. The iPad.** The browser build took upstream's vertex ring, which this
stage had turned off for the Mac and Apple TV alone. A browser on an Apple
device draws through the same Metal: Dam in WebKit on the Mac took 39 ms a
frame with the ring and 20 without, and Chrome on the Windows laptop the
same with either. The ring is off in the browser build too (FORK-130).

**3. The Apple TV's icons.** The stage draws each icon twice and gives up on
all of them when a repeat differs by one value. Apple's OpenGL ES differs by
a pixel now and then: 3 to 6 values of 9.4 million in the simulator, where
the stage had never finished on `main` either (TV-003). A repeat may now
differ by about one pixel's worth in all (FORK-019). With a longer time
limit, for the check only, two simulators made all 38 icons, each in about
127 seconds; the stage's own limit is 60, which a simulator does not meet
and `main`'s app met on the Apple TV with 7.7. That this is what stopped it
on the device was a guess, and wrong: see the second try below.

**Checks:** the 64-bit gate compiles 447, 566 and 519 files with 0 failed;
the cast, overlay and marker checks and `test_icon_progress.sh` at both
widths pass; the x64, Mac and Apple TV device trees build. The 32-bit
Windows program is no longer identical to the one before Task 11: it had
the first fault too, and shares the icon rule.

*Cost.* Nothing moves beyond the runs' range on Windows (`bench.py --smoke
--hidden`, before and after; the table is in FORK-057); the browser's Render
ms in Chrome is 1.18, 0.77 and 1.05 for Cradle, Dam and Temple, no higher
than Tasks 1 to 5 measured; Dam loads nothing new in play.

For UPS-005: its merge brings the line of fault 1 again, the same text in
the same place.

### Task 11, the second try (2026-12-30)

The owner's words: "Preparing weapon icons still skipped on apple tv. And
the chrome on iPad now seems like I cannot move the cursor in menus; the
framerate is improved but still seems slower that it used to be."

**1. The Apple TV's icons: fault 3 above had the wrong cause.** The game's
log, kept this time, says "empty/clipped icon 1" and OpenGL error 0x0500.
HDR Output gives every target a half-float picture, and OpenGL ES refuses
to read one back as bytes, so each capture was blank. The simulator has no
HDR Output; with its targets made half-float by a temporary switch it
failed with the same line and error. HDR Output now waits until the icons
are made (`gl_hdr_sync`, tvOS only, FORK-019). Confirmed on the owner's
Apple TV at the third try, below.
`main` has the same code since TV-006, so a fresh install of its app on a
television with HDR should fail the same way; that was not tried. The
stray-pixel rule stays, for the simulator, and does not cure it there:
later runs were still refused at icon 1.

**2. The iPad's speed, and part of its cursor's fault** (the rest is under
the third try). Upstream turns `allow_hidpi`
on for every platform. The page already sizes the framebuffer in the
screen's real pixels, and SDL3 multiplied that by the density again: an
iPad drew 4096x3072 for 2048x1536, with the pointer on another scale. The
line is compiled out in the browser build (FORK-130).
`touch-game-audit.mjs` at an iPad's size failed on the framebuffer before
and passes whole after, in Chrome on the laptop and in WebKit on the Mac;
it passes at a phone's size too, and `menu-pointer-audit.mjs` passes. This
stage had not run the touch audit; the benchmark's page and the laptop both
have a density of 1, which hides the fault.

**Speed beside the published game**, WebKit on the Mac, Dam walk, mean frame
interval: at 1024x768 19.2 and 19.0 ms published, 17.6 the branch (one
run). At 2048x1536 the branch takes 18.9 and 18.6; the published game's run
at that size gave no result in three tries, so an iPad's full size is not
compared.

**Checks:** the 32-bit Windows program is identical in loaded code and data
to the one before; the 64-bit gate compiles 447, 566 and 519 files with 0
failed; the Mac, Apple TV device and simulator trees build. CI passed whole
at `17104f84`; its run at `527cc01a` was still going when this was written.

### Task 11, the third try (2026-12-30)

The owner's words: "I still cannot drag the cursor around on iPad. Icon
generation on the apple tv is now fixed."

**1. The Apple TV passes.** Its log says "prepared 38/38", ready after 8.7
seconds, and HDR Output on after the stage.

**2. The iPad's cursor had a second cause.** The page's touch overlay gave
SDL the finger's place as a `mousemove` event. SDL2 listened to that; SDL3
listens to the canvas's pointer events alone, so no finger had moved the
menu cursor since Task 2. The overlay sends a `pointermove` of a mouse now
(FORK-028). The change is in the page; the game's program is the same file.

*Why the touch audit had passed.* It reached Dam by taps, and a tap also
presses A, on a row the menus highlight by themselves. That it showed the
menus "worked by the touch cursor", as the branch's inventory said after the
second try, was wrong. It now drags a finger and reads the game's own
cursor: before the change the cursor stayed at (155, 128) through four
points, after it is within half a unit of each. The page fixture listened to
`mousemove` as well and now listens as SDL3 does.

**Checks:** `touch-game-audit.mjs` passes whole in Chrome at an iPad's and a
phone's size and in WebKit on the Mac at an iPad's; `menu-pointer-audit.mjs`,
`touch-slider-audit.mjs`, 320 unit tests and the page fixture pass. So do the
007 slider, list, weapon-list and naming steps of `touch-options-audit.mjs`;
its Player Options step fails on the published game too (its seats no longer
wait), and its bind and device steps were not run. CI passed whole at
`527cc01a`.

**The fourth try, of the iPad alone (2026-12-30).** The owner's words: "The
cursor works on iPad now". They said nothing of the speed.

### Task 12, the stage's close (2026-12-30)

The merge plan calls the stage done when its verification 9 and 10 hold and
each of the three has been played. The owner has played missions in the Mac
game and in the browser. On the Apple TV the app is seen to start, make its
icons, bring HDR Output on, answer the remote's Menu through the file select
and leave for the Home screen, 60 frames a second there; the last try's log
has no mission after the icons. Its mission record has three attempts at
Dam, no kills and no completion: one for each install's hidden icon stage,
as far as can be told. A mission left by closing the app counts nothing. The
owner then wrote: "I had already played in a mission on the apple tv in the
run before the icon fix; I am ok taking that as evidence." The stage is
closed on that; the build they played differs from the last one by HDR
Output's wait for the icons, and no log of that mission was read.

| Asked for under Verification | At the close |
| --- | --- |
| Nothing else moved | The 32-bit Windows program differs from the stage's start by Task 11's fence line and icon rule alone, both meant; the two later tries changed nothing in it. The 64-bit gate compiles 447, 566 and 519 files with 0 failed |
| Browser | Held (Tasks 1 to 5); the touch audit, which those tasks had not run, passes and now reads the cursor. The browser workflow was started by hand on the branch at `e05c3d01`: it passed, and its deploy was skipped |
| Mac | Held (Tasks 6 to 8); played, no fault reported. Dam loads about 21 ms longer than on `main`, not traced |
| Apple TV | Held in the simulator but for one picture of Frigate in the video smoke; on the device it makes its 38 icons and reaches the menus; the owner played a mission in the run before |
| Saves | Held (Tasks 1 to 10); the Mac was played on a copy of the owner's saves |
| aarch64 | Held (Task 10) |

**What the sittings taught.** Every fault they found lay where this stage's
checks had not looked: no picture showed a fence, the browser was not timed
on an Apple device, the benchmark's page has a density of 1, the simulator
has no HDR Output, and the touch audit pressed rows without looking at the
cursor. A later stage that touches one of these runs `touch-game-audit.mjs`
with `MIDAS_TABLET=1`, pictures Dam's fence and asks for the Apple TV's log.

The web plan's note of the stage is in `web_target_progress.md` (WEB-006) on
the branch; the Mac's and Apple TV's are on `main`, beside their tables.

**Not verified:** how the iPad's speed compares with the published game,
which the owner last called "improved but still seems slower", before the
picture's size was put right; the published game's own run at that size gave
no result in WebKit. A controller and the sound by ear in the browser. The
owner did not answer the Mac's and the Apple TV's lists line by line, so the
watch-raise speed after a fullscreen switch (UPS-002) is still unchecked on
the Mac. `test_sentry_macos.py` was not run.

**Left for UPS-005**, which merges `172bc0d3` with `GE_GPU` off:

- Its `gfx_cc.cpp` line for the cut-outs is on the branch already, word for
  word (FORK-057).
- Keep `GL_STREAM_DEFAULT` 0 on Apple's platforms and in the browser
  (FORK-093, FORK-130), and `allow_hidpi` compiled out there.
- Its HDR meets the fork's, where the Apple TV must hold HDR Output off
  until the icons are made: OpenGL ES cannot read a half-float picture back
  as bytes (FORK-019, FORK-123).
- Anything new on the page's side of SDL3 speaks pointer events (FORK-028).

**Left for a later stage or the landing:** the watch-raise fault; the
uninitialised cheat names in a multiplayer log line; the hidden icon stage
is counted as an attempt at Dam in the first folder's mission record, on
`main` as well by its source; Dam's longer load; the
simulator's refused icon captures; the list under
[For the landing](#for-the-landing). `main` has the Apple TV's icon fault
too, since TV-006: a fix there was proposed to the owner as a task of its
own and is not part of this merge.

**Kept on the Mac:** `~/ups004-work/src`, whose trees UPS-005 can use, and
`~/ups004-play`, which holds a copy of the owner's saves and the Apple TV's
installer. The test app on the Apple TV is the owner's to delete.
