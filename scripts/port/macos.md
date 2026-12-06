# The native macOS build

Iron Sights builds as a native 64-bit program on Apple Silicon macOS with
Apple clang. The work and its decisions are in the
[macOS plan](macos_plan.md), [MAC-001's plan](macos_mac_001.md),
[MAC-002's plan](macos_mac_002.md) and the inventory's FORK-093. This
guide is for developers: how the macOS game is built and checked today,
and what it does not have yet. It is finished in MAC-006.

**What exists on `main` (MAC-001): the headless game.** It has no window,
no sound and no input: it loads the ROM, runs the simulation and logs.
That is enough to boot, to run the 20 missions and the play sets, to run
under the sanitizers, and to compare its simulation with the Linux
builds'.

**What MAC-002 added: the game in a
window,** with picture, sound, keyboard, mouse and gamepad through SDL2
and Apple's OpenGL 4.1. Its files under `port/fast3d/` reach `main` only
through the owner's Windows laptop, which regenerates the hand gallery;
the laptop landed them on 2026-12-05, and a Mac has not yet rebuilt and
checked `main` itself since.
["The game in a window"](#the-game-in-a-window) below is how it is built
and checked. Packaging, crash reporting and signing are
MAC-004 to MAC-006. Nothing on macOS is shipped.

## Where it has run

- **The owner's Mac:** Apple M4 Max, macOS 27.2.1, Xcode 27.2 (Apple clang
  21.0.0, `clang-2100.4.1.1`), CMake 3.27, Ninja, Homebrew Bash 5.
- **CI:** GitHub's Apple Silicon runner, label `macos-26` (image
  `macos-26-arm64`: macOS 26.7.2, Xcode 26.6, Apple clang 21.0.0
  `clang-2100.1.1.101` when the job first ran), in the job
  `macos-arm64-tests` of `.github/workflows/windows-release.yml`. It has no
  ROM, so it builds and checks but never plays; the `publish` job does not
  wait for it.

Nothing has run on an Intel Mac, and CMake refuses to configure one.

## What you need

- Xcode's command-line tools (Apple clang, `nm`), CMake 3.16 or later,
  Ninja and Python 3.
- Bash 4 or later for the harnesses (`brew install bash`; the system's is
  3.2) and, for `test_start_input` alone, SDL2 (`brew install sdl2`).
- The US ROM, for anything that plays. Pass it with `--rom` or `GE_ROM`;
  it is never copied into the tree. The build itself needs no ROM.
- For the comparison with Linux, and for the Linux and Windows halves of
  the check below, the containers of `scripts/port/lp64_env.py` (Docker).

## Build and check

Build trees and run output live under `build/mac/`, which Git ignores.
Game logs and anything else made with the ROM stay there.

```bash
ROM="$PWD/GoldenEye 007 (U) [!].z64"

# Configure and build. The link check runs after every link (see below).
cmake -S . -B build/mac/headless -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/mac/headless

# The 64-bit compile gate and clang's narrowing check.
python3 scripts/port/lp64_diagnostics.py gate build/mac/headless
python3 scripts/port/lp64_diagnostics.py narrowing --check build/mac/headless

# Boot 600 frames, then the 20 missions.
python3 scripts/port/lp64_boot.py --rom "$ROM" --expect-run --frames 600 build/mac/headless/IronSights
python3 scripts/port/audit_buffers.py --mission-smoke build/mac/headless/IronSights --rom "$ROM" \
    --frames 1800 --fixed-tick --jobs 4 --output build/mac/smoke/missions.json

# Every harness, and the stop without a ROM (these two need no ROM).
bash scripts/port/macos_harnesses.sh
bash scripts/port/macos_no_rom.sh build/mac/headless/IronSights
```

Expected: the build prints `OK: N weak references, 0 strong` (705 when this
was written) and no compiler warning; the gate `N files compiled, 0
failed`; `OK: 33 narrowings in 19 files, all allowed`; `OK: ran 600
frames`; 20 `PASS`; `macos_harnesses: P passed, 2 skipped by name, 0
failed`; `macos_no_rom: OK (exit 3, ...)`.

A macOS configure must be 64-bit (`-DGE_POINTER_BITS=64`) and arm64; CMake
says so otherwise. Always pass `--output` under `build/mac/` to
`audit_buffers.py` (its default folder is the Windows tree's).

### The play sets

```bash
python3 scripts/port/lp64_play.py run --rom "$ROM" --set demos,stages,stops,menus,tours,attract \
    --output build/mac/play/plain build/mac/headless/IronSights
python3 scripts/port/lp64_play.py peaks --budget scripts/port/lp64_budgets.txt build/mac/play/plain
```

They are paced in real time, about a quarter of an hour, and need a quiet
machine: a demo ends at its measured tick only at the right pace.
`lp64_play.py traces --expect scripts/port/lp64_demo_traces.txt DIR_REF
build/mac/play/plain` compares the demos with an i686 reference run, made
in the x86 container as [the Linux guide](linux_64bit.md) and FORK-089
describe.

### The sanitizer build

```bash
cmake -S . -B build/mac/san -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_SANITIZE=ON
cmake --build build/mac/san
```

Run the boot check, the mission smoke and the play sets on
`build/mac/san/IronSights` (the play sets with `--frames-scale 3`, about 50
minutes). A report is fatal. Under clang, three undefined-behaviour checks
are switched off by name (`array-bounds`, `object-size`,
`float-cast-overflow`) and a fourth for `src/game/model.c`
(`pointer-overflow`): they fire on 41 decompiled lines that GCC's build
never reported. The comment beside `GE_SANITIZE` in `CMakeLists.txt` lists
the sites; three are in strict-tier files and belong to MAC-002. A report
from AddressSanitizer is never switched off.

### The comparison with Linux

A comparison build (`-DGE_COMPARE=ON`, never shipped) computes its six
single-precision maths functions itself, so that its simulation can be
compared tick for tick with another host's: `tanf`, `atanf` and `cosf`
from `port/src/port_compare_math.c`, and `sinf`, `expf` and `powf` from
Arm's optimized-routines (`port/src/port_compare_math_arm.c` and
`port_compare_math_arm_sinf.c`, MIT). macOS is why the last three are
there: its C library rounds them otherwise than glibc, and five of the 38
streams differed until both builds used Arm's.

```bash
cmake -S . -B build/mac/cmp -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 \
    -DGE_HEADLESS=ON -DGE_COMPARE=ON
cmake --build build/mac/cmp
python3 scripts/port/lp64_equiv.py run --rom "$ROM" --set demos,solo,mp,menus,reload --repeat 2 \
    --output build/mac/equiv/RUN/mac build/mac/cmp/IronSights
```

Expected: `OK: 38 of 38 cases ran` and `OK: 38 of 38 cases agree with
themselves`. Make the same run of `build/lp64/cmp-a64` in the aarch64
container ([the Linux guide](linux_64bit.md)) into
`build/lp64/equiv/RUN/a64`, then:

```bash
python3 scripts/port/lp64_equiv.py compare --streams sim \
    --expect scripts/port/lp64_equiv_expected.txt build/lp64/equiv/RUN/a64 build/mac/equiv/RUN/mac
```

Every stream must be identical: `a64:mac` has no line in
`lp64_equiv_expected.txt`, and none may be added without tracing the
difference to its cause. The streams are ROM-derived and stay under
`build/`. Only the simulation is compared; pictures and sound wait for
MAC-002. The three Arm functions are not glibc's bits on every input:
glibc fuses multiply-adds on aarch64 and on x86_64 processors with FMA,
and differs from them, and from its own i686 build, by one unit in the
last place on a handful of inputs (FORK-093 has the counts). A comparison
build never fuses, so every host now agrees on all of them.

## The game in a window

MAC-002 adds the window, picture, sound and input: SDL2 and Apple's OpenGL
4.1 core profile, the renderer the other builds use. **Strict-tier macOS
work is made on the branch `macos/strict` and reaches `main` when the
owner's Windows laptop regenerates the hand gallery and lands it.**
MAC-002's half landed on 2026-12-05, so `main` holds what the branch held
then (the Mac rebuilt and checked `main` that day); work
made on the branch since is only there. Build and check the window in the
branch's working tree:

```bash
git worktree add ../Iron-Sights-macos-strict macos/strict   # once
cd ../Iron-Sights-macos-strict
ROM="/path/to/the/US/rom.z64"

cmake -S . -B build/mac/video -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/mac/video
python3 scripts/port/lp64_diagnostics.py gate build/mac/video
python3 scripts/port/lp64_diagnostics.py narrowing --check build/mac/video
```

Expected: `OK: N weak references, 0 strong` (702 when this was written),
no compiler warning, `N files compiled, 0 failed` and `OK: 33 narrowings
in 19 files, all allowed`. SDL2 comes from `SDL2_MACOS_ROOT`, a prefix
holding `include/SDL2` and `lib/libSDL2.dylib`: Homebrew's `/opt/homebrew`
by default (`brew install sdl2`), or `-DSDL2_MACOS_ROOT=<prefix>`. The
link names that one library; macOS has no `libGL`.

**What goes where.** Everything under `port/fast3d/` and the files of
`STRICT_FILES` (`scripts/port/hand_gallery.py`) is committed only on
`macos/strict`, which is pushed, kept current by merging `main` into it,
and never rebased or merged into `main` from a Mac. Everything else is
committed on `main`. The Mac's clone needs `midas.galleryDefer` set
(`python3 scripts/port/hand_gallery.py install-hook --defer`) for its hook
to pass a strict commit on the branch. An edit under `port/fast3d/` is
inside `#ifdef __APPLE__` unless the inventory says why not (one is not:
the screenshot's rows, FORK-093).

### Hidden runs and visible ones

An automated run on a Mac is hidden. SDL's offscreen driver makes no GL
window on macOS, so the tools give a video case `SDL_VIDEODRIVER=cocoa`,
`GE_WINDOW_HIDDEN=1` (the game creates its window and never shows it; the
GPU still draws it) and `SDL_MAC_BACKGROUND_APP=1` (no Dock icon).
`lp64_play.py`, `lp64_equiv.py`, `audit_buffers.py` and
`lp64_equiv_pictures.py gallery` take the set from
`lp64_play_run.host_video_variables` and refuse `--env GE_WINDOW_HIDDEN`;
`bench.py run --hidden` and `late_load_audit.py --env GE_WINDOW_HIDDEN=1
--env SDL_MAC_BACKGROUND_APP=1` hide theirs.

```bash
# The 20 missions, each in a hidden window (about 2 min 30 s).
python3 scripts/port/audit_buffers.py --mission-smoke build/mac/video/IronSights --rom "$ROM" \
    --video --frames 1800 --jobs 4 --output build/mac/smoke-video/missions.json

# The play sets with pictures and sound (about 16 min, on a quiet machine).
python3 scripts/port/lp64_play.py run --video --rom "$ROM" \
    --set demos,stages,stops,menus,tours,attract,sound \
    --output build/mac/play/video build/mac/video/IronSights
python3 scripts/port/lp64_play.py peaks --budget scripts/port/lp64_budgets.txt build/mac/play/video
python3 scripts/port/lp64_play.py sound build/mac/play/video
```

Expected: 20 `PASS`; `OK: 119 of 119 cases`, `OK: N pool and stage pairs
within budget` and two recordings of about 27.8 s. A video case fails on a
shader that did not compile or link and on a GL function the renderer
could not find, on every host.

One pass a person can watch: add `--visible --jobs 1` to the mission smoke
(about 12 minutes of 640x480 windows). To see the game yourself, run
`build/mac/video/IronSights` with `GE_ROM` set; a new `midas.ini` starts
in the system's fullscreen, and `fullscreen=windowed` under `[display]`
starts in a window.

### Pictures, simulation and sound against Linux

```bash
cmake -S . -B build/mac/cmp-video -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DGE_COMPARE=ON
cmake --build build/mac/cmp-video
python3 scripts/port/lp64_equiv.py run --video --rom "$ROM" --set demos,solo,mp,menus,reload \
    --repeat 2 --output build/mac/equiv/RUN/mac build/mac/cmp-video/IronSights
```

Make the same run of `build/lp64/cmp-a64-video` in the aarch64 container,
from a checkout of `main` at the commit the branch last merged, into
`build/lp64/equiv/RUN/a64` (each takes about 7 min 30 s), then compare
`--streams sim`, `gfx` and `snd` as above. All must be identical: 38, 38
and 24 streams (a demo's sound is never judged). Run both again with
`--profile all` for the fork's options. `a64:mac` has no line in
`lp64_equiv_expected.txt`. The drawn pixels are not compared by number:
the two rasterizers differ in every case (`lp64_equiv_pictures.py
shots`), and `--draw --shots 600` screenshots are read by eye. In the
container the two heaviest stages pass the time limit when drawn in
software; give that run `--timeout-scale 4`.

### What is different in the window

- **Retina.** The window allows HiDPI, so the drawable has more than one
  pixel a point and the game draws at the display's own resolution; there
  is no setting. A run with `GE_WINDOW` set (every tool's) keeps one pixel
  a point, so pictures and digests do not depend on the Mac's display.
  `GE_HIDPI=1` or `0` overrides either way, for measuring. Sizes saved to
  `midas.ini` and positions given to SDL are points; sizes given to the
  renderer are pixels; `port/src/port_hidpi.c` converts, and
  `input_pc.c` converts the pointer where it meets the menus.
- **Fullscreen.** Borderless, the default, is the system's fullscreen
  (SDL's desktop fullscreen): the menu bar and Dock are hidden and the
  picture sits below the camera housing (1,728x1,084 points on the
  built-in display of the Mac this was measured on). Exclusive is SDL's
  and takes the whole panel. Option-Return toggles. The window's green
  button and Control-Command-F go through the system, not SDL; the game
  reads where the system has the window at each window event and follows
  it as if Option-Return had been pressed: the Display Mode row says
  Borderless, the windowed size and place are kept and put back on the
  way out (never the fullscreen ones), and a quit in the system's
  fullscreen saves `fullscreen=fullscreen`, so the next start is
  fullscreen again. Only the green button's fullscreen is kept across a
  quit: a Display Mode changed by Option-Return, the row or the console is
  saved by the next ordinary save, not at exit, as on the other platforms,
  and the exit never writes Windowed over a chosen Exclusive
  (`portMacExitSavesDisplayMode`). **The code
  that follows the system is in `port/fast3d/gfx_sdl2.cpp`, strict tier,
  so it is on `macos/strict` until that lands; `main` alone does not see
  the green button (the Display Mode row may go on saying Windowed) and
  saves no Display Mode at exit.**
- **A `midas.ini` from Windows or Linux.** Its line ends and `[data] rom=`
  path are read as on those systems (a `C:\` path is refused by name and
  the ROM is looked for in `Data`). SDL names Option and Command per
  platform, and on a Mac only once its video has started: `Left Alt` and
  `Left GUI` before, `Left Option` and `Left Command` after; Windows calls
  Command's place `Left Windows`. The game reads its binds before SDL's
  video starts and writes them (the bind screen) after, so it reads `Left
  Alt`, `Right Alt`, `Left GUI`, `Right GUI`, `Left Windows`, `Right
  Windows`, `Left Option`, `Right Option`, `Left Command` and `Right
  Command` as those keys whenever SDL does not (`portMacModifierKey`), and
  writes names as SDL gives them. Windows and Linux do not read a Mac's
  names (FORK-093 has the table). Platform case (k) checks a Windows file.
- **The pointer.** The system's arrow is hidden over the game by the
  window server's hide count (`portMacPointerSetHidden`,
  `port/src/port_macos.c`), set each poll by `input_pc.c`. While the
  game's window takes the keys it is hidden when captured, all over the
  screen a fullscreen game fills (the strip beside the camera housing
  too, so the menu bar comes down there with no pointer to see;
  Option-Return leaves fullscreen), and over the picture of a game in a
  window. It shows on a window's title bar, beside it, on the Dock, on
  another display, for another app and in a system dialog. SDL's own hiding, an
  invisible cursor image for the window, does not hold on macOS 27 once
  the mouse really moves. A run that moves the pointer with
  `CGWarpMouseCursorPosition`, or a hidden one, cannot show the fault:
  check a change with a mouse in hand, or with posted mouse events
  (they need the Accessibility permission) while a second process reads
  `CGCursorIsVisible` every few milliseconds, during the movement and not
  only after it. FORK-093, "After the owner's session", has the
  measurements.
- **The render thread** is on at the shipped 120 Hz tick, as elsewhere.
  Window queries stay on the main thread: it reads the drawable's size
  when a window event says it changed and the render thread reads the
  copy. Check a change there with Xcode's checker and the exercise hook
  (visible, a minute):

  ```bash
  DYLD_INSERT_LIBRARIES=/Applications/Xcode.app/Contents/Developer/usr/lib/libMainThreadChecker.dylib \
    GE_ROM="$ROM" GE_STAGE=33 GE_FRAMES=7200 GE_WINDOW_EXERCISE=480 GE_NOINPUT=1 \
    SDL_AUDIODRIVER=dummy GE_NOINISAVE=1 ./IronSights
  ```

  `GE_WINDOW_EXERCISE=N` (macOS only) resizes the window and switches the
  system's fullscreen on and off every N pumps from the main thread. The
  log must hold no `Main Thread Checker:` line and end at its frame limit.
  With `GE_WINDOW_EXERCISE_SYSTEM=1` as well (MAC-003) its changes are a
  size of 800x600 and then the system's own fullscreen toggle twice, in
  and out (`portMacWindowToggleFullScreen`, what the green button sends),
  each once; a window that is not shown is never sent the toggle (the log
  says so), so a hidden run with it shows nothing and checks only the
  exercise. The check is visible and announced first, since the system's
  fullscreen takes the whole display for a few seconds; from the branch's
  tree:

  ```bash
  W=$PWD; work="$W/build/mac/platform/green check é"; mkdir -p "$work/home" "$work/root"
  printf '[display]\nfullscreen=windowed\nwindow_width=800\nwindow_height=600\n' >"$work/root/midas.ini"
  HOME="$work/home" GE_DATA_ROOT="$work/root" GE_ICON_CACHE_DIR="$work/icons" GE_ROM="$ROM" \
    GE_TICKHZ=120 GE_RENDERTHREAD=1 SDL_AUDIODRIVER=dummy GE_FRAMES=1920 \
    GE_WINDOW_EXERCISE=480 GE_WINDOW_EXERCISE_SYSTEM=1 build/mac/video/IronSights 2>&1 | tee "$work/run.log"
  ```

  The window goes into the system's fullscreen about 8 s in and back to
  800x600, in the place it had, about 4 s later. The log must hold `ge: mac window: the system's
  fullscreen toggle sent` twice, `SDL: the system's fullscreen entered by
  the window's own control` and `... left ...`, and end at its frame limit
  with `render thread stop: joined`; `midas.ini` must then hold
  `window_width=800`, `window_height=600` and `fullscreen=windowed`. With
  `GE_FRAMES=1320` the game quits about 3 s into the fullscreen, and
  `midas.ini` must hold `fullscreen=fullscreen` and the same size. Started
  with `fullscreen=fullscreen` in that `midas.ini`, `GE_WINDOW_EXERCISE=720`
  and `GE_FRAMES=2100`, the game starts in the system's fullscreen, leaves
  it about 12 s in for an 800x600 window (not the display's size) and quits
  about 5 s later, and
  `midas.ini` must hold `fullscreen=windowed` and the same size. Run each
  again under the Main Thread Checker (`DYLD_INSERT_LIBRARIES` as above):
  no `Main Thread Checker:` line. Each change the game follows logs `SDL:
  system fullscreen follow:` with SDL's reading of the window and the
  windowed frame kept for the way back. The task's script runs these as passes
  `roundtrip`, `quit-in-fullscreen` and `started-borderless` and reads the
  window's place and size from the game's own process.

  With `GE_WINDOW_EXERCISE_QUIT=K` as well the game quits as soon as the
  Kth change is asked for; run that a few dozen times, hidden, each under
  `timeout -k 1 12`: every run must exit 0 (`ge: video: render thread
  stop: joined`). SDL's swap hands the context's update to the main
  thread after a window change, and it must never wait for it: the game
  sets `SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH` (without it a quit right
  after a resize hung 10 times in 60).
- **Save backups: the file panels.** Export and Import on the file-select
  screen choose their file in macOS's own panels, `NSSavePanel` and
  `NSOpenPanel` (`portMacChooseFile`, `port/src/port_macos_panel.c`),
  called from C like the pointer's code, on the main thread, modal: the
  game's loop waits in the panel as it does in a message box, and the
  render thread, which never waits for the main thread, idles. The panel
  lists `.json` files, starts in the last export's folder or the home,
  suggests `iron-sights-saves-<time>.json`, adds `.json` to a bare name
  and asks before replacing a file itself. The pointer is shown for it
  and hidden again by the next poll. **The call that opens a panel is in
  `port/fast3d/save_transfer.cpp`, strict tier, so it is on
  `macos/strict` until that lands; `main` alone has the panel code and
  the hook below, and its Export and Import still end in the message that
  zenity or kdialog is missing.** No Objective-C compiler checks a
  message sent from C, so every one the panel sends is a row of a table
  with the types its call was written for, the game compares the table
  with the running system before it makes a panel (`portMacPanelMissing`;
  a mismatch is a message, not a crash), and `test_macos_host.sh` runs
  the same comparison against AppKit without opening anything.

  A panel is on the screen whatever hides the window
  (`GE_WINDOW_HIDDEN` and `SDL_MAC_BACKGROUND_APP` do not hide it), so
  **no tool's run opens one** and the check is visible and announced
  first. `GE_SAVE_TRANSFER_PROBE=export` (or `=import`; macOS only, a
  test run's hook beside `GE_WINDOW_EXERCISE` in `port/src/video.c`) asks
  for the save transfer once at frame 300, as the screen's button does;
  120 frames after the request returns it logs whether the window has
  the keys again and what the pointer's hide count was set to. By hand,
  from the branch's tree, in a work folder (the backup and the game's
  data stay in it):

  ```bash
  work="$PWD/build/mac/platform/panel check"; mkdir -p "$work/home" "$work/root"
  printf '[display]\nfullscreen=windowed\n' >"$work/root/midas.ini"   # leave out: the system's fullscreen
  DYLD_INSERT_LIBRARIES=/Applications/Xcode.app/Contents/Developer/usr/lib/libMainThreadChecker.dylib \
    HOME="$work/home" GE_DATA_ROOT="$work/root" GE_ICON_CACHE_DIR="$work/icons" GE_ROM="$ROM" \
    GE_RENDERTHREAD=1 GE_FRAMES=900 SDL_AUDIODRIVER=dummy GE_SAVE_TRANSFER_PROBE=export \
    build/mac/video/IronSights 2>&1 | tee "$work/run.log"
  ```

  The panel opens over the game about three seconds in. Move the mouse:
  the pointer must be drawn, over the panel and over the game's picture
  beside it, and the picture must stay. Escape closes the panel; Return
  saves, and a box says the backup was exported. The pointer is then
  hidden again over the game. The log must hold `ge: mac panel: export
  panel opening`, `ge: mac panel: export panel closed: cancelled` (or `a
  file chosen`), `ge: save transfer probe: 120 frames on: window
  focused=1`, no `Main Thread Checker:` line, and end at its frame limit
  with `ge: video: render thread stop: joined`. Repeat without the
  `midas.ini` line for fullscreen, and with `=import`. A second export
  to a name that exists must be asked about by the panel. Choosing a
  file to import, confirming, and the restart that follows are checked
  by a person: a script may not type a path into a panel.

  To check an exported file, give it to the save transfer driver's
  `validate` (`test_save_transfer.sh` builds the driver, which is the
  game's own reader). The passes of 2026-12-05 did that and also checked
  the file's format, version and each file's SHA-256 with a copy of the
  checks `test_save_transfer.py` makes of an export; that test itself
  makes its own exports and was not run on the file.

  **What a visible pass leaves in the real home.** `HOME` moves the
  game's own files into the work folder, but not what the system keeps
  through its preferences, which do not read `HOME`. A pass that saves
  through the panel adds the folder it saved in to the system's Recent
  Places for save panels. The panel service, a separate system process,
  keeps that list in its own preferences
  (`com.apple.appkit.xpc.openAndSavePanelService`, key
  `NSOSPRecentPlaces`), and no variable of the game's moves it. The
  export pass of 2026-12-05 did so once, with its work folder, which has
  since been deleted. A pass that cancels the panel saves nothing and
  adds nothing. Those passes made no preferences domain of the game's:
  `defaults domains` listed no `IronSights` afterwards. Read that list
  before and after a pass (it only lists), and delete nothing in the
  real home on the game's behalf.
- **The GL context** is 4.1 core, asked for first. The log's `GL: 30
  functions not exported by this context` counts entry points glad's
  loader asks for and Apple's core profile lacks; the renderer calls none.
- **Baked Lighting** sorts its triangles with a stable sort on macOS
  (`port/src/port_baked_sort.h`), because macOS's `qsort` orders equal
  keys otherwise than glibc's and the bake then differed from Linux's.
- **Pace.** At the default `tickhz=120` on a 120 Hz display the game
  holds the display's rate. At `tickhz=60` on such a display frames are
  uneven with vsync on (the pump's 60 Hz timer against the display's
  retraces, in the shared pacing code); `vsync=0` or the default tick
  avoids it.

### Cost

`bench.py run --smoke --build mac=build/mac/video/IronSights --out
build/mac/bench/smoke.json` (set `GE_ROM`; add `--hidden` to work beside
it) is the smoke benchmark; `--build retina=...@GE_HIDPI=1` and
`--build nothread=...@GE_RENDERTHREAD=0` measure Retina and the render
thread against it in one session. A hidden window on a Mac is faster than
a shown one and noisier, so compare like with like. `stock.py` builds only
Windows executables and `GE_PROFILE` is Windows code: macOS has no
"before" build, and FORK-093 holds its first baseline.
`late_load_audit.py --exe build/mac/video/IronSights --no-pack --env
GE_WINDOW_HIDDEN=1 --env SDL_MAC_BACKGROUND_APP=1 --keep --out
build/mac/late-loads` audits the stages (under two minutes).

## What is different on macOS

- **macOS code is in a few files of its own.** `port/src/port_macos.c`
  (`port/include/port_macos.h`) is compiled only on macOS, under `-Wall
  -Wextra -Werror`: the executable's loaded range, from dyld, for the
  64-bit address check, a sleep to an absolute time, for the frame
  pacing (macOS has no `clock_nanosleep`), and the executable's real
  path. `scripts/port/test_macos_host.sh` tests them. MAC-002 added two
  more that only macOS compiles: `port/src/port_hidpi.c` (points to
  pixels, `test_hidpi.sh`) and `port/src/port_baked_sort.h` (Baked
  Lighting's stable sort, `test_baked_trace.sh`). Every edit to the game's and the port's shared sources is
  behind `__APPLE__`, or CMake's `APPLE` or a test of the compiler being
  clang, so the other builds compile what they compiled before; a change
  to a shared file still owes the Linux gate and `compare_win32.py`. (The
  harness scripts and the static-check tools changed for every host, each
  neutral or stricter there.)
- **The link check.** A 64-bit build has no compiled-in assets, so several
  hundred weak references are undefined. ELF makes such a reference null
  when it links; Mach-O does so only with `-Wl,-undefined,dynamic_lookup`,
  which would also let a strong undefined symbol through to fail when the
  game first uses it. `scripts/port/macos_link_check.py` runs after every
  link and fails the build naming any strong one.
- **Warnings.** Clang prints 18 classes of warning where GCC's log is
  clean. `CMakeLists.txt` switches each off by name, with its count; a new
  class in the macOS log is fixed or named there with its count, never
  `-w`. The link prints one warning, about the alignment of `__common`.
- **The static checks.** `narrowing` reads clang's wording and checks a
  clang tree against `scripts/port/lp64_narrowing_clang.txt`: clang keeps a
  typedef's name through arithmetic, so it lists places GCC's check cannot
  see. A new place fails until it is fixed, or read and given its line and
  reason. `unprototyped` needs GCC and exits 2 on a clang tree; run it,
  `lp64_pointer_types.py`, `lp64_lto.py` and the rest of CI's tests step in
  the x86_64 container ([the 64-bit rules](native_64bit_rules.md#the-64-bit-diagnostics-gate)).
- **Harnesses.** A Mac has no 32-bit half: `harness_widths` offers 64
  only, and harnesses that read a 32-bit tree say what they skipped.
  Flags that differ by compiler or linker come from helpers in
  `scripts/port/harness_widths.sh` (`harness_gc_flags`,
  `harness_quiet_flags`, `harness_game_header_flags`,
  `harness_weak_undefined`, `harness_host_sources`, `harness_wrap_flags`);
  a new harness uses them instead of naming a GNU flag.
  `macos_harnesses.sh` holds every line that speaks of skipping, in any
  spelling, to its list: two harnesses skip whole (`test_web_touch` without
  `emcc`, `test_xwayland_pointer`), and five skip a part (the 32-bit and
  MinGW cases of `test_pointer_bits` and `test_abi_probe`, the other
  width's half of `test_save_widths`, `test_lp64_address`'s `-no-pie` case,
  two Windows-only tests of `test_save_transfer`). A new skip fails the
  run until it is read and listed. Off macOS a missing tool is never a
  reason to skip.
- **Paths through a symlink.** `/tmp` and `/var` are symlinks on macOS. A
  tree configured under one records its files that way; the static checks
  compare real paths, so they read it.

## What it lacks so far

- On `main`: strict-tier macOS work made on `macos/strict` after the
  laptop's last landing (2026-12-05, MAC-002's window, picture, sound and
  input). A headless build compiles nothing under `port/fast3d/`.
- The platform features of the Linux packages: MAC-003. The game's root
  is the executable's folder (no player's folder yet, and no message
  that names one when the ROM is missing); the Enhanced font and HD
  texture downloads have no transport; the weapon icon worker is off;
  Export and Import of saves fail with a message (the file panels are
  in `port_macos_panel.c`, and the call that opens them is on
  `macos/strict`: "Save backups: the file panels" above). A
  `midas.ini` bind that names Alt or GUI the way another platform spells
  it is not read (SDL calls those keys Option and Command on a Mac).
- A package, crash reporting, a signature: MAC-004 to MAC-006.
- Suspend points, as every 64-bit build.
