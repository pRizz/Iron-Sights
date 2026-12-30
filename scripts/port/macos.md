# The native macOS build

Iron Sights builds as a native 64-bit program on Apple Silicon macOS with
Apple clang. The work and its decisions are in the
[macOS plan](macos_plan.md), [MAC-001's plan](macos_mac_001.md),
[MAC-002's plan](macos_mac_002.md), [MAC-003's plan](macos_mac_003.md)
[MAC-004's](macos_mac_004.md), [MAC-005's](macos_mac_005.md),
[MAC-006's](macos_mac_006.md) and the inventory's FORK-093. This
guide is for developers: how the macOS game is built, checked and
released, and what it does not have yet.

**What exists on `main` (MAC-001): the headless game.** It has no window,
no sound and no input: it loads the ROM, runs the simulation and logs.
That is enough to boot, to run the 20 missions and the play sets, to run
under the sanitizers, and to compare its simulation with the Linux
builds'.

**What MAC-002 added: the game in a
window,** with picture, sound, keyboard, mouse and gamepad through SDL
(SDL3 since the merge of upstream 1.1.0, FORK-148; SDL2 before it) and
Apple's OpenGL 4.1. Its files under `port/fast3d/` reached `main`
through the owner's Windows laptop, which regenerated the hand gallery
(the gate of the time, retired on 2026-12-20; FORK-022): the laptop landed
them on 2026-12-05, and a Mac rebuilt and checked `main` the same day.
["The game in a window"](#the-game-in-a-window) below is how it is built
and checked.

**What MAC-003 adds: the platform features** of the Linux packages. A
bundled game keeps its data in a player's folder that it makes and fills
itself, its messages name that folder, the downloads and the weapon icon
worker run, and saves are exported and imported through the system's own
panels. Its files outside the strict tier went to `main` from the Mac;
its strict-tier half was made on `macos/strict` and landed from the
laptop on 2026-12-06. A Mac rebuilt and checked `main` with it the same
day, and the owner's list was through on 2026-12-07.
["Platform features"](#platform-features) below says which is where and
how it is checked. MAC-004 (done 2026-12-07) packages the game as an app
and a disk image, signed ad hoc ("The package" below). MAC-005 (done
2026-12-07) adds crash reporting (["Crash reporting"](#crash-reporting)
below). MAC-006 signs it with the owner's Developer ID, has Apple
notarize it, and publishes it on every release since
`build-596.1-6df976a9405b` (["Making a release"](#making-a-release)
below).

## Where it has run

- **The owner's Mac:** Apple M4 Max, macOS 27.2.1, Xcode 27.2 (Apple clang
  21.0.0, `clang-2100.4.1.1`), CMake 3.27, Ninja, Homebrew Bash 5.
- **CI:** GitHub's Apple Silicon runner, label `macos-26` (image
  `macos-26-arm64`: macOS 26.7.2, Xcode 26.6, Apple clang 21.0.0
  `clang-2100.1.1.101` when the job first ran), in the job
  `macos-arm64-tests` of `.github/workflows/windows-release.yml`. It has no
  ROM, so it builds and checks but never plays; the `publish` job does not
  wait for it.
- **CI, the oldest runner (removed 2026-12-11):** the job
  `macos-arm64-oldest` ran the package on `macos-15` (MAC-006 Task 0)
  until the owner removed it: GitHub rarely gave it a runner, and the run
  that waited for one held back the next run on `main`.

Nothing has run on an Intel Mac, and CMake refuses to configure one.

## What you need

- Xcode's command-line tools (Apple clang, `nm`), CMake 3.16 or later,
  Ninja and Python 3.
- Bash 4 or later for the harnesses (`brew install bash`; the system's is
  3.2) and `pkg-config`.
- SDL 3.4.18, for the video tree and for the harnesses `test_start_input`
  and `test_osk_typing`: `python3 scripts/port/macos_build.py --sdl-only`
  builds it from its pinned source archive into `build/mac/deps/sdl`
  (about 20 s; the archive is a download of about 16 MB, checked against
  its SHA-256). Nothing is taken from Homebrew: every tree and every
  build of the fork has the one SDL version (FORK-148, UPS-004).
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

Every macOS tree is built for macOS 11.0, the oldest macOS an Apple
Silicon Mac runs, not for the building Mac's own (MAC-006, decision 1,
which replaced MAC-004's 26.0): `GE_MACOS_DEPLOYMENT_TARGET` in
`CMakeLists.txt` fills an empty `CMAKE_OSX_DEPLOYMENT_TARGET`, and
replaces one that line set before (26.0 in a tree configured under
MAC-004), so an existing tree moves to 11.0 when it next configures.
`otool -l IronSights | grep minos` says `minos 11.0`. Any other non-empty
`-DCMAKE_OSX_DEPLOYMENT_TARGET`, or `MACOSX_DEPLOYMENT_TARGET`, still
wins, for a measuring build. Every macOS compile has
`-Werror=unguarded-availability` (the game from `CMakeLists.txt`, SDL
and the Sentry SDK from `macos_build.py`): a call to an API newer than
11.0 must sit behind an `@available` or `__builtin_available` check, or
the build fails. Every tree links the SDL3 that `macos_build.py` builds
at 11.0, so the linker's `building for macOS-11.0, but linking with dylib
... built for newer version` warning, which a video tree linked against
Homebrew's SDL2 printed, is gone.

Only macOS 26 and later are run now: CI's `macos-26` runner and this
Mac, on 27. The package once also ran on `macos-15` (the removed
`macos-arm64-oldest` job). macOS 11 to 25 are held by the compiler's
availability errors and the `minos` checks alone.

**The release tree** is what the package is made from: SDL 3.4.18
built from its source archive, checked against a pinned SHA-256, and the
game against it, both for arm64 at that target, with source paths mapped
so that neither file names the tree (about 20 s for SDL3 and 3 min for
the game from clean; the archive is a download of about 16 MB):

```bash
python3 scripts/port/macos_build.py --work build/mac/deps --output build/mac/release
```

`build/mac/release` then holds the game, `symbols/IronSights.dSYM`,
`SDL3-LICENSE.txt` and `macos-build.json` (the SDL version and hashes,
the library's own hash, the compiler, Xcode, the SDK and the target).
`--define NAME=VALUE`, repeatable, puts one more CMake option on the
game's configure line and in that record's `defines`; the tree's cache
keeps it, so such a build gets an `--output` of its own.
Its game links SDL3 by the absolute path of `build/mac/deps/sdl/lib`, so
it runs where it is built; the packager rewrites that for the bundle.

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

MAC-002 adds the window, picture, sound and input: SDL (SDL3 since
FORK-148's UPS-004) and Apple's OpenGL 4.1 core profile, the renderer the other builds use. **macOS work is
committed to `main` from the Mac, like any other** (owner decision,
2026-12-20). Until then every edit under `port/fast3d/` was made on the
branch `macos/strict` and reached `main` when the owner's Windows laptop
regenerated the hand gallery; that gate is retired (FORK-022). Build and
check the window in any checkout:

```bash
ROM="/path/to/the/US/rom.z64"

cmake -S . -B build/mac/video -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/mac/video
python3 scripts/port/lp64_diagnostics.py gate build/mac/video
python3 scripts/port/lp64_diagnostics.py narrowing --check build/mac/video
```

Expected: `OK: N weak references, 0 strong` (702 when this was written),
no compiler warning, `N files compiled, 0 failed` and `OK: 31 narrowings
in 18 files, all allowed`. SDL3 comes from `SDL3_MACOS_ROOT`, a prefix
holding `include/SDL3` and `lib/libSDL3.dylib`: the checkout's own
`build/mac/deps/sdl` by default, which `python3
scripts/port/macos_build.py --sdl-only` builds from the pinned archive,
or `-DSDL3_MACOS_ROOT=<prefix>`. A configure without it stops and names
that command. The link names that one library; macOS has no `libGL`.

**What goes where.** Everything is committed on `main`. The Mac's clone
installs the repository's hooks with `python3 scripts/port/hand_gallery.py
install-hook`; its old `midas.galleryDefer` setting is no longer read. A
change to the hand, arm, wardrobe or weapon icon code gets the hand
gallery's before-and-after review on the Mac itself
([the guide](hand_gallery.md)). An edit under `port/fast3d/` is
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
  so it was on `macos/strict` until the laptop landed it on 2026-12-06;
  a `main` from before that does not see the green button (the Display
  Mode row may go on saying Windowed) and saves no Display Mode at
  exit.**
- **A `midas.ini` from Windows or Linux.** Its line ends and `[data] rom=`
  path are read as on those systems (a `C:\` path is refused by name and
  the ROM is looked for in `Data`). SDL names Option and Command per
  platform, and on a Mac only once its video has started: `Left Alt` and
  `Left GUI` before, `Left Option` and `Left Command` after; Windows calls
  Command's place `Left Windows`. The game reads its binds before SDL's
  video starts and writes them (the bind screen) after, so it reads `Left
  Alt`, `Right Alt`, `Left GUI`, `Right GUI`, `Left Windows`, `Right
  Windows`, `Left Option`, `Right Option`, `Left Command` and `Right
  Command` as those keys whenever they are read, and writes names as SDL
  gives them. Since FORK-122 (2026-12-07) every build reads them, and
  `Application` and Windows' and Linux's `Menu` as the Application key,
  from one table (`portKeyName`, `port/src/port_key_names.c`), so a
  Mac's file reads on Windows and Linux as well; MAC-003's
  `portMacModifierKey` is gone. Platform case (k) checks a Windows file.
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
- **The wheel with Shift held.** While a Shift key is down, AppKit gives a
  wheel turned up or down as a sideways one, and SDL passes that on
  (`wheel.x`, with `wheel.y` 0). The Mouse Wheel Up and Down binds, the
  weapon change by default, read only up and down, so with the default
  Walk key (Left Shift) held the wheel did nothing. `input_pc.c` asks
  `portMacWheelNotches` (`port_macos.c`), which gives the sideways notch
  back as the up or down one while Shift is held and the event has no
  `y`; `test_macos_wheel.c`, run by `test_macos_host.sh`, tests it. A
  wheel or trackpad moved sideways with Shift held reads as up or down
  too; nothing in the game reads sideways scrolling.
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
  `port/fast3d/save_transfer.cpp`, strict tier, so it was on
  `macos/strict` until the laptop landed it on 2026-12-06; a `main` from
  before that has the panel code and the hook below, and its Export and
  Import still end in the message that zenity or kdialog is missing.** No Objective-C compiler checks a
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
- **HDR Output** (MAC-007, FORK-082). Graphics > HDR Output and F2 are there on a Mac, and a new install
  starts with it on (2026-12-20); HDR Peak
  Brightness and HDR Paper White are not, because macOS sets white by the
  screen's brightness and gives the headroom above it. The Mac's own
  slider, HDR Brightness (`hdr_brightness`, 0 to 100%, default 75), shares
  that headroom: the pass at swap shows the whole frame the headroom to
  the power of the share brighter, and the grade's peak is what is left
  (`portMacEdrPictureScale` and `portMacEdrGradePeak`, in
  `port/src/port_edr_math.c` since the Apple TV shares them). The window reads
  what it is given as extended sRGB, so the pass scales in that curve's
  linear light, and at 0% copies the frame untouched. There is no second
  presenter as on Windows: a game
  launched with `hdr_output=1` asks SDL for a 16-bit float back buffer
  (`SDL_GL_FLOATBUFFERS`), the last pass copies the frame into it, and the
  system shows what is above 1 brighter than white while the layer behind
  the view has `wantsExtendedDynamicRangeContent` on. Three things a
  change here must keep, each measured on macOS 27.2:
  - The view's own `wantsExtendedDynamicRangeOpenGLSurface` is read only
    when its surface is first made. The layer's switch works in play, so
    the game uses that (`port/src/port_macos_edr.c`, main thread).
  - Apple's OpenGL shows a black window when a framebuffer other than the
    window's is bound at the swap. HDR Output's pass binds the window's
    and swaps from there (`gfx_hdr.inl`); the back buffer read back whole
    while the screen was black, so only a visible run finds this.
  - A float back buffer is not free of effect with HDR Output off: with
    anti-aliasing off the game draws straight into the window, and
    pictures then differed by up to 3 levels in 255. So only a game
    launched with HDR Output on gets one, and turned on in play it says
    it starts with the next launch.

  The log has `HDR Output: the window's back buffer is float`, the
  screen's headroom (`1.20 times white now, 16.00 at most` on the
  built-in XDR display before it starts, 4.00 two seconds after at the
  brightness it was measured at) and `the window's extended range is on`.
  A hidden window never shows the brightness: that check is a person's.
- **The GL context** is 4.1 core, asked for first. The log's `GL: 30
  functions not exported by this context` counts entry points glad's
  loader asks for and Apple's core profile lacks; the renderer calls none.
- **Pipelines are built while loading** (FORK-134,
  `port/fast3d/gfx_mac_pipelines.inl`). Apple's OpenGL draws through
  Metal and builds a Metal pipeline the first time a program draws with a
  vertex layout and a blend state into a target of some format and sample
  count: 5 to 40 ms inside that draw call, once, after which macOS keeps
  it in a cache for the game's bundle identifier
  (`$(getconf DARWIN_USER_CACHE_DIR)<identifier>/com.apple.metal`). A new
  install, an update of the game or of macOS, and a change of
  Anti-Aliasing or HDR Output start without them. Compiling the shaders
  ahead (the prewarm) does not build them, so once the prewarm is done
  and at each stage load the game draws one triangle with no area with
  every program it holds, into the scene's target and into a small
  target with the level cube's formats, with the layout and blending
  each draws with in play, and one each with the Gun Glint's and Glass
  Reflections' programs. On a cold cache that is about two seconds at
  boot, before the title; on a warm one about 20 ms. `GE_PIPELINES_AHEAD=0` turns it off,
  as does part 2 of `GE_LOAD_AHEAD`. [The late-load guide](late_loads.md#pipelines-on-macos)
  has the cold-cache audit and what the warm-up leaves. The Apple TV
  build does not have it (`!TARGET_OS_TV`): it has not been measured
  there.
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
"before" build from the tool, and FORK-093 holds its first baseline. For
a before and after, build the earlier commit into its own tree from a
detached worktree (`git worktree add --detach build/mac/NAME-src
COMMIT`, the configure line above with `-S` and `-B` under
`build/mac/`) and give both executables to one session, as MAC-007 did;
a hidden smoke session took about 8 s a run on an M4 Max (72 runs in 11
minutes). Start no other program meanwhile: each launch of an AppKit
program cost the running game one frame of about 18 ms. The first run
after a change of render-target format (anti-aliasing level, HDR
Output) also has frames of 12 to 55 ms that later runs do not, while
macOS builds and stores its pipelines (FORK-082).
`late_load_audit.py --exe build/mac/video/IronSights --no-pack --env
GE_WINDOW_HIDDEN=1 --env SDL_MAC_BACKGROUND_APP=1 --keep --out
build/mac/late-loads` audits the stages (under two minutes). That audit
uses whatever Metal pipelines this Mac has already built for unbundled
programs, so it shows a later launch. Add `--bundle-id
example.cold-1.iron-sights` (any identifier under `example.` not used
before) for a new player's first launch, and delete that identifier's
cache afterwards with `--forget-bundle-id`
([the late-load guide](late_loads.md#pipelines-on-macos)).

## Platform features

MAC-003 gives the macOS game what the Linux packages give theirs around
the game itself ([its plan](macos_mac_003.md); FORK-093, "MAC-003 as
built", has each task's record). macOS-only code outside the strict tier
is in `port/src/port_macos_data.c` (plain C and libSystem, in both trees)
and `port/src/port_macos_panel.c` (AppKit, the video tree only), beside
`port_macos.c`, declared in `port/include/port_macos.h`.

**Which half is where.** On `main`: the player's folder, its defaults,
the messages that name it, the panel code, the key names of another
platform, the Display Mode kept across a quit, and the platform check
with its cases (a) to (g) and (k) to (m). Made on `macos/strict` and on
`main` since the laptop landed it on 2026-12-06: the downloads' transport
(`enhanced_fonts_http.cpp`), the weapon icon worker (`weapon_worker.cpp`,
`weapon_cache.cpp`), the call that opens a panel and the four recorded
save transfer defects (`save_transfer.cpp`, `posix_dialog.cpp` and `.h`),
About's platform line (`about.cpp`), the follow of the green button
(`gfx_sdl2.cpp`), and cases (h) to (j). The branch was retired on
2026-12-20 with the gallery gate; what it still held then went to `main`.

### The game's root

`portInitRootDir` (`port/src/main.c`) takes, on macOS:

1. **An absolute `GE_DATA_ROOT`.** It is the root, and the game makes it
   when it is missing (on macOS only; on Linux the AppImage's launcher
   does that).
2. **A bundle.** When the executable is `<x>.app/Contents/MacOS/<name>`
   the root is the player's folder,
   `~/Library/Application Support/Iron Sights/`, the home taken from
   `HOME` or, when that is unset or relative, from the password database.
   The game makes the folder when it is missing.
3. **A bare executable**, as in a build tree: the root is the
   executable's folder, as on the other platforms.

A folder made logs `ge: root: made <path>` before the `ge: root:` line;
one that cannot be made logs `ge: root: could not make <path>: <reason>`.
A `GE_DATA_ROOT` that cannot be made, and a bare executable, go on. A
bundled game whose player's folder cannot be made, or cannot be named
(no home, or a path that does not fit; it logs `ge: root: could not name
the player's folder (<cause>)`), stops before it writes anything (MAC-004
Task 3): it logs `ge: root: not playing from inside the application`,
shows one box, "Iron Sights cannot keep its settings and saves in
<folder>: <cause>." with a Quit button, before any window, and exits with
status 4. Until MAC-004 it played from the bundle's `Contents/MacOS/` and
broke its seal. `GE_NOMSGBOX` and `GE_FRAMES` skip the box, as for the
others.

**The defaults.** A bundled game whose root is the player's folder or a
`GE_DATA_ROOT` copies the package's defaults from `Contents/Resources/`
on every start (`portMacSeedDefaults`), right after the `ge: root:` line
and so before anything reads them, by the AppImage launcher's rule:
`gamecontrollerdb.txt` and `gamecontrollerdefault.txt` only when missing,
`midas_ini_help.txt` and `Data/shaders_base.txt` when missing or when
their bytes differ. It logs `ge: root: N default file(s) copied`, or
`ge: root: could not copy the default files from <resources>:
<reason>`, and goes on. The icon worker, which has `GE_ICON_WORKER` set,
copies nothing. That layout is what MAC-004's packager follows.

**The messages.** With no ROM, the game opens the ROM setup window
(FORK-131, [its guide](rom_setup.md)), which takes a ROM dropped on it or
chosen in the system's own panel and copies it into the root's `Data`
folder. When that window cannot be shown, a box names the `Data` folder by
its whole path and has two buttons, Show in Finder (the default) and
Quit; either way the game then exits with status 3. An automated run
(`GE_FRAMES` or `GE_NOMSGBOX`) gets neither: the message is logged and the
game exits with status 3. A folder the game
cannot write to is named in its message and in the log line `ge:
midas.ini: the game folder is not writable`. The other platforms'
words, and their one-button box, are unchanged.

**The weapon icon cache** stays where SDL puts it on every platform,
`~/Library/Application Support/IronSights/IronSights`, unless
`GE_ICON_CACHE_DIR` names another folder. A run with `GE_FRAMES` (every
tool's) never prepares icons.

### The stand-in bundle

The package ("The package" below) is made only from a release tree. For a
development tree, a check makes a folder shaped like the app:

```bash
python3 scripts/port/macos_platform.py bundle build/mac/video/IronSights "build/mac/platform/bundle"
```

It copies the executable to `Iron Sights.app/Contents/MacOS/IronSights`
and the four default files from `tools/` to `Contents/Resources/`. It has
no `Info.plist`, on purpose: a real bundle leaves `LSUIElement` out, so
macOS makes either one a Foreground app with a Dock icon unless the game
keeps itself out of the Dock. A hidden run does that
(`portMacStayOutOfDock`, under `SDL_MAC_BACKGROUND_APP`). The stand-in is
a folder for checks, not a product. Started without `HOME` or
`GE_DATA_ROOT`, it uses the real player's folder: only a person does
that.

### The platform check

```bash
python3 scripts/port/macos_platform.py check build/mac/video/IronSights --rom "$ROM" --work "build/mac/platform"
python3 scripts/port/macos_platform.py check build/mac/headless/IronSights --no-rom --work "build/mac/platform"
```

Each case makes its own folder under the work folder, with a `HOME` and
a `GE_ICON_CACHE_DIR` whose names have a space (one also has non-ASCII
letters), and starts the game hidden with `GE_NOMSGBOX=1`; the tool
refuses a run without those variables. `--no-rom` (which wins over
`--rom`) runs only the cases that need no ROM; `--cases a,h` runs only
the named ones. The last line is `macos_platform: OK (N checks)`, or a
`macos_platform: FAIL` line naming each failed case (exit 1); a check
that cannot start (a selection that leaves no case, an executable `otool`
cannot read) says `macos_platform: refused:` and exits 2. While a video
build's run lives, `lsappinfo` is read every 0.2 s: a run listed as a
Foreground app fails its case, and so does a run that played and was
never listed. A build that does not link `libSDL3` (`otool -L`) is taken
for headless and not watched.

| Case | What it checks | Needs | Half |
|---|---|---|---|
| (a) | the bundle under a `HOME` with non-ASCII letters: the player's folder made once, `midas.ini` and `Data/Saves` there | | `main` |
| (b) | the bundle with a `GE_DATA_ROOT` two levels from existing: made, and nothing under `HOME` | | `main` |
| (c) | the bare executable in a folder with a space: root beside it, nothing under `HOME` | | `main` |
| (d) | the first run's four defaults, the shader list read, no shader hitch in Dam; none copied the second time | | `main` |
| (e) | the no-ROM message names the `Data` folder and offers no dragged ROM; status 3 | always without the ROM | `main` |
| (f) | a read-only player's folder: named in the log, and Dam still plays | ROM, video | `main` |
| (g) | nothing downloads unasked: no request at a server on 127.0.0.1, no `ge: update:` line (one, `this copy cannot update itself`, from a local build with `GE_MAC_UPDATER` on, as every release-line tree is; none from a clean CI build's app, which may update) | ROM | `main` |
| (h) | weapon icons prepared in the foreground, the worker's log kept beside the cache, and the cache reused next time | ROM, video | branch |
| (i) | icons prepared in the background, no run listed as Foreground | ROM, video | branch |
| (j) | the worker ends within a second of its game's `SIGKILL` | ROM, video | branch |
| (k) | a `midas.ini` written on Windows: CRLF, other platforms' key names, a `C:\` ROM path | ROM, video | `main` |
| (l) | a `HOME` whose `Library` is a file: `could not make`, status 4, nothing made in `HOME` or the bundle | | `main` |
| (m) | a `HOME` too long for the player's folder: `could not name`, status 4, nothing made in `HOME` or the bundle | | `main` |
| (n) | a game started as the icon worker opens SDL's dummy sound driver, though the environment names the one that writes a file | ROM, video | `main` |
| (o) | HDR Output saved on (MAC-007): a float back buffer, the window's extended range asked for, the screen's headroom read, and the remembered GL state the driver's | ROM, video | branch |
| (p) | no HDR setting saved, as in a new install: HDR Output runs all the same, checked as in (o) | ROM, video | branch |

A blank "Needs" runs with or without the ROM (the folder-making half
alone without it). So the check runs 16 cases with the ROM (cases (h)
to (j), (n), (o) and (p) are in `macos_platform_strict_cases.py`, which `main`
has had since the branch landed on 2026-12-06; "branch" in the table is
where a case was made, and (o) and (p) are on MAC-007's branch until that lands),
and 7 without it: (a) to (e), (l) and (m). CI's
`macos-arm64-tests` job runs the headless `--no-rom` check and the
tool's unit tests (`test_macos_platform.py`,
`test_macos_platform_cases.py`, `test_macos_platform_settings_cases.py`
and `test_macos_platform_strict_cases.py`). `test_macos_host.sh` tests the C
side without a game: the folders, the defaults, the panel's and HDR
Output's message tables against AppKit, the key names and the Display
Mode rule.

### Test hooks

None is a setting or a `midas.ini` key.

- `GE_DATA_ROOT`, `HOME` and `GE_ICON_CACHE_DIR` move the root, the
  player's folder and the icon cache into a run's own folders.
- `GE_WINDOW_HIDDEN=1` makes the window and never shows it;
  `SDL_MAC_BACKGROUND_APP=1` keeps the game, and the icon worker it
  starts, out of the Dock and away from the keys; `GE_NOMSGBOX=1` (and
  any `GE_FRAMES`) makes the game's error boxes, the no-ROM box among
  them, return at once without showing. A panel is not hidden by any of
  them.
- `GE_SAVE_TRANSFER_PROBE=export` or `=import` (macOS video builds)
  opens a save panel at frame 300: "Save backups: the file panels" above.
- `GE_ABOUT` (any value; every video build) opens About / Build Info
  right after the window is made.
- `GE_WINDOW_EXERCISE=N`, with `GE_WINDOW_EXERCISE_SYSTEM=1` for the
  system's own fullscreen toggle and `GE_WINDOW_EXERCISE_QUIT=K`: the
  render thread bullet above.
- `GE_FONTPACK_BASE_URL` and `GE_HDPACK_BASE_URL` point the downloads at
  a test server (`http_fixture.py`, on 127.0.0.1); no automated run
  fetches the real packs.
- `GE_MAC_FLOAT_WINDOW=1` or `0` (macOS video builds, MAC-007) asks for
  the float window or the 8-bit one whatever `hdr_output` is saved as,
  for measuring the one against the other with one executable.
  `GE_HDR_FORCE=1` (every build with HDR Output) runs HDR Output on a
  screen that reports no headroom, as platform case (o) does.

### A visible check

A panel, a box or the system's fullscreen is on the owner's screen
whatever hides the window, so such a check is a person's or is announced
to the owner first, with how long it takes. A script that drives one
asks System Events only about the game's own process, posts a key only
to a process it has just read as frontmost by its process id, clicks
nothing blind and types no path into a panel; run it from the branch's
tree, with `HOME`, `GE_DATA_ROOT` and `GE_ICON_CACHE_DIR` in a work
folder, `GE_RENDERTHREAD=1`, a frame limit, and once under Xcode's Main
Thread Checker. An Export that saves adds its folder to the panel
service's Recent Places, which `HOME` does not move; read `defaults
domains` before and after a pass and fail it if a domain of the game's
appears ("What a visible pass leaves in the real home" above). The
checks with a mouse in hand that no script can make are the owner's list
in [MAC-003's plan](macos_mac_003.md), Task 11, Step 4.

### RetroAchievements

A macOS tree takes `-DGE_RETROACHIEVEMENTS=ON` (RA-MAC, FORK-136;
[the plan](retro_achievements_plan.md)); an Apple TV tree is refused
until RA-TV. CI's video tree is configured with it, and so is the release
tree since RA-005 (`macos_build.py`). Nothing is written for the Mac: requests go through
the system's libcurl, as the font downloads do, and the login file is
`Data/RetroAchievements/login.ini` under the game's root, the owner's
alone to read. For a bundled game that root is the player's folder; for a
development tree run by hand it is the tree's own folder, so a login made
there stays out of the player's folder.

```bash
# The client, and a test and study build for the two tools.
cmake -S . -B build/mac/video -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DGE_RETROACHIEVEMENTS=ON \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/mac/video
cmake -S . -B build/mac/ra-test -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DGE_RETROACHIEVEMENTS=ON \
    -DGE_RA_TEST=ON -DGE_RA_STUDY=ON
cmake --build build/mac/ra-test

# Five hidden runs against a stand-in server on this machine (about a minute).
GE_ROM="$ROM" python3 scripts/port/ra_stub_server.py --exe build/mac/ra-test/IronSights
```

Expected: `ra-stub: PASS`. Each run is hidden, out of the Dock and has a
home and an icon cache inside its own folder. The report against the real
set uses the owner's login and is run only by the owner or with the
owner's say; on a Mac it takes that login by name, from the tree the
owner logged in from:

```bash
GE_ROM="$ROM" python3 scripts/port/ra_coverage.py --exe build/mac/ra-test/IronSights \
    --login build/mac/video/Data/RetroAchievements/login.ini
```

Its report stays in `build/mac/ra-study` and is never committed.

### The updater's end-to-end run

The Mac build that players get has the in-game updater from the first release
after 2026-12-28 (FORK-095; UPD-008's Task 7 put `-DGE_MAC_UPDATER=ON` on the
release configure line, so the first of the two options below is now the
tree's own). A test build of it is made as a release tree with two options,
and `update_e2e_macos.py` has that game replace itself, and move itself to
another folder from a copy that cannot be replaced:

```bash
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
# About 10 minutes the first time.
python3 scripts/port/macos_build.py --work build/mac/deps --output build/mac/update-test \
    --define GE_MAC_UPDATER=ON --define GE_UPDATE_TEST=ON

# Fourteen cases, hidden (about 5 minutes).
python3 scripts/port/update_e2e_macos.py --build build/mac/update-test --rom "$ROM" \
    --work build/mac/update-e2e
```

It needs a Mac, the ROM and an Apple Development identity in the login
keychain (`--identity` picks one by name or SHA-1 when there are several).
macOS may ask whether `codesign` may use the key: answer it at the Mac. A
`codesign` that has not ended after 120 seconds stops the run with a message
saying so. The signatures ask Apple for no timestamp, and nothing is
notarized.

The tool makes two apps from the tree and serves the second, as build 200,
on 127.0.0.1. The first is run as build 100 from `run dir/apps` in the work
folder, with a home and a data root of its own there. The cases are
`automatic`, `notify`, `rollback`, `refused`, `changed`, `read-only` and
`mission`, and the seven of the move to an Applications folder below;
`--case NAME` runs one and may be repeated. Each check prints a
`PASS` or `FAIL` line and the last line counts them. `--visible` shows the
window; `--keep` keeps the work folder, which is otherwise deleted when
every check passes; `--shots N` writes a picture of every Nth frame to its
`pictures` folder (ROM-derived: never commit one). The work folder must be
below `build/`, in no Applications folder, and new or made by this tool, which
empties it. The tool refuses to
start while a game runs from this checkout's build folders. It is in no
workflow; `test_update_e2e_macos.py` and `test_update_e2e_macos_move.py`,
which sign and start nothing, are.

The move's cases (UPD-007) are `move`, `notify-move`, `move-replace`,
`move-start`, `move-foreign`, `move-rollback` and `press-install`;
`update_e2e_macos_move.py` says what each does. In all but the last the game
runs from a disk image, attached read-only and unlisted at `run dir/image`
and detached when the case ends, also when the tool is stopped by SIGTERM.
After a SIGKILL it can stay attached; the next run then stops and names the
command that detaches it. The folders a move may use are `run dir/places/first`
and `second`, given in `GE_UPDATE_TEST_APPS`; no case touches a real
Applications folder. A copy on Automatic moves without a question (owner
decision, 2026-12-27), so no case gives an answer; `GE_UPDATE_TEST_PRESS`
presses the page's button, since a hidden run takes no input and cannot open
the page. With `--visible --by-hand` the press is left out and the person at
the Mac presses the button; `--frames N` gives them the time.
`GE_UPDATE_TEST_ANSWER`, which answered the question while there was one, is
gone.

Three variables that only a `GE_UPDATE_TEST` build reads place a mission's
load against the swap. `GE_UPDATE_TEST_ASK_MS` holds the worker before it
asks to swap, `GE_UPDATE_TEST_SWAP_MS` after it was allowed to, and
`GE_UPDATE_TEST_LEAVE_MS` holds a mission's load that has found a swap in
hand. Each also notes in the log that its place was reached.

## The package

MAC-004 ([its plan](macos_mac_004.md)) makes `Iron Sights.app` and a disk
image from the release tree ("Build and check" above), and checks them as
a player gets them. Three commands, after `macos_build.py`:

```bash
# The bundle, the update archive and the image (about 10 s). Prints the image's path.
python3 scripts/port/package_macos.py --build build/mac/release --output build/mac/dist

# The package as a player gets it (about 6 min, hidden).
python3 scripts/port/package_macos.py check build/mac/dist/Iron-Sights-macos-arm64.dmg \
    --rom "$ROM" --work "build/mac/package check"

# The same without a ROM, as CI runs it (about 10 s).
python3 scripts/port/package_macos.py check build/mac/dist/Iron-Sights-macos-arm64.dmg \
    --no-rom --work "build/mac/package check no rom"
```

The packager refuses a folder that already holds a bundle and a tree that
is not a release tree: a test or comparison build, one without video, a
game that is not arm64 alone, a `build-info.json` that does not name
`aarch64`, a tree without `macos-build.json`, an SDL3 other than the one
that file records (Homebrew's is refused), or a `minos` other than the
deployment target. The command also refuses an updater test build
(`GE_UPDATE_TEST=ON`), always; any value CMake does not take for false counts
as on, and a game that holds the test switches is refused whatever the cache
says (`refuse_update_test_tree`). A tree with the in-game updater
(`GE_MAC_UPDATER=ON`), which it refused until UPD-008's Task 7, is what it
packs now. It then checks the bundle, writes the update archive
and the image, checks the image attached read-only and the archive
against the app on it, and prints the image's path; a problem is
printed as `package_macos: ...` and it exits 1. The check prints a line a
step and ends `package_macos: OK (6 checks)` with the ROM, `OK (5
checks)` without: the image's structure and the update archive beside it;
the platform cases run on the app inside the attached image (those that
only read); the 20 missions from the image, with the ROM; the platform
cases on a copy of the app; and the real home, which must hold no trace of
the identifier afterwards.

`build/mac/dist` then holds `Iron-Sights-macos-arm64.dmg`,
`Iron-Sights-macos-arm64-update.tar.gz` (the same app, for the in-game
updater), `SHA256SUMS-macos-arm64.txt` (which lists those two),
`macos-arm64-build-info.json` and `macos-arm64-build-inputs.json` (the
release tree's record, the bundled library's hash before it was rewritten,
the signature and the image's form).

**The bundle** holds exactly 21 files, the list in
`package_macos_checks.bundle_sources`, and the check compares the bundle
with it: `Contents/Info.plist`; `MacOS/IronSights`, stripped of its debug
map (`strip -S`; the `dSYM` stays in the tree); `Frameworks/libSDL3.0.dylib`,
the pinned SDL3, which the game finds through `@executable_path` and no
`LC_RPATH`; the crash reporter (MAC-005, "Crash reporting" below),
`MacOS/sentry-crash` and `Frameworks/libsentry.dylib`, also stripped,
with `Sentry-LICENSE.txt` and `sentry-build.json` in `Resources`; in
`Resources`, the four default files the game reads
(`gamecontrollerdb.txt`, `gamecontrollerdefault.txt`,
`midas_ini_help.txt`, `Data/shaders_base.txt`), the four notices
(`LICENSE.txt`, `Save-Transfer-LICENSE.txt`, `Open-Assets-LICENSE.txt`,
`rcheevos-LICENSE.txt`),
`SDL3-LICENSE.txt`, `IronSights.icns`, `build-info.json`,
`build-inputs.json` and `package.txt` (the flavor `macos-arm64-app`, which
the in-game updater will read; the check compares its bytes); and
`_CodeSignature/CodeResources`. The identifier is
`io.github.prizz.iron-sights`; the version macOS shows is the build
number; the category is games; there is no `LSUIElement`. SDL3, the SDK
and the helper, one at a time, and then the bundle are signed ad hoc, and
nothing touches the bundle after that; the check verifies each inner
file's signature and the bundle's. It also fails on a debug map left in
any of the four Mach-O files: `nm -ap` finds those paths, and `strings
-a` does not. No save, setting, log or ROM from the tree can reach it: the
packager copies only the list.

**The image** is HFS+, compressed with zlib, made with `hdiutil create
-srcfolder` (never `makehybrid`, whose image gives every file a Finder
attribute that codesign then refuses). Its volume, `Iron Sights`, holds
the app, a link to `/Applications` and `START-HERE.txt`, and nothing
else: no background and no arranged window. On macOS 27 `hdiutil create`,
`attach` and `detach` print a notice that they are deprecated in favour of
`diskutil image`; they still work.

**The update archive** (UPD-005) is the finished app again, as the
`.tar.gz` the in-game updater's readers take; Mac builds read it from the
first release after 2026-12-28 on.
Its form is fixed in `package_macos_archive.py`: one top folder, `Iron
Sights.app`, its folders and then its files in sorted order, modes 755 or
644, no owner and no time, so the same app gives the same bytes. The
packager makes it after the app is signed (and, with `--notarize`,
stapled) and before the image, and refuses an app that holds a link, a
`.DS_Store` or a `._` file. The check wants it beside the image, reads it
without `tar`, compares its files, bytes and executable bits with the app
on the image, and runs `codesign --verify --deep --strict` on the unpacked
copy; when `macos-arm64-build-inputs.json` says the package was notarized,
`stapler validate` and `spctl` as well. It also reads
`SHA256SUMS-macos-arm64.txt`, which must list the image and the archive, each
with its own SHA-256. `test_update.sh` holds the game's
own readers to the form.

**Signing for players** (MAC-006): `--identity` and `--notarize` sign
with the Developer ID and notarize; "Making a release" below has them,
the credentials and what CI does.

**A run of the real bundle by a tool** carries the identifier the
player's own copy does, so what it leaves, the player's copy finds. It
is always hidden (the variables of "Hidden runs and visible ones"; the
check refuses to start if the tools' set lacks one), has a `HOME` of its
own and attaches the image with `-nobrowse`, so no volume is listed in
Finder. It never runs `open` or Launch Services, never uses the real
player's folder, and leaves no defaults domain, no saved state and no
preferences file under the real home's `Library`; the check reads `defaults
domains` and those paths before and after and fails on a new one. A
look at the app in Finder, the Dock, a quarantined copy and the system's
prompts belonged to the owner's list in the plan (Task 8), made on
2026-12-28 with two real releases (FORK-095, "UPD-008 Task 8").

### Crash reporting

MAC-005 ([its plan](macos_mac_005.md)) reports crashes as Windows and Linux
do, with Iron Sights > System > Crash Reporting on by default.
[The crash reporting guide](crash_reporting.md#macos-builds)
covers what is sent, where the queue is and the environments. The release
tree has the SDK: `macos_build.py` builds the pinned sentry-native with
the native backend (its checkout cached with SDL3's archive under
`build/mac/deps`) and puts `libsentry.dylib`, `sentry-crash`, their dSYMs
and the game's under `build/mac/release`. The headless and video trees
have no SDK: the menu row and the opt-out work, and nothing reports.
After packaging:

```bash
# The game's dSYM bundles its sources (about 3 s; the first run fetches
# the pinned sentry-cli, about 28 MB, into build/mac/sentry-cli).
python3 scripts/port/sentry_tools.py sources \
    --debug-file build/mac/release/symbols/IronSights.dSYM/Contents/Resources/DWARF/IronSights \
    --work build/mac/sentry-cli --min 300

# The nine crash cases against a loopback receiver (about 7 s, hidden).
python3 scripts/port/test_sentry_macos.py --image build/mac/dist/Iron-Sights-macos-arm64.dmg \
    --build build/mac/release --output "build/mac/crash check"
```

The crash cases refuse to run without their loopback `GE_SENTRY_DSN`.
A release tree compiles in the project's public DSN, so a game you run
by hand with reporting on and no `GE_SENTRY_DSN` sends a crash to the
real project. The hidden runs of the other checks set `GE_NOINPUT`,
which suppresses reporting. CI uploads the three dSYMs with their
sources on each push to `main`.

## Making a release

MAC-006 ([its plan](macos_mac_006.md)) signs the package with the owner's
Developer ID, has Apple notarize it, and publishes it on each release
beside the Windows and Linux packages. A push to `main` does all of it;
the Mac is needed only to make or renew the credentials, and to sign a
package by hand.

**The credentials.** Four things, all the owner's, none in the
repository:

| What | Where it lives | Used for |
|---|---|---|
| Developer ID Application certificate, Team `2QYZ88DN8A` | the owner's login keychain (`security find-identity -v -p codesigning` lists it twice, once from the data protection keychain; the packager takes it once) | signing the code and the image |
| App Store Connect team key, Developer role | `~/.appstoreconnect/private_keys/AuthKey_<KEY ID>.p8` on the Mac | notarizing |
| `iron-sights` notarytool profile | the login keychain, made from that key | notarizing on the Mac |
| Five GitHub secrets | `pRizz/Iron-Sights`, repository secrets | CI's signing and notarizing |

The secrets are `MACOS_DEVELOPER_ID_P12` (the certificate and its private
key, exported as a `.p12`, base64), `MACOS_DEVELOPER_ID_P12_PASSWORD`,
`MACOS_NOTARY_KEY_ID`, `MACOS_NOTARY_ISSUER_ID` and `MACOS_NOTARY_KEY`
(the `.p8`'s text). `bash scripts/port/macos_signing_setup.sh`, run by the
owner in Terminal, makes all four: it walks through the certificate
(Xcode's Manage Certificates, or Apple's web page), the key, the profile
(checked with `notarytool history`), the `.p12` (checked by importing it
into a throwaway keychain, which must show the Developer ID identity
alone) and the secrets, set through `gh`'s standard input. It prints no
value, writes none into the repository, pastes the `.p12`'s generated
password from the clipboard and clears it, and deletes the `.p12` on
exit. Only the owner runs it: a session never types a password, a key or
a token, and never reads the secrets' values.

**Signing and notarizing on the Mac.** After `macos_build.py` (the
release tree, "Build and check" above), into a folder that holds no
bundle:

```bash
# Sign with the Developer ID, notarize and staple the app and the image
# (about 1 min: two submissions, each accepted in about 25 s).
python3 scripts/port/package_macos.py --build build/mac/release --output build/mac/dist-signed \
    --identity "Developer ID Application" --notarize --keychain-profile iron-sights

# The same checks as an ad hoc package (with the ROM about 6 min, hidden).
python3 scripts/port/package_macos.py check build/mac/dist-signed/Iron-Sights-macos-arm64.dmg \
    --rom "$ROM" --work "build/mac/package check signed"
python3 scripts/port/test_sentry_macos.py --image build/mac/dist-signed/Iron-Sights-macos-arm64.dmg \
    --build build/mac/release --output "build/mac/crash check signed"
```

macOS may ask once to let `codesign` use the key: that is the owner's
answer to give (Always Allow). A local package is for a test or a
fallback; players get CI's, whose build info says `ci: true`, which the
release requires.

**What the packager does** (MAC-006 Tasks 1 and 2). Without options
the packager signs ad hoc, byte for byte as before. `--identity ID` (a
keychain identity's SHA-1 or part of its name, or
`MACOS_SIGNING_IDENTITY`) signs SDL3, the SDK, the helper and the bundle
with it, each with `--options runtime --timestamp` and no entitlements,
and then the image with `--timestamp`. Only a Developer ID Application
certificate is taken; `--development` lets an Apple Development one sign
a local test, which Gatekeeper rejects. The check then wants one Team ID
throughout, the hardened runtime on the code and a secure timestamp on
every signature, and the image signed by the same team; an ad hoc file
inside a team-signed bundle is refused by name.
`macos-arm64-build-inputs.json` records the kind, the Team ID and the
certificate's SHA-1, and whether it was notarized. `--notarize` (with a
Developer ID identity) notarizes and staples the app, makes the update
archive and then the image from the stapled app, then signs, notarizes and
staples the image before writing its sums, through `notarize_macos.py`,
which takes `--keychain-profile NAME` on the Mac or `MACOS_NOTARY_KEY_ID`,
`MACOS_NOTARY_ISSUER_ID` and `MACOS_NOTARY_KEY_PATH` in CI, never prints
them, waits up to 30 minutes a submission, prints the service's log on a
refusal, and fails unless `stapler validate` passes and `spctl` says
`source=Notarized Developer ID`.

**In CI** (MAC-006 Task 4), on a push to `main` only, `macos-arm64-tests`
imports the certificate into a temporary keychain with
`scripts/port/macos_ci_keychain.sh import`, packages with `--notarize`
into `build/mac/player`, checks that package without a ROM and runs the
crash cases on it, removes the keychain and key with
`macos_ci_keychain.sh cleanup` in an `always()` step, and keeps the
notarized image and the update archive as `macos-arm64-player-package`.
Both packagings' images and archives are scanned for a ROM. Pull requests
and forks never see the secrets and keep only the ad hoc package.

The `publish` job (Task 5) then waits for `macos-arm64-tests` as for
every other package, checks the sums of the image and the update archive
and that the build info names the release's commit, `ci` true, `dirty`
false and `aarch64`, attests both with the other packages, and releases
`Iron-Sights-macos-arm64.dmg`, `Iron-Sights-macos-arm64-update.tar.gz`,
`SHA256SUMS-macos-arm64.txt`, `macos-arm64-build-info.json` and
`macos-arm64-build-inputs.json`, five of the release's 26 files.
`build-596.1-6df976a9405b` was the first release to carry a Mac package;
the archive joined it with UPD-005. The
release's notes have a macOS paragraph; the image's `START-HERE.txt` is
`scripts/port/macos/START-HERE.txt`.

**When something expires or leaks.**

- *The certificate* made on 2026-12-08 expires on 2028-01-07, 13
  months later (`security
  find-certificate -c "Developer ID Application" -p | openssl x509
  -noout -enddate`). Every signature carries a secure timestamp, so
  copies signed before then keep opening after it. Before it expires,
  run the wizard again: it makes a new certificate and replaces
  `MACOS_DEVELOPER_ID_P12` and its password; the next push to `main`
  signs with it, and `macos_ci_keychain.sh` refuses a `.p12` that holds
  anything but one Developer ID identity. While the old certificate is
  still in the keychain, `--identity "Developer ID Application"` matches
  two and is refused: give the new one's SHA-1. Do not revoke the old
  certificate for a renewal: Apple's revocation can stop copies players
  already have from opening. Revoke it only if its private key leaked,
  then make a new one at once.
- *The membership* is yearly. While it lapses nothing new can be
  notarized and CI's notarizing step fails; published copies keep
  opening.
- *The key* does not expire. If it leaks, revoke it in App Store Connect
  (Users and Access > Integrations > App Store Connect API), and run the wizard to
  make a new key, profile and the two `MACOS_NOTARY_*` secrets that
  change.
- *A refusal* from Apple fails the step, and `notarize_macos.py` prints
  the service's log, whose `issues` name the file and the problem. The
  submissions are listed by `xcrun notarytool history --keychain-profile
  iron-sights`.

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

- HDR Output has not been seen on any Mac but the one it was
  made on (the built-in XDR display, macOS 27.2): an ordinary display,
  an external HDR monitor, or macOS 14 to 26. On macOS 11 to 13 the
  layer has no switch (`CALayer` gained it in 14), and the game says HDR
  Output is unavailable.
- A headless build compiles nothing under `port/fast3d/`.
- With Exclusive chosen as the Display Mode, the game does not follow the
  green button's fullscreen, by design (the follow would call it
  exclusive).
- No ROM dropped on the app or chosen in a panel, and no "try again" in
  the no-ROM box: a player puts the ROM in the `Data` folder the box
  names.
- An updater was not in this build until 2026-12-28 (MAC-006's decision 5:
  a player downloaded each build and replaced the app). It is now
  (FORK-095, UPD-005 to UPD-008): the code is built with
  `GE_MAC_UPDATER=ON`, which is off by default in `CMakeLists.txt` and on
  in `macos_build.py`'s release configure line ("The updater's end-to-end
  run" and "The package", above). Only a clean CI build's app updates.
- Suspend points, as every 64-bit build.
