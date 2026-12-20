# Apple TV: what the macOS build hands over

MAC-006 Task 6 ([the macOS plan](macos_plan.md), [MAC-006's plan](macos_mac_006.md)),
written on 2026-12-07 when the signed macOS build first shipped. The Apple
TV build gets its own plan, which starts from this page. Nothing here was
built or run for tvOS: a line says *measured* only where it was measured
on macOS, and everything about tvOS itself is a question for that plan.

## What it inherits

- **The native 64-bit port and its rules.** The game runs with 64-bit
  pointers from data converted out of the ROM at load
  ([the 64-bit plan](native_64bit_plan.md),
  [the 64-bit rules](native_64bit_rules.md)). The converters, the pools
  sized by `sizeof`, the reviewed overlays and the diagnostics gate are
  the same for any arm64 Apple target. Apple TV 4K is arm64, as the Mac
  build is.
- **Apple clang's warning set and the link check.** `CMakeLists.txt`
  names the 18 warning classes clang prints where GCC's log is clean, each
  with its count, and `scripts/port/macos_link_check.py` fails a link with
  a strong undefined symbol, which Mach-O otherwise defers to run time
  ([the macOS guide](macos.md#what-is-different-on-macos)). Both are tied
  to Apple's linker and compiler, not to macOS.
  `-Werror=unguarded-availability` (MAC-006 Task 0) carries over too: a
  tvOS deployment target makes every newer call an error until guarded.
- **SDL2 2.32.10**, pinned by `scripts/port/macos_build.py`
  (`SDL_VERSION`) and built from source. SDL2 supports tvOS: its window,
  game controllers and the Siri Remote as a joystick. The macOS build
  configures it for Cocoa and OpenGL; the tvOS one needs another
  configuration, unmeasured.
- **The macOS shims that are POSIX or dyld:** `port/src/port_macos.c`
  (the executable's loaded range from dyld for the 64-bit address check, a
  sleep to an absolute time for frame pacing, the executable's real path),
  `port/src/port_hidpi.c` (points to pixels) and
  `port/src/port_baked_sort.h`. Their harnesses are
  `test_macos_host.sh`, `test_hidpi.sh` and `test_baked_trace.sh`.
- **The simulation's equivalence.** The Mac build matches the aarch64
  Linux build tick for tick on the play sets, or each difference is
  recorded (FORK-093, MAC-001); a tvOS build of the same sources should
  start from that comparison, not from a new one.
- **Crash reporting's server side:** the Sentry project, the public DSN,
  the dSYM upload with sources (`sentry_tools.py`) and the opt-out
  setting are all platform-neutral.
- **The team.** The Apple Developer Program membership and Team
  `2QYZ88DN8A` cover tvOS; the App Store Connect team key the release
  uses for notarizing can also upload builds, if its role allows.

## What it does not inherit

- **OpenGL.** The Mac build draws with OpenGL 4.1 core
  (`port/fast3d/gfx_opengl.cpp`), chosen by the owner for MAC-001 because
  it needed no new renderer code. tvOS has no desktop OpenGL, and its OpenGL ES
  has been deprecated since tvOS 12. **The tvOS
  plan's first question** is ANGLE (the OpenGL ES 3 path the browser build
  already uses, over Metal; the macOS plan's recorded fallback, not
  measured on tvOS) or a Metal backend (new renderer code). The answer
  decides how much of `port/fast3d/` the tvOS build shares, and every
  change there is strict-tier (`hand_gallery.py`'s `STRICT_FILES`, a list retired with the gallery gate on 2026-12-20).
- **A file system the player can reach.** On macOS the player drops the
  ROM into `~/Library/Application Support/Iron Sights/Data`, which the
  no-ROM box names (`port/src/main.c`). A tvOS app has its own container
  and no Finder, and its local storage can be purged by the system.
  **The second question** is how a player brings the ROM: a transfer from
  another device on the local network, iCloud Drive, or something else;
  the game must never download one. Where saves and settings live, and
  whether they survive a purge, belongs to the same answer.
- **Input.** The Siri Remote has a touch surface or clickpad, a few
  buttons and no keyboard or mouse. Every menu and the watch must work
  with it and with a game controller, and AGENTS.md's input rule (every
  screen works with each supported input) gains the remote as an input.
  The mouse and keyboard paths (`port/src/input_pc.c`) are not the
  remote's; the gamepad paths carry over.
- **Signing.** tvOS apps are signed with an Apple Distribution
  certificate and provisioning profiles and reach players through the App
  Store or TestFlight, after App Review. The Developer ID certificate,
  notarization, `macos_ci_keychain.sh` and the disk image do not apply;
  the CI pattern (a temporary keychain on `main` only, secrets never on
  pull requests) does. Whether App Review accepts a game that needs the
  player's own ROM is unmeasured and is the owner's question.
- **Things that start another process.** The weapon icon worker
  (`port/fast3d/weapon_worker.cpp`) renders icons in a second run of the
  executable, and the native Sentry backend runs `sentry-crash` as a
  helper. tvOS does not let an app start another process, so the icon
  cache needs an in-process path and crash reporting another backend
  (sentry-native's `inproc`, or Sentry's Cocoa SDK). **Whether any
  sentry-native backend works on tvOS is unmeasured.**
- **AppKit and the system's libcurl.** The save backup's file panels
  (`port/src/port_macos_panel.c`, NSSavePanel and NSOpenPanel), the
  green-button fullscreen follow in `port/fast3d/gfx_sdl2.cpp` and the
  dialogs are AppKit, which tvOS lacks. The Enhanced font and HD texture
  downloads load the system's libcurl with `dlopen`
  (`port/fast3d/enhanced_fonts_http.cpp`), which tvOS does not offer to
  apps; they need NSURLSession or another transport.
- **The bundle layout and the package.** `package_macos.py`, its 19-file
  list and its check, the image, `START-HERE.txt` and the release's macOS
  files are macOS-only. A tvOS bundle is flat, with its own Info.plist
  keys and Top Shelf and icon assets; `make_brand_art.py` would gain those
  outputs (AGENTS.md: a new place that shows an icon is a generator
  output).
- **Suspend points and the updater**, as on macOS: neither exists in a
  64-bit build or on macOS, and the App Store would be the updater.

## The checks

| Check | Carries over? |
|---|---|
| `lp64_diagnostics.py gate`, `narrowing`, `unprototyped`, `lp64_casts.py`, `lp64_overlays.py` | Yes: they read the shared sources, in the containers, whatever the target. |
| `macos_link_check.py` | Yes, pointed at a tvOS link. |
| `macos_harnesses.sh` and the `test_*.sh` harnesses | The harnesses run on the Mac host, not on the device; they keep checking the shared code. A tvOS-only file gets its own harness, run on the host where it can be. |
| `macos_platform.py` and its cases | No: they drive a macOS bundle, its root, Finder-facing behaviour and AppKit. The tvOS plan writes its own against the simulator. |
| The 20 missions and the play sets | The cases do; the runner (`lp64_play.py`) starts a host process and reads its log, so it needs a simulator or device runner. |
| `package_macos.py check`, `test_sentry_macos.py` | No: macOS package and macOS crash helper. |
| `compare_win32.py`, the Linux gate, `whats_new.py`, `fork_inventory.py`, `settings_placement.py` | Yes, unchanged: a tvOS change to shared files owes them as any change does. |

## Where to start

[The Apple TV plan](apple_tv_plan.md) (accepted on 2026-12-07, FORK-123)
starts from this page. Its measurements add a third graphics answer this
page did not weigh: the tvOS 27.2 SDK still ships OpenGL ES 3, which the
game's ES path (the browser's) can use, and it drew in the simulator once
SDL2 was given UIKit's scene life cycle, which tvOS 27 requires. The ROM's
way in and where saves live are among its decisions for the owner.
