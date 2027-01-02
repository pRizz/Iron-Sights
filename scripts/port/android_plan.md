# Android build plan

**Status: accepted on 2027-01-01.** The owner made three choices before
the draft (an APK on GitHub Releases; phones and tablets, checked in the
emulator until a device is named; on-screen touch controls in the first
playable version) and then accepted the [decisions](#decisions-for-the-owner)
as recommended but for two: the touch controls are drawn by the game, not
by the browser's page in a WebView (decision 4), and crash reporting is on
(decision 10). Nothing is built: the repository has no Android code. The
[milestone status](#milestone-status) table records what is built and
verified.

Iron Sights has no Android build. A phone or tablet can open the browser
build, where physical Android performance and compatibility are recorded
as experimental (`README.md`, [web_compatibility.md](web_compatibility.md)).
This plan makes the 64-bit game a native Android app, built from this
repository and downloaded as an APK from the project's releases. It stands
on the [64-bit port](native_64bit_plan.md) (done on 2026-11-26), whose
first verified target is aarch64 Linux, and on the
[Apple TV build](apple_tv_plan.md) (done on 2026-12-11), which already runs
the game on OpenGL ES 3 with SDL, with no second process and no desktop.

It was drafted under `AGENTS.md` (the fork inventory, render performance,
load before play, input idioms, Iron Sights settings, direct-to-main
delivery), [the 64-bit rules](native_64bit_rules.md), and the recorded
decisions of the 64-bit, macOS and Apple TV plans and of the upstream 1.1.0
merge (SDL3 on every build, FORK-148).

## Why

- A phone is the device most players already own, and the browser build on
  one is 32-bit WebAssembly under a browser's limits on speed, storage and
  sound.
- Android's native code is aarch64 Linux with another C library. The
  64-bit port's converters, pools and checks apply as they are.

## Goals

1. Iron Sights runs on an arm64 Android phone or tablet, built by the
   NDK's clang from this repository: picture through OpenGL ES 3, sound,
   on-screen touch controls and a game controller.
2. It is the same game as the 64-bit Linux build: its simulation matches
   aarch64 Linux's tick for tick, or each difference is traced and
   recorded.
3. A player downloads one APK from the project's releases, installs it,
   and picks their own ROM file once. The APK holds no ROM.
4. Every screen works by touch alone and with a controller alone
   (`AGENTS.md`, "Input idioms").
5. Campaign saves and settings survive an update of the app.
6. Every other build is unchanged in behaviour.

## Non-goals

- Google Play, or any other store (decision 1).
- Android TV and Google TV boxes, Chromebooks and Android on a desktop.
  The app may start there; nothing is promised or checked.
- 32-bit ARM phones. The native game is 64-bit only on every platform but
  32-bit Windows and Linux.
- A Vulkan renderer. Upstream's `GE_GPU` stays switched off (`AGENTS.md`);
  it is a plan of its own if the owner wants it.
- HDR Output, suspend points (no 64-bit build has them), Pose Lab, Rumble
  Lab and the sampling profiler.
- The in-game updater. An update is a new APK from the releases page; the
  What's New notice (FORK-117) works as everywhere.
- RetroAchievements on Android in this plan. A release tree gets the client
  only with the owner's say (`AGENTS.md`); it can follow once the app ships.

## Anti-goals

These would make the project a failure even if the game runs:

- A ROM, or anything made from one, in Git, in a CI artifact, in the APK or
  in any build the project publishes.
- An Android change that alters another build's behaviour, maths, pools or
  timing without the owner's say.
- A screen that touch alone, or a controller alone, cannot leave.
- Saves lost when the app is updated.
- A signing key in the repository, in a log or in an artifact.
- The game reading the player's files beyond the one ROM file they pick.

## Constraints

- **The ROM** is the player's own. CI has no ROM.
- **Android is Linux to the compiler** (`__linux__` is defined), so every
  Linux branch in the sources compiles for Android whether or not it can
  work there. Each is read for which it means, as every `if(APPLE)` was
  for tvOS.
- **An app is a shared library.** Android starts Java; SDL's activity
  loads the game as `libmain.so` and calls `SDL_main`. There is no
  executable, no working directory of the player's, and no second copy of
  the game to start.
- **Storage.** An app reads and writes its own private folders only. A
  file elsewhere is reached through the system's file picker, which gives
  a `content://` address, not a path.
- **The app can be stopped at any time** it is not on screen, and its GL
  context can be lost when it leaves the foreground.
- **Signing.** An update installs only over an app signed with the same
  key. Losing the release key means every player uninstalls and loses
  their saves.
- **Recorded decisions stand:** widen pointers; write our own; no suspend
  points at 64 bits; a shipping build's maths does not change without the
  owner's say; SDL3 for every build; upstream's Vulkan renderer off.
- **The 64-bit rules** bind every C, C++ and build edit.

## What was measured

On 2027-01-01, `main` at 368da399, on the owner's Windows laptop. The
Android NDK r30 (30.0.16248370, clang 21.0.0; the Windows zip, 727,980,788
bytes, its SHA-1 `9bf167a1985fa7d4a036186b78f702eab9179408` as Google's
download page gives it) was unpacked outside the repository, with CMake
3.31.5, the NDK's own toolchain file and its `make`. No Android SDK, no
Gradle, no emulator and no device: **nothing was run.** The sources were
edited in scratch and restored; the repository is unchanged.

1. **SDL 3.4.18 builds for Android.** The pinned source archive
   (`linux_build.py`'s `SDL_SHA256`, matched), configured for `arm64-v8a`
   at API 26 as a shared library, built in 2 min 8 s with one warning. Its
   configuration has the `android` video driver, OpenGL ES (desktop OpenGL
   off), Vulkan, the AAudio and OpenSL ES audio drivers, the Android,
   HIDAPI and virtual joystick drivers, haptics, sensors and the file
   dialog.
2. **The headless game nearly compiles.** `-DGE_POINTER_BITS=64
   -DGE_HEADLESS=ON` for `arm64-v8a` at API 26 configures with no edit.
   All but six files compile, with 12 warnings. The six fail for four
   causes:
   - `#pragma weak a = b` after an `extern` declaration of `a`, which
     clang refuses on ELF: `src/game/lv.c:239` to `247` and
     `src/game/spectrum.c:53`. The browser and Mach-O builds already take
     a macro there.
   - glibc's `__errno_location` in `port/src/romdata_internal.h:50`;
     Android's C library has `__errno`.
   - Android's fortified `unistd.h` wants `SSIZE_MAX`, which the
     repository's own `include/limits.h`, first on the include path, does
     not give it: `port/src/main.c` and `port/src/crash_handlers.c`.
   - Android's `inttypes.h` wants `wchar_t` before anything has declared
     it: `port/src/romconv_bg_oracle.c:25`.

   With those mended in scratch (seven added lines and
   `-U_FORTIFY_SOURCE`) every file compiles, and the link misses three
   symbols: `backtrace` (`port/src/profsample.c`, the sampling profiler;
   Android has it from API 33), `bcopy` (`port/src/game_viewlayout.c:241`)
   and `bzero` (`src/game/zlib.c:144`), which Android's `strings.h` gives
   as macros, not functions.
3. **The game with its picture nearly compiles.** `-DGE_VIDEO=ON` against
   that SDL, with the scratch fixes above in place: every C file
   compiles, and eight C++ files of `port/fast3d` fail for one cause.
   `include/math.h:1` defers to the C++ library's own
   `math.h` only under `__APPLE__`, and the NDK's C++ library is the same
   one (libc++). With Android added to that guard every file compiles.
   CMake's link line is Linux's (`-lGL -lpthread`; Android has neither
   library). Linked by hand as a shared library against `libSDL3.so`, it
   misses the three symbols above and two more,
   `portXwaylandPointerFocusGained` and `portXwaylandPointerReleased`
   (`port/src/input_kbm.c:1446`, `port/src/input_mouse.c:93`), whose file
   only a Linux tree builds.
4. **What compiles but cannot work,** from reading the Linux branches:
   the downloads load `libcurl.so.4` with `dlopen`
   (`port/fast3d/enhanced_fonts_http.cpp:214`; Android has no libcurl);
   the dialogs start `zenity` or `kdialog` (`port/fast3d/posix_dialog.cpp`);
   the weapon icon worker starts the game a second time
   (`port/fast3d/weapon_worker.cpp:277`); save backup and restore, the
   ROM setup window, crash reporting (`port/crash/reporting_posix.c`) and
   the updater's start (`port/src/port_update_startup.c`) assume a desktop;
   and the game's root is the folder beside its executable
   (`port/src/main.c`). The tvOS build answered each of these once.
5. **The browser's touch controls** are about 1,900 lines of SolidJS and
   490 of CSS in `web/src/touch*` with their tests, drawn as a page over
   the canvas. They reach the game through 20 exported C functions
   (`portWebTouch*`, `portWebText*`, `portWebFileMenuMetric`; in
   `port/web/touch.c`, 437 lines, and `port/web/lifecycle.c`) and through
   the canvas element: its rectangle, and a synthetic pointer move that
   places the menu cursor. `port/web/touch.c` includes `emscripten.h` and
   is built only for the browser. The native game reads no finger event
   today.

Not measured: anything running (the emulator or a phone: the ES context,
the GPU, frame time, sound, controllers, leaving and returning to the
app); the x86_64 build; Gradle and an APK; SDL's finger events and what
drawing the controls costs a frame; SDL's file dialog on Android and
reading a ROM through a `content://` address; a Sentry SDK on Android
(whether it builds, catches a native crash and sends it); whether the
laptop's emulator has hardware acceleration beside Docker.

## Approaches

### The route

| Approach | Cost | Verdict |
|---|---|---|
| A native app from the 64-bit port | The fixes measured above, an Android shell, touch, player data, a release. The game runs as native arm64 code with the port's own storage and sound. | **Recommended.** |
| The browser build in a WebView, as an app | Little new code, and the touch controls as they are. It stays 32-bit WebAssembly with the browser build's speed and its limits, now inside a second copy of them. | Rejected: it is the browser build with an icon. |
| The browser build, installed from the browser | Exists today. | Stays as it is. |

### Graphics

| Approach | Cost | Verdict |
|---|---|---|
| OpenGL ES 3.0 through SDL's EGL context | No new renderer code: the ES path the browser and tvOS use (`gl_es` in `port/fast3d/gfx_opengl.cpp`). Phone GPUs not measured. | **Recommended** (decision 5). |
| Vulkan through upstream's `GE_GPU` | A renderer the fork keeps switched off, unmeasured on every fork build. | Rejected for this plan. |

### Touch controls

| Approach | Cost | Verdict |
|---|---|---|
| Drawn by the game | Sticks, buttons, layouts, hints and HUD clearance drawn through the HUD's own path from SDL's finger events, with the browser's controls as the reference for layout and behaviour. `port/web/touch.c`, which already decides what each screen needs and feeds touch in as its own input source, becomes shared code. No WebView, one UI, one thread. The browser's page and the game's drawing are then kept alike by hand. | **Chosen** (decision 4; the owner, 2027-01-01). |
| The browser's overlay in a transparent WebView over the game | One source for both builds. Unmeasured: latency through a bridge, compositing a transparent view over GL, the threads; a second UI stack in the app. | Rejected by the owner (2027-01-01), who had first proposed it. |
| Controller only | Nothing to build; a phone without a controller cannot play. | Rejected (the owner, 2027-01-01). |

### The app's shell

| Approach | Cost | Verdict |
|---|---|---|
| SDL's own Java activity, built by Gradle | SDL ships the activity and a Gradle project; `android_build.py` pins the Gradle wrapper, the Android plugin, the NDK and SDL's Java by hash and drives them. Needs the Android SDK and its licence on the builder's machine. | **Recommended.** |
| A hand-made APK (`aapt2`, `d8`, `apksigner`) | No Gradle; every step of the packaging written and kept by us as the platform changes. | Rejected unless Gradle proves a burden. |

### The ROM

| Approach | Cost | Verdict |
|---|---|---|
| Picked once with the system's file picker, copied into the app's private storage | No storage permission. The game reads its own copy by path, as every build does. About 12 MB kept twice on the device. | **Recommended** (decision 8). |
| Read in place through the picker's address | No copy; every read goes through Android's content layer, and the grant can be withdrawn. | Rejected. |
| A shared folder the game scans | Needs the all-files permission. | Rejected (anti-goal). |

### Downloads

| Approach | Cost | Verdict |
|---|---|---|
| Android's own HTTPS (`HttpsURLConnection`) behind the existing interface | A transport beside tvOS's `port_tvos_http.m`, called through JNI; the system's certificates. | **Recommended.** |
| libcurl and a TLS library built into the app | Two more pinned libraries to build, ship and patch. | Rejected. |

### Crash reporting

| Approach | Cost | Verdict |
|---|---|---|
| On, through a Sentry SDK for Android | The same project, DSN and opt-out setting as Windows, Linux and macOS. Those builds load sentry-native with a helper process, which an Android app cannot start, and send through libcurl, which Android lacks: Android needs sentry-native's in-process backend with a transport of ours, or Sentry's Android SDK, which carries sentry-native and sends by itself. Unmeasured; AND-002 measures both and picks. Symbols go up from CI as the other builds' do. | **Chosen** (decision 10; the owner, 2027-01-01). |
| Off on Android, the setting hidden | Nothing reports. | Rejected by the owner (2027-01-01). Stays the answer only if AND-002 measures that neither SDK can report, and then with the owner's say. |

## Design

### Build

`GE_ANDROID`, set where CMake's system name is Android, beside `GE_TVOS`.
The game's target becomes a shared library there, linked with SDL, the
system's log library and nothing of Linux's desktop. The measured fixes
land first and leave every other build's objects unchanged.
`scripts/port/android_build.py`, beside `tvos_build.py`, builds the pinned
SDL 3.4.18 and the game for `arm64-v8a` or `x86_64`, then the app from
`android/` (the manifest, a small activity over SDL's, the icons). Icons come
from `make_brand_art.py` (`AGENTS.md`: a new
place that shows an icon is a generator output). The NDK is pinned to
r30, the oldest Android per decision 6.

### The app's life

Landscape, full screen, with the system bars hidden and the display
cutout left clear of the HUD. Leaving the foreground pauses the game and
its sound, as the tvOS build does (`port/src/port_tvos_life.c` is the
model), and returning opens the watch during a mission. SDL keeps the GL
context across a pause where Android allows; losing it is treated as the
stage load's work done again, never a stall in play. The Back gesture is
the menus' back, and leaves the app only from the title screen.

### Picture

The context list asks for ES 3.0 first, as on tvOS. The default
resolution is decided by the frame time on a phone (AND-005), as 1080 was
on the Apple TV.

### Input

SDL delivers Bluetooth and USB controllers, so the gamepad paths carry
over. Touch is drawn by the game per decision 4. SDL's finger events go
to a touch module of the port's own, which draws the sticks and buttons
through the HUD's path and keeps them clear of the HUD
(`gfx_hud_touch_corner` and `gfx_hud_touch_ammo_box` exist for the
browser already). `port/web/touch.c` moves to shared code with its
Emscripten marks behind a macro: it decides which controls a screen needs
(a mission, the watch, a menu, a value being edited, a bind capture, text)
and stays "a separate input source; it never synthesizes keyboard
bindings". In menus a tap places the cursor and presses A, as in the
browser. Text is typed with Android's own keyboard through SDL's text
input. The browser's controls (`web/src/touch*`, `touch.css`) are the
reference for the layouts, the gestures and the hints; AND-003's plan
lists each and how the two are kept alike.

The three settings the menus show in the browser only
(`touch_controls_opacity`, `touch_hide_with_controller`,
`touch_double_tap_fire`) become Android's too, where they are, with their
keys unchanged. What the browser's page keeps in the browser's own
storage (touch on or off, the layout) becomes a setting in AND-003's
plan. Prompts name the control the player holds. A keyboard or mouse
attached to the device may work through SDL; nothing is promised.

The controls are a fixed number of triangles through an existing path, so
their inventory entry gives the triangles and draw calls they add
(`AGENTS.md`, "Render performance"), and they are made while loading, not
on first touch.

### Player data

The root is the app's private files folder. The first start without a
ROM shows the ROM screen with one action, which opens the system's file
picker; the chosen file is checked as every build checks it and copied to
the root. Saves and settings live in the root and survive updates; an
uninstall removes them, which the guide says. Save backup and restore use
the same picker. The weapon icon cache, HD textures and the Enhanced font
pack live in the app's cache folder, since each can be rebuilt or
downloaded again.

### What needs a second process, a desktop or libcurl

- The weapon icons are made in the game's own process during the stage
  load, as on tvOS and in the browser.
- The dialogs become the system's alert through SDL's message box.
- The downloads use Android's HTTPS per the table above.
- Crash reporting is on per decision 10, through the SDK AND-002 picks,
  with the Crash Reporting row and its consent as on the other builds.
- The updater, the ROM setup window and rows a phone cannot honour
  (Display Mode, Exit Game and their like) are compiled out behind
  `GE_ANDROID`, each named in the inventory.

### Signing and the release

A local build is signed with the SDK's debug key. The release APK is
signed in CI on `main` with the owner's key, held as repository secrets
(decision 9), never on a pull request. The job builds without a ROM,
`rom_leak.py` scans the APK before the upload, and the APK joins the
release's files with its checksum. The README and the release notes gain
an Android download, and `WHATS_NEW.md` a line, when the first APK ships.

## Verification

1. **The simulation.** The headless game built for Android and run in an
   emulator through `adb shell`: the 600-frame boot, the 20 missions, and
   the 38 simulation streams identical to the Linux build's of the same
   architecture (arm64 on the Mac's emulator against aarch64 Linux;
   x86_64 on the laptop's against x86_64 Linux).
2. **The picture.** The app in the emulator draws the title screen, the
   menus and a mission through ES 3.0; the video smoke passes.
3. **Input.** Every screen reached and left by touch alone and with a
   controller alone; the browser's touch fixture and audits still pass.
4. **Player data.** A ROM picked, a save made, the app updated in place,
   the save still there; the app stopped in the background and reopened.
5. **On a phone.** The owner's device: frame time, sound, a controller,
   heat over a long mission, and the owner's own session.
6. **No ROM leaks.** The packager refuses a ROM in an APK; `rom_leak.py`
   scans the APK in CI.
7. **Other builds unchanged.** `compare_win32.py` over each milestone's
   commits, the 64-bit gate, the macOS and tvOS checks, CI.

## Milestones

Each milestone gets its own detailed plan before it starts, accepted by
the owner, as TV-001 to TV-005 did.

1. **AND-001 Headless on Android.** The measured compile and link fixes,
   `GE_ANDROID`, the headless trees for `arm64-v8a` and `x86_64`, and the
   harnesses run through `adb shell` in an emulator. Done when
   verification 1 holds on `main` and CI builds both trees.
2. **AND-002 The app in the emulator.** `android_build.py`, SDL's
   activity, the Gradle project, the ES context, sound, the app's life
   and a controller, as a debug APK; and crash reporting measured (a
   forced native crash caught and sent from the emulator) with the SDK
   picked. Done when verification 2 holds.
3. **AND-003 Touch.** The shared `touch.c`, the touch module and its
   drawing, the settings, and every screen by touch, with a harness that
   plays finger events. Done when verification 3 holds.
4. **AND-004 Player data and what Android lacks.** The ROM picker, the
   root, saves through an update, the downloads, the icon stage, the
   dialogs and the hidden rows. Done when verification 4 holds. **This is
   the first playable version** the owner asked for: touch included.
5. **AND-005 On a phone.** The device measurements, the default
   resolution, the fixes they call for, and the owner's list. Done when
   verification 5 holds.
6. **AND-006 The release.** The signing key, CI's job and its ROM scan,
   the package check, the README's and the release notes' download, the
   What's New line and the guide, `android.md`. Done when verification 6
   and 7 hold and a second checkout builds from the guide alone.

## Decisions for the owner

**Made by the owner on 2027-01-01, before the draft:**

1. **Who gets it.** *Chosen:* an APK on GitHub Releases, as the Windows
   and Linux downloads are: signed, with no ROM, installed by the player.
   *Alternatives:* self-build only, as the Apple TV build; Google Play as
   well.
2. **Which devices.** *Chosen:* phones and tablets, checked in the
   emulator until a device is named. *Alternatives:* gaming handhelds;
   Android TV boxes.
3. **The first playable version's input.** *Chosen:* on-screen touch
   controls from the start, with a controller. *Alternatives:* a
   controller first and touch in a later milestone; a controller only.

**Accepted by the owner on 2027-01-01,** as recommended but for 4 and 10.
The alternatives stay below for the record; reopening one needs the
owner's say.

4. **How touch is drawn.** *Chosen:* by the game, with the browser's
   controls as the reference. *Alternative, recommended in the draft and
   declined:* the browser's overlay in a transparent WebView over the
   game, which the owner had first proposed.
5. **Graphics.** *Recommended:* OpenGL ES 3.0 as it is. *Alternative:*
   none in this plan.
6. **The oldest Android.** *Recommended:* Android 8.0 (API 26), the level
   the measurements compiled at, which has AAudio; the plan claims only
   what a check runs on. *Alternative:* Android 5.0 (API 21), SDL's own
   floor, unmeasured.
7. **Which processors.** *Recommended:* the release APK holds `arm64-v8a`
   only; `x86_64` is built for the laptop's emulator and CI.
   *Alternative:* both in the APK, for Chromebooks and x86 tablets, at
   about twice the size.
8. **The ROM.** *Recommended:* picked once with the system's file picker
   and copied into the app's private storage. *Alternative:* read in
   place.
9. **The release key.** *Recommended:* the owner makes one signing key,
   keeps its backup, and gives CI the key and its passwords as repository
   secrets. *Alternative:* no signed release; builders sign their own.
10. **Crash reporting.** *Chosen:* on, as on Windows, Linux and macOS,
    through the Sentry SDK AND-002 measures and picks. *Alternative,
    recommended in the draft and declined:* off on Android for this plan.
11. **The app's identifier.** *Recommended:* `io.github.prizz.ironsights`
    (the Apple TV app's, without the hyphen Android refuses). It cannot
    change after the first release without players reinstalling.
12. **Android's backup of saves.** *Recommended:* off: saves stay on the
    device, and Backup and Restore move them by hand. *Alternative:*
    Android's automatic backup to the player's Google account.

## Left to the builder

- How each compile cause is kept to Android.
- The touch module's files, how it draws through the HUD's path, and the
  harness that plays finger events.
- Which Sentry SDK reports, after AND-002's measurement.
- The harness runner over `adb`, modelled on `tvos_sim.py`.
- Gradle's and the Android plugin's pinned versions.

## Needed from the owner

- **Before AND-001's runs:** the Android SDK's command-line tools, a
  platform, the emulator and a system image on the laptop (several
  gigabytes), whose licence the owner accepts (`sdkmanager --licenses`);
  the same on the Mac for the arm64 emulator.
- **Before AND-005:** an Android phone or tablet, its model and Android
  version, with USB debugging on.
- **Before AND-006:** the release key (decision 9).

## Milestone status

Update this table before handing off. Record evidence in the notes; do
not mark a milestone done without it.

| Milestone | Status | Notes |
|---|---|---|
| Plan | Accepted (2027-01-01) | Decisions 1 to 3 made before the draft; 4 to 12 accepted as recommended but for 4 (touch drawn by the game, not the browser's page in a WebView) and 10 (crash reporting on). Measured at `main` 368da399 with NDK r30 and no SDK, emulator or device: SDL 3.4.18 builds for Android; the headless and video trees compile but for 14 files with five causes, and link but for five symbols; nothing was run (FORK-151). |
| AND-001 | Planned, not started | [Its detailed plan](android_and_001.md), drafted on 2027-01-01 at `main` dca5f4d9 and not yet accepted: nine tasks and three decisions (which emulators, how the harnesses reach one, CI). Measured in scratch: with the four compile causes mended and the three symbols given, the headless game builds and links for `arm64-v8a` and `x86_64` (462 C files, 12 warnings, about 19 s each), each a position-independent executable with 16 KB segments. Its runs wait for an emulator: the Android SDK, whose licence is the owner's to accept (FORK-151). |
| AND-002 | Not started | |
| AND-003 | Not started | |
| AND-004 | Not started | |
| AND-005 | Not started | |
| AND-006 | Not started | |
