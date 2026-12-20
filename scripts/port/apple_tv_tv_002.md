# TV-002 The App in the tvOS Simulator Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Status:** Drafted on 2026-12-08 from measurements on `main` at b80c631;
accepted by the owner on 2026-12-08, all three
[decisions](#decisions-for-the-owner) as recommended. Tasks 1 (SDL2
for tvOS with the scene patch), 2 (the video tree links for tvOS), 3
(the game starts as a tvOS app), 4 (ES 3.0, and the screen is SDL's
framebuffer), 5 (the tools run the app in the simulator), 6 (the
comparison, with a picture fault recorded for TV-004), 7 (the app, its
icons and a run by hand) and 8 (CI builds the video trees) are done, and
Task 9's steps 1 and 2 (2026-12-09); the laptop's list is done and
`tvos/strict` is landed on `main` (2026-12-09, the commit "TV-002 Task 9:
the laptop's gallery, tvos/strict lands on main"). **Done on
2026-12-09:** a Mac session rebuilt the tvOS and macOS trees from `main`
at 7ec301b and reran the task check's steps 1 to 4 there, all passing
(FORK-123, "TV-002 Task 9 step 3"); TV-003 is next.

**Goal:** The 64-bit game with its picture and sound builds for tvOS as
an app, runs in the tvOS simulator through OpenGL ES 3, draws the title
screen, the menus and a mission, and gives the same simulation, picture
digests and sound as the aarch64 Linux build; its strict-tier part sits on
one branch, landed on `main` through the owner's laptop.

**Architecture:** The measurements below show the video tree is close: with
seven stubs it compiles and links for the simulator and the Apple TV, and
in the simulator it boots, reads the ROM, opens a UIKit window with an
OpenGL ES 3.0 context, plays sound through Core Audio and sees the Siri
Remote as a controller. Four things stand between that and a picture: the
game must start inside UIKit's run loop (SDL's `SDL_main`), the context
list must ask for ES 3.0, glad must load the ES functions, and the screen
must be SDL's framebuffer, which on tvOS is not framebuffer 0. A UIKit app
needs its `Info.plist`; embedded in the executable it lets the harnesses
keep running one bare file through `simctl spawn`, as in TV-001. So the
milestone is: keep each compile cause to its platform, start the game the
UIKit way, find the screen, make the tools run the app, compare it with
aarch64 Linux, and wrap it as an app with its icons. Every strict-tier
edit is inside a tvOS test, so no other build's objects change.

**Tech Stack:** C, C++ and Objective-C (Apple clang 21, Xcode 27.2, the
tvOS 27.2 SDK and simulator), SDL2 2.32.10 built static with a pinned
scene patch, OpenGL ES 3.0 through glad, CMake with Ninja, Python 3
standard library (Pillow for `make_brand_art.py`, as now), `xcrun simctl`
and `xcrun actool`.

**Spec:** [apple_tv_plan.md](apple_tv_plan.md): "What was measured" (3 to
7), "Design" (Build, The app's life, Picture), verification items 2 and
7, milestone TV-002 and its accepted decisions (2: OpenGL ES 3; 3: SDL2
with a pinned scene patch; 7: tvOS 17). Read it first, then
[TV-001's plan](apple_tv_tv_001.md), whose toolchain file and simulator
helper this one extends, [MAC-002's plan](macos_mac_002.md) ("Landing:
the strict branch", Tasks 3 and 5), `AGENTS.md` and
[the 64-bit rules](native_64bit_rules.md): "macOS trees and checks",
"The macOS window", "The play harness with video and sound",
"The equivalence runner".

## What was measured for this plan (2026-12-08, `main` at b80c631)

On the owner's Mac: macOS 27.2, Apple clang 21.0.0, Xcode 27.2 with the
tvOS 27.2 SDK and simulator runtime, the Apple TV 4K (4th generation)
simulator, booted and shut down by `tvos_sim.py run` each time. A copy of
the tree (`git archive HEAD`) in a scratch folder was edited and built
there; nothing in the repository was written. SDL2 was the parent plan's
scratch build of the pinned 2.32.10 archive with its scene patch (the
archive's SHA-256 matches `macos_build.py`'s `SDL_SHA256`). The ROM was
read through `GE_ROM`.

- **The video tree compiles and links with seven stubs.** The parent
  plan's three causes, stubbed under `TARGET_OS_TV`: `fork` and `execve`
  in `weapon_worker.cpp` and `posix_dialog.cpp` return failure, `execv` in
  `save_transfer.cpp` likewise; the four `info.cocoa.window` reads give a
  null window; `port_macos.c`'s Core Graphics cursor call is skipped. With
  the tvOS SDL2's static libraries and the 15 frameworks its `sdl2.pc`
  names (CoreVideo, CoreAudio, AudioToolbox, AVFoundation, CoreBluetooth,
  CoreGraphics, Foundation, GameController weak, Metal, OpenGLES,
  QuartzCore, UIKit, CoreHaptics weak), plus `objc`, the simulator tree
  builds in 6 s and the device tree too: `OK: 702 weak references, 0
  strong`, `platform TVOSSIMULATOR` and `TVOS`, `minos 17.0`.
- **It boots in an app.** In a bundle with the parent probe's
  `Info.plist` (its scene manifest naming a scene delegate class compiled
  into the game), signed ad hoc and started with `simctl launch
  --console-pty`, the game logs its root (a folder on the Mac given as
  `GE_DATA_ROOT`), reads the ROM from `GE_ROM`, passes `ge: lp64: address
  space OK` and writes `midas.ini`. A simulator app reads and writes the
  Mac's paths.
- **SDL must start the game.** Then `ge: FATAL: Could not init SDL:
  Application didn't initialize properly, did you include SDL_main.h`.
  With `SDL_main.h` included before `main` in `port/src/main.c` (tvOS
  only), the game's `main` becomes `SDL_main`, which `libSDL2main.a`'s
  `main` calls from `SDL_UIKitRunApp` after UIKit has launched.
- **The context list.** The macOS entries (4.1 and 3.2 core) fail on
  tvOS. With `{ 3, 0, SDL_GL_CONTEXT_PROFILE_ES }` for tvOS: `SDL: created
  GL3.0es context`, a 1920 x 1080 window, drawable 3840 x 2160, video
  driver `uikit`, `OpenGL ES 3.0 APPLE-24.0.2`, "Apple Software
  Renderer", GLSL ES 3.00; Core Audio at 22,050 Hz; the Siri Remote as
  controller `'Gamepad'`. SDL also printed `You need
  UIApplicationSupportsIndirectInputEvents in your Info.plist for mouse
  support` and, from a `SDL_GetPrefPath` call (`weapon_cache.cpp:404`),
  that tvOS has no persistent local storage.
- **glad.** The desktop loader then crashed (`SIGSEGV` in
  `gfx_opengl_init`, `gfx_opengl.cpp:1876`): it reads "OpenGL ES 3.0" as
  3.0 and leaves `glDepthRangef` unloaded, and the fallback
  `glDepthRange` is not in ES. `gladLoadGLES2Loader`, as the browser build
  uses, fixed it.
- **The screen is not framebuffer 0.** Running, the game drew 343 calls a
  frame and logged GL errors 0x0506, 0x0502 and 0x0500, and nothing
  reached the screen: the simulator's screenshot showed the system's blur,
  and the game's own screenshots (`GE_SHOT`) were black. SDL on UIKit
  draws into a framebuffer of its own: `GL_FRAMEBUFFER_BINDING` after the
  context is 1. Making the renderer's screen buffer that framebuffer
  (`framebuffers[0].fbo` and its three binds of 0) gave 0x0502 and 0x0500
  and still black: `gl_blit_to` and others still read 0 as "the screen".
  With the render thread off, MSAA off and the state shadow off
  (`GE_GLSHADOW=0`) the same. Not settled; Task 4 starts here. A probe
  that clears to teal through the same SDL2 shows in the screenshot, so
  the window and its presentation work.
- **The working folder.** A launched app's working folder is its
  installed bundle (read-only on a device): the game's screenshots landed
  there. Under `simctl spawn` it is the simulated device's data folder.
- **`simctl spawn` runs the app.** The bundle's executable, spawned from
  its folder on the Mac with no install, with `GE_FRAMES=120`: window, ES
  3.0 context, `ge: frame limit reached: frames=120 gfxtasks=115`, the
  pool peaks, exit 0. A bare copy of the executable does the same when
  its `Info.plist` is embedded (`-Wl,-sectcreate,__TEXT,__info_plist`);
  without it the child stops at once with signal 5 (UIKit's scene check),
  exit 133. So the harnesses' one-file copy and parallel runs carry over.
- **Speed.** The simulator renders in software. At 3840 x 2160 a frame
  of 7 calls took about 550 ms and one of 343 calls about 800 ms; the
  picture digest's no-draw mode skips that cost.
- **Tools.** `xcrun actool` (Xcode 27.2) is present, for an asset catalog
  of tvOS's layered icons and Top Shelf image.
- **Left behind.** One crash report of the signal-5 run,
  `~/Library/Logs/DiagnosticReports/IronSights-2026-12-08-125414.ips`;
  the simulator was shut down after each run, with nothing installed.

## What TV-002 owns, and what it leaves

It owns the parent plan's verification item 2 (the app draws the title,
the menus and a mission in the simulator; its pictures compared where the
ES path draws the same) and item 7 for its own commits; the scene patch;
`tvos_build.py`; the bundle, its `Info.plist` and icons; the four Cocoa
uses, the cursor call and the three process uses kept to their
platforms; the screen framebuffer. It leaves to TV-003 the player's data
(the ROM's way in, where saves live, the `SDL_GetPrefPath` call), the
remote and controllers on every screen, the Menu button, pausing in the
background, the icon worker in process, the dialogs as in-game messages
and the downloads; to TV-004 the device, its GPU, frame time and the
render thread's default there; to TV-005 the guide and the CI job that
runs the simulator. On tvOS the three process uses fail as a feature that
is not there: icons fall back to names, a dialog is not shown, a save
transfer reports it cannot restart.

## Landing: the strict branch

As MAC-002's "Landing", with these names. The checkout stays on `main`.
Strict-tier work happens in a second working tree:

```bash
git worktree add -b tvos/strict ../Iron-Sights-tvos-strict main
```

- **`W`** is that folder; its trees are `W/build/tvos/...` and
  `W/build/mac/...`. The clone has `midas.galleryDefer` set, so a
  strict-tier commit on the branch passes its hook with the gallery
  stale. `review/hand-gallery` is never regenerated on the Mac.
- A task's changes are made and checked in `W`. Its files outside the
  strict tier are committed on `main` from the checkout (only `W`'s
  uncommitted hunks, never a whole file) and pushed, `main` is merged into
  the branch, then its strict-tier files are committed on the branch.
  Each task lists its files under **Main** and **Branch**.
- Every edit under `port/fast3d/` sits inside `#if defined(__APPLE__) &&
  TARGET_OS_TV` (`<TargetConditionals.h>`), so no other build compiles
  it: `compare_win32.py` stays identical and each macOS object the edit
  touches disassembles the same (`otool -tV`, before and after).
- A workflow change that needs the branch lands with it. The branch is
  pushed after each task, never force-pushed, never rebased, and never
  merged into `main` from the Mac.

## Global Constraints

- **Other builds unchanged.** `python3 scripts/port/compare_win32.py
  commits HEAD WORKTREE` exits 0 before every commit that touches a
  shared file or `CMakeLists.txt`; the macOS trees configure and draw as
  today; the 64-bit gate passes.
- **tvOS-only code** lives in `port/src/port_tvos.m` (Objective-C; CMake
  enables `OBJC` only when `CMAKE_SYSTEM_NAME` is `tvOS`), under `-Wall
  -Wextra -Werror` and under 500 lines, in `port/tvos/` (the
  `Info.plist` template), and in `scripts/port/tvos/` (the scene patch). An edit to a shared file is
  behind `TARGET_OS_TV`; one that is macOS's alone becomes
  `TARGET_OS_OSX` where tvOS would otherwise compile it.
- **No ROM in any bundle, artifact or Git.** TV-002 runs the game in the
  simulator with `GE_ROM` only; copying the ROM into an app is TV-003.
- **The simulator is left as found.** Booted only if shut down, then shut
  down; an app installed by `tvos_build.py run` is uninstalled before it
  returns. No run writes in the simulator's data folder or the app's
  bundle: the game's working folder on tvOS is its root.
- **Downloads.** `tvos_build.py` takes SDL2 through `macos_build.py`'s
  pinned URL and SHA-256 (the same archive, reused from
  `build/mac/deps/downloads` when there). Nothing else is downloaded.
- **Every commit updates FORK-123.** TV-002 changes nothing a player
  meets (no build is shipped for tvOS), so no `WHATS_NEW.md` line;
  commits touching `src/`, `port/` or `include/` end with `Changelog:
  none`. Never `--no-verify`; messages end with `Co-Authored-By: Claude
  Opus 5.5 <noreply@anthropic.com>`. Delivery direct to `main`.
- **Render performance and load before play.** Every new per-frame path
  is tvOS-only; other builds' objects are unchanged (above), so their
  benchmark is not owed. The simulator renders in software, so tvOS's
  own cost is measured on the device in TV-004. Nothing new loads during
  play.
- tvOS trees and run output live under `build/tvos/`; run output is
  deleted before each push. Python uses the standard library only.

### Task check

Every task ends by running what exists of this, in `W` at the branch's
tip, and recording the results in FORK-123. `ROM` is the ROM's path.

```bash
# 1. TV-001's task check, steps 1 to 4: the headless tvOS trees, the boot
#    in the simulator, macOS's headless tree, boot and CMake tests.
# 2. The tvOS video trees (from Task 2).
python3 scripts/port/tvos_build.py sdl --sdk appletvsimulator
cmake -S . -B build/tvos/video -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON && cmake --build build/tvos/video
python3 scripts/port/tvos_build.py sdl --sdk appletvos
cmake -S . -B build/tvos/video-device -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DGE_TVOS_SDK=appletvos -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON && cmake --build build/tvos/video-device
# 3. The video mission smoke in the simulator (from Task 5).
python3 scripts/port/tvos_sim.py run -- python3 scripts/port/audit_buffers.py --mission-smoke build/tvos/video/IronSights --rom "$ROM" --video --frames 10000 --jobs 4 --output build/tvos/smoke-video/missions.json
# 4. macOS's video tree and its smoke, and the disassembly of each macOS
#    object a shared edit touched, before and after.
cmake -S . -B build/mac/video -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON && cmake --build build/mac/video
python3 scripts/port/audit_buffers.py --mission-smoke build/mac/video/IronSights --rom "$ROM" --video --frames 1800 --jobs 4 --output build/mac/smoke-video/missions.json
# 5. TV-001's step 5: the Linux 64-bit gate and compare_win32.py.
```

Expected: steps 1 as in TV-001; step 2 both trees `OK: N weak
references, 0 strong` (N about 702; the strong count may not move),
`platform TVOSSIMULATOR` and `TVOS`, `minos 17.0`; step 3 20 `PASS`; step
4 20 `PASS` and no disassembly difference; step 5 as in TV-001.
`build/mac/video` and `build/mac/headless` are trees the owner uses:
build them, never delete them. Times: step 2 seconds once SDL2 is built
(about 15 s each); step 3 about 15 minutes (14 min 34 s in Task 5); step 4 about 3 minutes;
step 5 about 15 minutes.

## Review Focus

1. **A tvOS line in a macOS or Windows object.** A guard written as
   `#ifdef __APPLE__` alone, or `TARGET_OS_TV` used without its header,
   compiles the tvOS branch on macOS or none at all. Expected: the
   disassembly check of step 4 and `compare_win32.py` find no difference;
   `test_tvos_guards.py` (Task 2) fails a `TARGET_OS_TV` in a file that
   does not include `<TargetConditionals.h>` or `port_tvos.h`.
2. **A run that writes into the simulator.** The working folder under
   `simctl spawn` is the simulated device's data folder, and a launched
   app's is its bundle. Expected: the game changes to its root at start
   on tvOS (Task 3); `test_tvos_build.py` checks `run` leaves nothing
   installed, and the smoke's screenshots land in each case's folder.
3. **The screen framebuffer elsewhere.** Bloom, HDR, the grade, the
   screenshot and the window blit each bind or test framebuffer 0.
   Expected: one name for the screen in the renderer (Task 4), and a run
   with `GE_GLSHADOW_CHECK=1` that reports no mismatch.
4. **An `Info.plist` that drifts from the build.** The deployment target
   or bundle identifier written in two places. Expected: the template's
   `MinimumOSVersion` comes from `GE_TVOS_DEPLOYMENT_TARGET` and the
   identifier from one CMake cache value; `test_tvos_cmake.py` reads the
   embedded section of a configured tree.
5. **The scene patch on another SDL2.** A new pinned version leaves the
   patch unapplied or half applied. Expected: `tvos_build.py sdl` refuses
   an archive whose hash is not the pinned one, and the patch is applied
   with `patch --dry-run` first, failing the build when it does not apply
   whole (`test_tvos_build.py`).

---

### Task 1: SDL2 for tvOS, with the scene patch

**Files:**
- Main: `scripts/port/tvos_build.py` (new), `scripts/port/tvos/sdl2-scene.patch`
  (new), `scripts/port/test_tvos_build.py` (new),
  `.github/workflows/windows-release.yml` (the tests job's list),
  `fork_changes/FORK-123.md`

**Interfaces:**
- Produces: `tvos_build.py sdl --sdk {appletvsimulator,appletvos} [--work
  DIR]` (default `build/tvos/deps`), which writes
  `DIR/<sdk>/{include/SDL2/,lib/libSDL2.a,lib/libSDL2main.a}` and prints
  that prefix; `sdl_prefix(work: Path, sdk: str) -> Path` and
  `SCENE_PATCH: Path`, used by later tasks; SDL's version and SHA-256
  imported from `macos_build.py`.

- [x] **Step 1:** The patch: the measured 13 lines in
  `src/video/uikit/SDL_uikitwindow.m`'s `UIKit_CreateWindow`, which give
  the new window the connected window scene, waiting up to 2 s for it,
  under `@available(tvOS 13.0, iOS 13.0, *)`; its comment names this plan.
- [x] **Step 2:** `test_tvos_build.py`, failing first: the patch applies
  whole to the pinned archive (`patch --dry-run -p1`), an archive with
  another hash is refused before unpacking, the configure arguments carry
  `-DCMAKE_SYSTEM_NAME=tvOS`, the SDK, `-DCMAKE_OSX_DEPLOYMENT_TARGET`
  read from `cmake/tvos.cmake`, `-DSDL_STATIC=ON -DSDL_SHARED=OFF
  -DSDL_TESTS=OFF`, and the source prefix maps of `macos_build.py`.
  Skips off a Mac where it needs Xcode.
- [x] **Step 3:** `tvos_build.py sdl`, reusing `macos_build.py`'s
  `download`, `prefix_map` and `run`; a built prefix whose recorded hash
  and patch hash match is reused.
- [x] **Step 4:** Both SDKs build (about 15 s each, 266 steps); the tests
  pass; `test_tvos_build.py` joins CI's tests list. FORK-123; commit;
  push. No task check yet beyond TV-001's.

As done (2026-12-08): `scripts/port/tvos/sdl2-scene.patch` is the measured
13 lines with a comment naming this plan (15 with it). `tvos_build.py sdl`
unpacks a fresh source for each SDK, applies the patch with `patch
--dry-run` first, configures with `-Werror=unguarded-availability` as the
macOS build does, and records its inputs in `tvos-sdl.json`. Each SDK built
in about 16 s; the objects say platform 8 (simulator) and 3 (Apple TV),
`minos 17.0`, and name no home folder. The install also writes
`libSDL2_test.a`, unused.

### Task 2: The video tree compiles and links for tvOS

**Files:**
- Main: `CMakeLists.txt` (the tvOS refusal of `GE_VIDEO` goes; an
  `SDL2_TVOS_ROOT` cache path, default `build/tvos/deps/${GE_TVOS_SDK}`,
  refused with the `tvos_build.py sdl` line when its library is missing;
  the static link and frameworks above; `port_macos_panel.c` and
  `port_hidpi.c` left out of tvOS), `cmake/tvos.cmake` (its comments),
  `port/src/port_macos.c` (the cursor call under `TARGET_OS_OSX`),
  `port/src/input_pc.c`, `port/src/video.c` (their Cocoa window reads
  under `TARGET_OS_OSX`), `scripts/port/test_tvos_cmake.py` (the video
  build is no longer refused: a case that it configures),
  `scripts/port/test_tvos_guards.py` (new), `fork_changes/FORK-123.md`
- Branch: `port/fast3d/gfx_sdl2.cpp` (its Cocoa read),
  `port/fast3d/save_transfer.cpp` (its Cocoa read and `execv`),
  `port/fast3d/weapon_worker.cpp`, `port/fast3d/posix_dialog.cpp` (their
  `fork` and `exec`), each under `TARGET_OS_TV` giving the failure the
  caller already handles

**Interfaces:**
- Produces: the trees `build/tvos/video` and `build/tvos/video-device`
  (task check step 2), and in each shared file the guard form later tasks
  copy.

- [x] **Step 1:** `test_tvos_guards.py`, failing first: every file under
  `port/` and `src/` that names `TARGET_OS_TV` or `TARGET_OS_OSX`
  includes `<TargetConditionals.h>` (directly or through `port_tvos.h`),
  and no file uses either under a bare `#ifdef`.
- [x] **Step 2:** The guards and the CMake branch, in `W`. The video
  trees build and link for both SDKs (task check step 2).
- [x] **Step 3:** The task check, steps 1, 2, 4 and 5; FORK-123; commit
  `main` then the branch; push both.

As done (2026-12-08): the compiler's list was the measured seven files
plus one: `video.c`'s save transfer probe calls `port_macos_panel.c`, which
tvOS leaves out, so on tvOS the probe reads as unset. `port_hidpi.c` stays
in the tvOS build (the headless tree already compiled it and nothing calls
it there). Each file includes `<TargetConditionals.h>` inside its existing
`__APPLE__` include block: that line is outside a tvOS test, so every
touched macOS object was compared, and all eight (the video tree's seven,
the headless tree's `port_macos.c`) disassemble the same before and after.
The guard test cannot fail first, as no file tested `TARGET_OS_` before;
its four cases on made-up text show that it finds each wrong form.

### Task 3: The game starts as a tvOS app

**Files:**
- Main: `port/src/port_tvos.m` (new: the scene delegate class
  `IronSightsSceneDelegate`, a `UIResponder <UIWindowSceneDelegate>` with
  a `window` property, as the probe's), `port/include/port_tvos.h` (new),
  `port/tvos/Info.plist.in` (new), `CMakeLists.txt` (`OBJC` for tvOS;
  the template configured and embedded with
  `-Wl,-sectcreate,__TEXT,__info_plist`), `port/src/main.c` (on tvOS:
  `SDL_main.h` before `main`; the working folder changed to the root once
  it is known), `scripts/port/test_tvos_cmake.py`,
  `fork_changes/FORK-123.md`

**Interfaces:**
- Consumes: Task 2's trees.
- Produces: `GE_TVOS_BUNDLE_ID` (CMake cache, default per decision 3);
  the embedded `Info.plist` keys: `CFBundleExecutable` `IronSights`,
  `CFBundleIdentifier`, `CFBundleName` `Iron Sights`,
  `CFBundlePackageType` `APPL`, `CFBundleSupportedPlatforms` (the SDK's),
  `MinimumOSVersion` (`GE_TVOS_DEPLOYMENT_TARGET`), `UIDeviceFamily` `[3]`,
  `UIRequiredDeviceCapabilities` `[arm64]`,
  `UIApplicationSupportsIndirectInputEvents` true, and the scene manifest
  (one scene, `UISceneDelegateClassName` `IronSightsSceneDelegate`).

- [x] **Step 1:** `test_tvos_cmake.py`'s new case, failing first: a
  configured simulator video tree's executable carries an `__info_plist`
  section whose `MinimumOSVersion` is `17.0`, whose identifier is the
  cache value, and whose scene delegate class is in the executable's
  symbols.
- [x] **Step 2:** The files above. In the simulator, through
  `tvos_sim.py run`, spawn the bare executable with `GE_ROM`, a
  `GE_DATA_ROOT` in a scratch folder and `GE_FRAMES=120`. Expected until
  Task 4: SDL starts (no `did you include SDL_main.h` line, no signal 5)
  and the game stops at the context list, which has no ES entry yet;
  nothing new in the simulator's data folder.
- [x] **Step 3:** The task check; FORK-123; commit; push.

As done (2026-12-08): no `port_tvos.h` was needed, as nothing in the game
calls `port_tvos.m` (UIKit finds the delegate class by name). The test reads
the configured `tvos/Info.plist` and the link line in `build.ninja`, not the
built executable; the executable was checked by hand (`otool -s __TEXT
__info_plist`, the class in its symbols, `LC_MAIN` at SDL2main's `main`).
The embedded plist's versions are `1.0` and `1` until Task 7's bundle. The
change to the root is made on every tvOS build, the headless one too: a
harness's copied executable makes the root its case folder, so relative
files land where the harnesses look, as on macOS.

### Task 4: ES 3.0, and the screen is SDL's framebuffer

**Files:**
- Branch: `port/fast3d/gfx_sdl2.cpp` (`{ 3, 0, SDL_GL_CONTEXT_PROFILE_ES }`
  as tvOS's only entry; the screen's binds), `port/fast3d/gfx_opengl.cpp`
  (`gladLoadGLES2Loader` on tvOS; one name for the screen framebuffer,
  read from `GL_FRAMEBUFFER_BINDING` once after the context is made and
  before the state shadow is installed, used wherever the renderer now
  binds or tests 0 for the screen), `port/fast3d/gfx_gl_shadow.inl` and
  the `.inl` passes as the search finds them
- Main: `fork_changes/FORK-123.md`

**Interfaces:**
- Produces: `gl_screen_fbo` (`GLuint`, `gfx_opengl.cpp`, 0 on every
  platform but tvOS), read by every pass that targets the screen.

- [x] **Step 1:** Every place the renderer binds, blits to or tests
  framebuffer 0 for the screen, listed (`port/fast3d/*.cpp`, `*.inl`) and
  each given `gl_screen_fbo`, on tvOS only.
- [x] **Step 2:** In the simulator, the 120-frame spawned run: `SDL:
  created GL3.0es context`, `ge: video: window + GL context up`, no `ge:
  gfx: GL error` line, and with `GE_SHOT=100` a screenshot of the title
  screen, read by eye. A GL error left is traced to its call
  (`GE_GLSHADOW_CHECK=1`, then `glGetError` after each call of the frame
  in a scratch copy) before anything else changes.
- [x] **Step 3:** The menus and a mission by eye: `GE_STAGE=dam
  GE_STAGE_AFTER=1 GE_SHOT=600`, 1,800 frames; a picture that is wrong (a
  missing surface, a wrong colour, a seam) stops the task. The ES path's
  known differences (no no-perspective shading, no mip LOD bias, the
  shaders' `mediump`) are the browser's and are recorded, not fixed here.
  *Corrected in Task 6:* the browser's fragment shaders are `highp`, and
  tvOS now declares `highp` in both stages; the near polygons Task 6
  found wrong stayed wrong with it (FORK-123).
- [x] **Step 4:** `GE_GLSHADOW_CHECK=1` over the same run: no mismatch.
  The render thread's two settings both draw. The task check; FORK-123;
  commit the branch; push.

As done (2026-12-08): the screen's name is not given to each pass.
`port/fast3d/gfx_gl_screen.inl` (new, tvOS only) sits between glad's
pointers and the driver, below the state shadow: a bind of framebuffer 0
binds SDL's (1 in the simulator), a binding query that would answer SDL's
answers 0, and `GL_BACK` or `GL_FRONT` read from it becomes its colour
attachment, so no pass changed and the shadow records 0 for the screen.
Three more causes of a black picture were found with a scratch tracer
(deleted): SDL's swap presents whatever renderbuffer is bound and the
renderer binds its own, so `gfx_opengl_screen_before_swap()` binds SDL's
colour renderbuffer (read once, as SDL leaves it bound) just before the
swap; `GL_CLAMP_TO_BORDER` is not in ES 3.0, so the grown-glyph wrap is
`GL_CLAMP_TO_EDGE` on tvOS as in the browser (the browser's shader
border, which that wrap needs, followed on 2026-12-19: FORK-123, "Stray
pixels beside text"); and the screenshot reads
`GL_RGBA` and packs it, as ES guarantees only that format. The renderer
already reads `gl_es` from the context, so the browser's ES differences
apply unchanged. Measured: at the default 3840 x 2160 drawable a title
frame takes about 0.4 s and a Dam frame 40 s; with
`SDL_VIDEO_HIGHDPI_DISABLED=1` the drawable is 1920 x 1080, a title frame
0.19 s, a menu frame about 1.7 s and a Dam frame 9 s (for Task 5 step 2).
Step 3 ran at 1080p: the legal screen, the gun barrel, Select File, the
folder menu and the Dam briefing (`GE_AUTOSTART`, render thread off,
stopped by its 1,500 s limit at frame 850) and Dam's intro camera
(`GE_STAGE=dam`, render thread on, 3,600 ticks, 9 frames drawn) all drew
whole by eye, and the legal screen matched the macOS reference's. Step 4: no `MISMATCH` line in any run, `0 mismatches` at
frame 600 of both render-thread-off runs; render thread on (auto) and off
(`GE_RENDERTHREAD=0`) both draw.

### Task 5: The tools run the app in the simulator

**Files:**
- Main: `scripts/port/lp64_play_run.py` (`host_video_variables`: under
  the simulator helper, no `SDL_VIDEODRIVER`, `GE_WINDOW_HIDDEN` or
  `SDL_MAC_BACKGROUND_APP`), `scripts/port/lp64_equiv_pictures.py` and
  `scripts/port/audit_buffers.py` where they set the same,
  `scripts/port/tvos_sim.py` (whatever the measurement below needs),
  their tests (`test_lp64_play_run.py` or its neighbours, with
  `tvos_sim_testkit.FakeSimulator`), `fork_changes/FORK-123.md`

**Interfaces:**
- Consumes: Task 4's picture; TV-001's `tvos_sim.launch`, `environment`,
  `end`.
- Produces: a video case under `tvos_sim.py run` that is drawn, judged
  and screenshotted like a macOS one, with its screenshots in the case's
  folder.

- [x] **Step 1:** The tests, failing first: under `FakeSimulator`, a video
  case's spawn carries `GE_WINDOW`, `GE_NOINPUT`, `GE_TICKHZ`, `HOME` and
  `GE_ICON_CACHE_DIR` and none of the three macOS variables.
- [x] **Step 2:** Measure, and record: the drawable a video case gets
  (with `GE_WINDOW` set a macOS run keeps one pixel a point; on tvOS
  whether that gives 1920 x 1080), the time of one mission's 1,800 frames
  drawn, and of the Apple TV 4K (at 1080p) simulator if that is smaller.
  Decision 1 sets what runs drawn.
- [x] **Step 3:** Task check step 3 passes: 20 `PASS`, each with `ge:
  video: window + GL context up`; its time recorded as the step's
  estimate. With `--timeout-scale` if decision 1's measurement needs it.
- [x] **Step 4:** The task check; FORK-123; commit; push.

Steps 1 and 2 as done (2026-12-08): the host's display variables are left
out in one place, `tvos_sim.environment`, which every harness's child
passes through (`HOST_DISPLAY_VARIABLES`: `SDL_VIDEODRIVER`,
`GE_WINDOW_HIDDEN`, `SDL_MAC_BACKGROUND_APP`), not in each tool;
`test_audit_buffers.py` runs a video mission under `FakeSimulator` with a
Mac's variables. Measured in the simulator, through the smoke tool: with
`GE_WINDOW` set the drawable is 1920 x 1080 (the Apple TV 4K at 1080p
simulator is no smaller); at the tools' `GE_TICKHZ=60` the render thread
is off (auto), so every frame is drawn, and a mission frame takes 1.7 to
2.3 s, the same with four missions at once. One mission's 1,800 frames is
about an hour, so the 20-mission smoke at `--jobs 4` would be 5 to 6
hours, far past decision 1's estimate, which rested on a title frame. With
the render thread on (`GE_RENDERTHREAD=1`) the game keeps time and draws
what it can: Dam's 4,200 frames drew 34 pictures in 82 s and passed. The
owner chose the render thread on (decision 1, amended): in the simulator
`audit_buffers.py` gives a mission with video `GE_RENDERTHREAD=1`
(`SIMULATOR_VIDEO_VARIABLES`), and the task check's smoke runs 10,000
frames: at 6,000 Frigate drew 23 pictures, the others 37 to 76. Step 3
as done: 20 `PASS` in 14 min 34 s, each log with `ge: video: window + GL
context up`, 34 (Frigate) to 142 pictures; Frigate's margin over the 30
is small, so a slower Mac may need more frames.

### Task 6: The same simulation, picture digests and sound as aarch64 Linux

**Files:**
- Main: `scripts/port/lp64_equiv_expected.txt` (its header only),
  `fork_changes/FORK-123.md`

- [x] **Step 1:** Build `build/tvos/cmp-video`
  (`-DGE_VIDEO=ON -DGE_COMPARE=ON` with the toolchain file) and run the 38
  cases twice through the helper: `tvos_sim.py run -- python3
  scripts/port/lp64_equiv.py run --video --rom "$ROM" --set
  demos,solo,mp,menus,reload --repeat 2 --output
  build/tvos/equiv/RUN/tvos build/tvos/cmp-video/IronSights` (no
  `--draw`: the digest without drawing). Beside it, `build/lp64/cmp-a64-video`
  in the aarch64 container at the commit of `main` the branch last
  merged. Expected, both: `OK: 38 of 38 cases ran`, `OK: 38 of 38 cases
  agree with themselves`.
- [x] **Step 2:** `lp64_equiv.py compare --streams sim`, then `gfx`, then
  `snd`, `--expect scripts/port/lp64_equiv_expected.txt`, a64 against
  tvOS. Expected: `38 identical`, `38 identical`, `24 identical`. A
  difference is traced to its cause before any line is written; the
  header says `a64:tvos` has no `gfx` or `snd` line either.
  *As done (2026-12-08):* 38, 38 and 24 identical, after three causes
  of a run differing from itself were fixed: the comparison build on
  tvOS reports the window size asked for (`gfx_sdl2.cpp`), a simulator
  child sees no controller (`tvos_sim.py` `SDL_JOYSTICK_MFI=0`), and on
  macOS each case gets a clone of the executable, not a hard link
  (`run_copies.py`), since macOS's realpath of a hard link let two cases
  share a root folder. FORK-123 has the traces.
- [x] **Step 3:** The drawn pixels by eye, as decision 1 says:
  `--draw --shots 600` on both, `lp64_equiv_pictures.py shots A64 TVOS`,
  each tvOS screenshot read beside Linux's. Differences of the ES path,
  filtering or edges are recorded with their size; a wrong picture stops
  the task.
  *As done (2026-12-08):* a wrong picture: in the simulator large
  polygons near the camera draw as one flat colour (the fog's or the
  sky's) or not at all, in Surface, Surface 2, Streets, the walk, Bunker
  2, Silo, Depot, Train and Temple's four views at picture 1200; the rest of each
  picture matches Linux's. `highp` in both shader stages did not mend
  it, and two hours' diagnosis left it unexplained. The owner chose to
  record it and go on (2026-12-08); a real Apple TV is read in TV-004.
  FORK-123 has the pictures in words and what was tried.
- [x] **Step 4:** The hands by eye: `lp64_equiv_pictures.py gallery`
  through the helper on `build/tvos/cmp-video`; twelve captures (both
  hands, three weapons, two wardrobes) read beside `review/hand-gallery`.
  Nothing is written to that folder.
  *As done (2026-12-08):* `OK: 216 captures`, 108 of 108 poses repeated
  between samples; the twelve match the gallery by eye.
- [x] **Step 5:** The sanitizers with a window: `build/tvos/sanitize-video`
  (`-DGE_VIDEO=ON -DGE_SANITIZE=ON`), the 120-frame spawned run and Dam's
  1,800 frames with no report. The task check; FORK-123; commit; push.
  *As done (2026-12-08):* no report in either; Dam ran 1,800 frames and
  then 10,000 (24 pictures drawn, render thread on, 1920 x 1080), since
  at 1,800 the render thread drew 9.

### Task 7: The app, its icons, and a run by hand

**Files:**
- Main: `scripts/port/tvos_build.py` (`app` and `run`),
  `scripts/port/make_brand_art.py` (tvOS outputs per decision 2: the
  icon's layers at 400 x 240 and 1280 x 768, the Top Shelf image at 1920 x
  720 and 2320 x 720, and the `.xcassets` folder's JSON, under
  `port/tvos/Assets.xcassets/`), `scripts/port/brand-art.sha256`, the
  generated files, `scripts/port/test_tvos_build.py`,
  `fork_changes/FORK-123.md`

**Interfaces:**
- Consumes: Tasks 1 to 4.
- Produces: `tvos_build.py app --sdk SDK [--bundle-id ID] [--output
  build/tvos/app]` writing `IronSights.app` (the executable, the default
  files the build writes beside it, `Assets.car` and the asset catalog's
  `Info.plist` keys from `xcrun actool`, signed ad hoc for the
  simulator); `tvos_build.py run --rom ROM [--seconds N]`: boots the
  simulator if shut down, installs the app, launches it with
  `SIMCTL_CHILD_GE_ROM` and a `GE_DATA_ROOT` of `build/tvos/run/root`,
  keeps its console in `build/tvos/run/console.log`, writes the
  simulator's screenshot to `build/tvos/run/shot.png` after N seconds
  (default 60), terminates, uninstalls and shuts the simulator down if it
  booted it.

- [x] **Step 1:** `test_tvos_build.py`'s cases, failing first: `app`
  refuses a ROM-sized file or the ROM's hash in the bundle, refuses the
  device SDK until TV-004, and lists the bundle's files; `run` (with
  `FakeSimulator` and a fake `simctl`) installs, launches, terminates and
  uninstalls in that order, uninstalling after a failure too.
- [x] **Step 2:** `make_brand_art.py`'s tvOS outputs; `test_steam_art.py`
  passes with the new sums.
  *As done (2026-12-08):* drawn by `tvos_brand_art.py` (the generator
  calls it), with 2x copies of the Home icon and the Top Shelf images;
  Pillow 12.0.0 and the title font downloaded with the owner's leave.
- [x] **Step 3:** `tvos_build.py app` then `run`: the simulator's own
  screenshot shows the title screen (not the blur), the icon is on the
  simulator's Home screen while installed, and afterwards
  `xcrun simctl listapps` has no Iron Sights. The task check; FORK-123;
  commit; push.
  *As done (2026-12-08):* at 90 s (the default; at 60 s the title stage
  was between screens) the title stage's Rareware logo, drawn at 3840 x
  2160; the icon beside Settings; no `iron-sights` after a fresh boot,
  once `run` waited 30 s after the uninstall, as FORK-123 records.

### Task 8: CI keeps the tvOS video trees linking

**Files:**
- Branch: `.github/workflows/windows-release.yml` (the macOS job's tvOS
  step builds SDL2 for both SDKs with `tvos_build.py sdl`, cached by its
  recorded hash, and the two video trees after the headless ones;
  timeout raised to the measured time plus half), `fork_changes/FORK-123.md`
  on `main`

- [x] **Step 1:** The step, on the branch (the video trees need it).
- [x] **Step 2:** The branch's CI run, watched by its ID with a deadline:
  the step passes. If it cannot run on a branch push, it is checked on
  the laptop's landing run instead, and FORK-123 says so.
  *As done (2026-12-09):* a branch push does not start the workflow
  (`push: branches: [main]`), so it was dispatched on the branch: run
  48238648617, the step in 3 min 12 s without a cache. The timeout is 20
  minutes, not the measured time plus half: the other build steps' 20,
  since a cold runner varies more than this step does.

### Task 9: The hand-over to the laptop

**Files:**
- Main: `scripts/port/apple_tv_plan.md` (TV-002's row), this file
  (status), `fork_changes/FORK-123.md`

- [x] **Step 1:** The full task check from clean `W/build/tvos/` trees at
  the branch's tip; the macOS disassembly check for every shared file the
  branch changed; `compare_win32.py` identical.
  *As done (2026-12-09):* every step passed; FORK-123 has the figures.
- [x] **Step 2:** The laptop's list in this file: fetch `tvos/strict`,
  regenerate the gallery (expected unchanged: every strict edit is
  tvOS-only), review it, run `hand_gallery.py verify`, merge into `main`
  and push. The status row says "Ready for the laptop".
  *As done (2026-12-09):* the list follows.

**The laptop's list.** `tvos/strict`'s tip has this hand-over merged in
from `main`; CI's run 48238648617 on it (at d8d80a6) passed every job
but the gallery's freshness check.

1. `git fetch origin` and check out `tvos/strict` in its own worktree.
2. `python scripts/port/hand_gallery.py generate`, with that worktree's
   own executable (`worktree_build.py`). Expected: no image cell changes,
   only the source fingerprint, since each strict-tier edit compiles only
   for tvOS:
   - `port/fast3d/gfx_opengl.cpp`: highp in both shaders, edge clamp for
     border clamp, the loader read as ES 3.0 and the screen's framebuffer,
     under `defined(__APPLE__) && TARGET_OS_TV`;
   - `port/fast3d/gfx_gl_screen.inl` (new): the screen's framebuffer,
     included only under that guard;
   - `port/fast3d/gfx_sdl2.cpp`: the ES 3.0 context, no system
     fullscreen, the comparison build's size and the screenshot read as
     RGBA, under `TARGET_OS_TV`;
   - `port/fast3d/posix_dialog.cpp`, `port/fast3d/save_transfer.cpp`,
     `port/fast3d/weapon_worker.cpp`: no dialog, file picker or worker
     process on tvOS, under `defined(__APPLE__) && TARGET_OS_TV` (the
     macOS branch of `save_transfer.cpp` is now `!TARGET_OS_TV`, and its
     disassembly is unchanged).
3. Review the gallery, run `python scripts/port/hand_gallery.py verify`,
   and commit the gallery on the branch.
4. Merge `tvos/strict` into `main` (a fast-forward if `main` has not
   moved), run the hooks' checks, and push. CI's landing run then saves
   the tvOS SDL2 cache for the first time.
5. Tell the Mac session the landing commit, for step 3.

*As done (2026-12-09):* `main` merged into the branch, the gallery
regenerated with no image changed (only its two input fingerprints) and
verified, committed on the branch and fast-forwarded onto `main`. The
landing commit is "TV-002 Task 9: the laptop's gallery, tvos/strict lands
on main (FORK-123)"; FORK-123 has the run.
- [x] **Step 3 (after the landing):** A Mac session rebuilds the tvOS and
  macOS trees from `main` and reruns task check steps 2 to 4 there; the
  status row says Done, with the hand-over line for TV-003.
  *As done (2026-12-09):* at 7ec301b, steps 1 to 4, with the four tvOS
  trees from clean; the disassembly compared `main` with 9016d9a, its
  commit before the landing. Every step passed.

## What this plan does not do

- Copy the ROM into an app, or keep saves and settings where tvOS cannot
  clear them (TV-003).
- Map the Siri Remote and controllers on every screen, give the Menu
  button its meaning, or pause in the background (TV-003).
- Render weapon icons in process, show dialogs in the game, or download
  anything on tvOS (TV-003).
- Sign for or install on an Apple TV, or measure its GPU and frame time
  (TV-004). The device tree only links here.
- Write the builder's guide, or run the simulator in CI (TV-005).
- Change the macOS, Linux, Windows or browser builds in any way.

## Decisions for the owner

Accepted by the owner on 2026-12-08: all three as recommended.

1. **What the tools draw in the simulator.** The simulator renders in
   software: a frame of the title took about 550 ms at 3840 x 2160.
   *Recommended:* the 38 comparison cases' picture digests without
   drawing (the runner's default, fast), the video mission smoke and the
   comparison's screenshots drawn at the smallest drawable Task 5 finds
   (1920 x 1080 expected), with `--timeout-scale` as measured, and the
   play sets with video left to the device in TV-004 (they ran headless
   in TV-001). *Alternative:* every play set drawn in the simulator too,
   which at a few pictures a second would take hours.
   *Amended by the owner on 2026-12-08, after Task 5's measurement:* a
   mission frame takes about 2 s at 1920 x 1080, so the smoke drawn in
   full (render thread off, 1,800 frames) would take 5 to 6 hours. In the
   simulator the video mission smoke runs with the render thread on
   (`audit_buffers.SIMULATOR_VIDEO_VARIABLES`) and 10,000 frames: the
   game keeps time and draws what it can, at least 30 pictures a mission
   (Frigate, the heaviest, drew 23 in 6,000), in about 15 minutes for the
   20.
2. **The Home screen icon.** tvOS shows an app's icon as a layered image
   that moves with the remote (two to five layers) and a Top Shelf image
   above the row, both compiled by `actool` into the app.
   *Recommended:* a layered icon from the generator's existing parts (the
   background gradient, the sight, its glow), and a Top Shelf image of
   the same design with the title, as the Steam banner has.
   *Alternative:* one flat layer, which tvOS still shows, without
   movement.
3. **The bundle identifier.** *Recommended:* `io.github.prizz.iron-sights`,
   the macOS app's (the platforms are separate, and TV-004 registers it
   with the owner's team), with `--bundle-id` and `GE_TVOS_BUNDLE_ID` for
   another builder, who must use their own. *Alternative:*
   `io.github.prizz.iron-sights.tv`, kept apart from the Mac's.
