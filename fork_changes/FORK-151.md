# FORK-151 — Android build

**Status:** planned, not started. [The Android plan](../scripts/port/android_plan.md)
was accepted by the owner on 2027-01-01. Before the draft the owner chose
who gets the build (an APK on GitHub Releases), which devices (phones and
tablets, checked in the emulator until a device is named) and that
on-screen touch controls are in the first playable version. The draft's
decisions 4 to 12 were accepted as recommended but for two: the touch
controls are drawn by the game, where the draft recommended the browser's
page in a WebView, and crash reporting is on, where the draft recommended
off. The repository has no Android code, and players get nothing.

AND-001, headless on Android, has its detailed plan,
[android_and_001.md](../scripts/port/android_and_001.md), drafted the same
day and not yet accepted: nine tasks and three decisions (which emulators
check it, how the harnesses reach one, and CI). For it, in scratch at
`main` dca5f4d9: with the four compile causes mended and a scratch object
giving the three symbols, the headless game builds and links for
`arm64-v8a` and for `x86_64`, 462 C files, 12 warnings and about 19 s
each, each a position-independent executable with 16 KB segments. Its runs
wait for an Android emulator, which needs the Android SDK and the owner's
acceptance of its licence.

**Inherited behaviour:** upstream has no Android build. The fork's browser
build opens on an Android phone, where physical performance and
compatibility are recorded as experimental
([web_compatibility.md](../scripts/port/web_compatibility.md)).

**Now:** a plan and a repository rule. The plan makes the 64-bit game
([FORK-089](FORK-089.md)) a native Android app: OpenGL ES 3.0 through SDL3,
the ES path the browser and the Apple TV build ([FORK-123](FORK-123.md))
use; touch controls drawn by the game from SDL's finger events, with the
browser's controls as the reference and `port/web/touch.c` made shared
code; the player's ROM picked once with the system's file picker and
copied into the app's private storage; crash reporting through a Sentry
SDK that AND-002 measures and picks; Android 8.0 (API 26) and later,
`arm64-v8a` in the release; the identifier `io.github.prizz.ironsights`;
six milestones, AND-001 (headless in the emulator) to AND-006 (the signed
release). `AGENTS.md` names the plan among the accepted ones, with its
rules: no ROM or release key in Git, a log, an artifact or an APK; the
Android SDK's licence is the owner's to accept; Android defines
`__linux__`, so each Linux branch is read for whether it means Android.

**Measured for the plan** (2027-01-01, `main` at 368da399, the owner's
Windows laptop, Android NDK r30 with clang 21.0.0, CMake 3.31.5; no Android
SDK, emulator or device, so nothing was run; the sources were edited in
scratch and restored):

- SDL 3.4.18, the pinned archive, builds for `arm64-v8a` at API 26 in
  2 min 8 s with one warning: the `android` video driver, OpenGL ES, AAudio
  and OpenSL ES, the Android and HIDAPI joystick drivers, the file dialog.
- The headless game (`-DGE_POINTER_BITS=64 -DGE_HEADLESS=ON`) configures
  with no edit and compiles but for six files with four causes: a
  `#pragma weak` alias clang refuses on ELF (`src/game/lv.c`,
  `src/game/spectrum.c`), glibc's `__errno_location`
  (`port/src/romdata_internal.h`), `SSIZE_MAX` missing from the
  repository's `include/limits.h` under Android's fortified `unistd.h`
  (`port/src/main.c`, `port/src/crash_handlers.c`), and `wchar_t` undeclared
  before Android's `inttypes.h` (`port/src/romconv_bg_oracle.c`). With
  those mended it links but for `backtrace`, `bcopy` and `bzero`.
- The video tree (`-DGE_VIDEO=ON`) then compiles but for eight C++ files of
  `port/fast3d` with one cause: `include/math.h` defers to libc++'s own
  `math.h` only under `__APPLE__`. With that mended, and linked by hand as
  a shared library, it misses the same three symbols and the two Xwayland
  pointer functions only a Linux tree builds.

**Sources:** [scripts/port/android_plan.md](../scripts/port/android_plan.md),
[scripts/port/android_and_001.md](../scripts/port/android_and_001.md),
`AGENTS.md`. No source, build or CI file is changed.

**Validation:** `python scripts/port/fork_inventory.py` (the entry, the
list and the links) and `bun scripts/bright-builds-check.ts all`. The
measurements above are the plan's evidence; no game check applies to a
plan.
