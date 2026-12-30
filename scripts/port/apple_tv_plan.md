# Apple TV build plan

**Status: accepted on 2026-12-07,** all seven
[decisions](#decisions-for-the-owner) as recommended. TV-001 is done
(2026-12-08): the headless game builds for tvOS and passes its checks in
the simulator. TV-002 is done (2026-12-09): the game with its picture
and sound runs as an app in the simulator, from `main`
([apple_tv_tv_002.md](apple_tv_tv_002.md)). TV-003 is done (2026-12-09):
the app keeps its saves and settings, carries the ROM, and plays with the
remote and a controller, from `main`
([apple_tv_tv_003.md](apple_tv_tv_003.md)). TV-004 is done (2026-12-11):
the game installs from the Mac onto the owner's Apple TV and plays there
with the remote and a DualSense ([apple_tv_tv_004.md](apple_tv_tv_004.md)).
TV-005 is done (2026-12-11): the builder's guide,
[tvos.md](tvos.md), and CI's simulator app and ROM scan of every package
([apple_tv_tv_005.md](apple_tv_tv_005.md)). **The Apple TV plan is
done.** Left for the owner's next session at the television: two
controllers at once, and a fresh install's icon stage silent until the
title. The README's and the release notes' Apple TV buttons open the
guide and name what a builder needs (FORK-124). **TV-006, HDR Output,
was added on 2026-12-12** at the owner's request, after the plan was done:
its [design](#hdr-output-tv-006) and its two
[decisions](#decisions-for-the-owner) (8 and 9) are below. The
[milestone status](#milestone-status) table records what is built and
verified.

Iron Sights has no Apple TV build. This plan makes the 64-bit game run on
Apple TV, built from this repository, installed by its builder on their own
Apple TV. It is the third of three projects: the
[64-bit port](native_64bit_plan.md) (done on 2026-11-26), the
[macOS build](macos_plan.md) (done on 2026-12-07), then this one. It
starts from [the macOS build's hand-over](apple_tv_handover.md), which says
what a tvOS build inherits and what it does not, and from the
measurements below, which answer part of that page's questions.

It was drafted under `AGENTS.md` (the fork inventory, the two-tier gallery
rule, render performance, load before play, input idioms, direct-to-main
delivery), [the 64-bit rules](native_64bit_rules.md), the 64-bit plan's
and the macOS plan's recorded decisions, and FORK-089 and FORK-093.

## Why

- The 64-bit plan's first target was "the owner's Apple TV and
  self-building developers" (its decisions, 2026-11-15). The 64-bit port
  and the macOS build were its prerequisites: the same compiler, system
  libraries and signing.
- An Apple TV is a games console under the television: a controller, a
  large screen and no desk.

## Goals

1. Iron Sights runs on Apple TV 4K, built by Apple clang from this
   repository: picture through the Apple TV's GPU, sound, a game
   controller and the Siri Remote.
2. It is the same game as the 64-bit Linux and macOS builds: its
   simulation matches aarch64 Linux's tick for tick, or each difference is
   traced and recorded.
3. A builder installs it on their own Apple TV from their own checkout
   with documented commands, signed with their own Apple developer team,
   with their own ROM.
4. Campaign saves and settings survive the system clearing an app's cache.
5. Every screen works with a controller and with the Siri Remote alone.
6. The 32-bit Windows, Linux, browser, 64-bit Linux, Windows x64 and macOS
   builds are unchanged in behaviour.

## Non-goals

- The App Store, TestFlight, or any build of the game given to someone
  else (the owner's decision of 2026-11-15; see decision 1).
- iPhone, iPad and Apple Vision Pro. Much would carry over; none is
  planned here.
- A Metal renderer, Vulkan or MoltenVK. ANGLE stays the recorded fallback
  ([Approaches](#approaches)). TV-006's HDR Output draws with OpenGL ES
  as everything else does and shows its frame through a plain layer; it
  uses no Metal.
- Mouse and keyboard play. A keyboard paired with the Apple TV may work
  through SDL; nothing is promised.
- Suspend points (no 64-bit build has them), the in-game updater (a
  builder rebuilds), the sampling profiler. HDR was on this list until
  2026-12-12, when the owner lifted it for HDR Output (TV-006). Dolby
  Vision, HDR10 metadata and tvOS before 26 stay outside it.
- Multiplayer with more than the controllers the Apple TV pairs.

## Anti-goals

These would make the project a failure even if the game runs:

- A ROM, or anything made from one, in Git, in a CI artifact, or in any
  build the project publishes.
- A tvOS change that alters another build's behaviour, maths, pools or
  timing without the owner's say.
- A strict-tier file committed to `main` from the Mac.
- A screen that a Siri Remote cannot leave.
- Saves that disappear when tvOS clears the app's cache.

## Constraints

- **Strict tier (superseded on 2026-12-20:** the owner retired the gallery
  gate and its strict-tier branches, so Apple TV work is committed on
  `main` from the Mac; FORK-022. The rule as it stood:**)** Every file under
  `port/fast3d/` and the 16 files of
  `STRICT_FILES` (`scripts/port/hand_gallery.py`) needs a fresh, reviewed
  gallery; the Mac commits such a change on a branch (`midas.galleryDefer`),
  and the owner's Windows laptop regenerates the gallery and lands it, as
  for `macos/strict`. Four of the seven files that fail to compile for
  tvOS are strict tier ("What was measured", 3); the window, the context
  list and the scene shim's caller are too.
- **The ROM** is the builder's own. On the Mac it is in the checkout root,
  ignored by Git, used through `GE_ROM`. CI has no ROM.
- **No App Store distribution** (2026-11-15). A build reaches an Apple TV
  only from its builder's Mac, signed with the builder's team.
- **tvOS forbids other processes.** The tvOS 27.2 SDK marks `fork`,
  `vfork` and the `exec` family `__TVOS_PROHIBITED` and `posix_spawn`
  unavailable. Anything that starts a second process needs another way.
- **Storage.** An app's caches can be cleared by the system. SDL's
  preference path on tvOS is under `Library/Caches` (measured, 6).
- **Recorded decisions stand:** widen pointers; write our own; no
  suspend points at 64 bits; a shipping build's maths does not change
  without the owner's say; the two-tier gallery rule; the macOS plan's
  decisions for macOS.
- **The 64-bit rules** bind every C, C++ and build edit
  ([the 64-bit rules](native_64bit_rules.md)): storage sized by `sizeof`,
  no pointer and 32-bit integer mixing, the diagnostics gate before
  pushing.

## What was measured

On 2026-12-07, `main` at e81d798, on the owner's Mac: macOS 27.2, Apple
M4 Max, Xcode 27.2 (27B52) with the tvOS 27.2 SDK, the tvOS 27.2
Simulator SDK and the tvOS 27.2 simulator runtime, all already installed.
Scratch folders outside the repository; nothing in it was changed. No
Apple TV device was used.

1. **The SDK.** `AppleTVOS27.2.sdk` has `OpenGLES.framework` with `ES2`
   and `ES3` headers and `EAGL.h`, each call marked deprecated since tvOS
   12 (`OPENGLES_DEPRECATED(ios(2.0, 12.0), tvos(9.0, 12.0))`); also
   `Metal`, `MetalKit`, `GLKit`, `GameController`, `AVFAudio`,
   `AudioToolbox`, `CoreHaptics`, `Network` and `UIKit`. It has no
   `AppKit` and no `libcurl`. `fork`, `vfork` and `execl` to `execve` are
   `__TVOS_PROHIBITED`; `posix_spawn` is `__API_UNAVAILABLE(watchos,
   tvos)`.
2. **SDL2 2.32.10 builds for tvOS.** The pinned source archive
   (`macos_build.py`'s `SDL_VERSION`), configured with CMake
   (`-DCMAKE_SYSTEM_NAME=tvOS`, deployment target 17.0, static), builds
   for the device and the simulator in about 15 s each, 266 steps, two
   warnings. Its configuration has the UIKit video driver, OpenGL ES 1
   and 2, Metal (video and renderer), MFi and HIDAPI joysticks, Core
   Audio, and the dummy haptic driver. The device library is 2,123,408
   bytes.
3. **The game nearly compiles for tvOS.** Every command of the macOS
   headless and video trees (395 and 429 files), with the tvOS SDK,
   `-mtvos-version-min=17.0`, the tvOS SDL2's headers and
   `-fsyntax-only`, the rest as the trees have it (so
   `-Werror=unguarded-availability` too): the headless tree compiles but
   for `port/src/port_macos.c`, and the video tree fails in seven files
   (`port_macos.c` among them) for three causes:
   - `fork` and `execve` in `port/fast3d/weapon_worker.cpp:266,284` (the
     weapon icon worker) and `port/fast3d/posix_dialog.cpp:74,77` (the
     dialogs), and `execv` in `port/fast3d/save_transfer.cpp:169`;
   - SDL's Cocoa window handle, `SDL_SysWMinfo.info.cocoa`, which a tvOS
     SDL2 does not have (it has `uikit`): `port/fast3d/save_transfer.cpp:231`,
     `port/fast3d/gfx_sdl2.cpp:66`, `port/src/input_pc.c:920`,
     `port/src/video.c:5798`;
   - `CGMainDisplayID`, `CGDisplayHideCursor` and `CGDisplayShowCursor`
     in `port/src/port_macos.c`, which tvOS lacks;
   Nothing else fails. `port/src/port_macos_panel.c` compiles (it names
   AppKit's classes as strings) but would find none at run time.

   The renderer compiles as it is: it loads GL through glad, not the
   system's headers. The link was not tried.
4. **SDL2 2.32.10 does not start on tvOS 27 as it is.** A probe (SDL2's
   static library and `SDL2main`, an ES 3.0 context, a teal screen)
   built for the simulator, signed ad hoc and launched on an Apple TV 4K
   (4th generation) simulator, stopped at once with `EXC_BREAKPOINT` in
   UIKit's `_UIApplicationEvaluateRuntimeIssueForNoSceneLifecycleAdoption`:
   UIKit built against the 27 SDK stops an app that has not adopted the
   scene life cycle, and SDL2's UIKit code has no `UIScene` or
   `windowScene` in it. A scene manifest in `Info.plist` alone does not
   pass it.
5. **With a small shim it draws in OpenGL ES 3.** A scratch copy of SDL2
   whose `UIKit_CreateWindow` sets the new window's `windowScene` to the
   connected window scene (waiting up to 2 s for it), and a probe with a
   scene delegate class named in `Info.plist`'s scene manifest, ran and
   drew the teal screen at 3840 x 2160: `GL_VERSION` "OpenGL ES 3.0
   APPLE-24.0.2", `GL_RENDERER` "Apple Software Renderer", GLSL ES 3.00,
   video driver `uikit`, audio driver `coreaudio`. The simulator draws in
   software, so a device's GPU is not measured.
6. **SDL's preference path** on tvOS was the app container's
   `Library/Caches/probe/glprobe/`, a folder the system may clear.
7. **The game's ES path** is the one the browser build uses: `gl_es` in
   `port/fast3d/gfx_opengl.cpp` (16 uses) turns off no-perspective
   shading (`:478`, `:2516`) and the mip LOD bias (`:1293`), and adds
   `precision mediump float` to the shaders (`:3143`). The context list
   is in `port/fast3d/gfx_sdl2.cpp`. *Corrected in TV-002 Task 6
   (2026-12-08):* the browser's fragment shaders declare `highp`, and
   GLSL ES's vertex default is `highp`, so tvOS's shaders declare `highp`
   in both stages. That did not mend the simulator's near polygons, which
   FORK-123 records as unexplained.

Not measured: a real Apple TV (its GPU, frame time at 4K and 1080p, its
storage, the remote and controllers); the link of the game for tvOS;
sentry-native on tvOS; whether ANGLE builds for tvOS; whether SDL3 has
the scene life cycle; how long a tvOS app's caches survive in practice.

## Approaches

### Graphics

| Approach | Cost | Verdict |
|---|---|---|
| OpenGL ES 3 as it is | No new renderer code: the browser's ES path and SDL2's EAGL context; ran on the simulator (5). Deprecated since tvOS 12 and could be removed in a later tvOS; a device's GPU not measured. | **Recommended** (decision 2). |
| ANGLE (OpenGL ES 3 over Metal) | Two libraries to build, pin, bundle and sign; whether it builds for tvOS is not measured. Survives a removal of Apple's ES. | The fallback: one more entry in the context list. |
| A Metal backend | About 5,740 lines of GL rewritten behind `struct GfxRenderingAPI`, all strict tier, and kept equal to GL on every platform. | Rejected. |

### SDL and the scene life cycle

| Approach | Cost | Verdict |
|---|---|---|
| SDL2 2.32.10 with a pinned patch | A few lines in SDL2's `UIKit_CreateWindow` and a scene delegate in the app (5), applied by the build script to the pinned archive, with its hash. The same SDL2 as every other build. | **Recommended** (decision 3). |
| SDL3 | Every platform's SDL calls ported (the renderer, input, audio, the window code), all strict tier, for one platform's need; its scene support not measured. | Rejected for this plan. |
| Our own UIKit shell, no SDL | A window, a GL view, input, sound and the run loop written for tvOS alone. | Rejected. |

### The ROM

| Approach | Cost | Verdict |
|---|---|---|
| Copied into the app at build time | The builder's ROM goes into the app bundle on their Mac; nothing to transfer, nothing tvOS can clear. The app then holds a ROM, so it must never leave the builder's hands: the packager refuses to put it anywhere but the builder's own Apple TV, and CI never builds it. | **Recommended** (decision 4). |
| A transfer page on the local network | The game serves a page; the player uploads the ROM from a phone or computer. A server in the game, its security, and a ROM kept where tvOS can clear it. | Alternative. |
| Downloaded from an address the player types | Typing a URL with a remote; the ROM must be on a server the player runs. | Rejected. |

### Saves and settings

| Approach | Cost | Verdict |
|---|---|---|
| Kept by the system's preferences (`NSUserDefaults`) | Campaign saves (the game's EEPROM is 512 bytes, plus the port's files) and `midas.ini` are small; the preferences survive a cache purge. A bridge from the port's file calls to a key store. | **Recommended** (decision 5), sizes measured in TV-003. |
| Files under `Library/Caches` | No new code; tvOS may delete them. | Rejected (anti-goal). |
| iCloud key-value store | Survives a reinstall and moves between Apple TVs; needs the iCloud entitlement and the builder's container. | Later, if the owner wants it. |

### Crash reporting

| Approach | Cost | Verdict |
|---|---|---|
| Off on tvOS | The setting is hidden; nothing reports. | **Recommended** (decision 6). |
| sentry-native, in-process backend | No helper process; not measured on tvOS. | Alternative, measured first. |
| Sentry's Cocoa SDK | A second SDK with its own symbols path. | Rejected for this plan. |

## Design

### Build

A CMake branch on `CMAKE_SYSTEM_NAME STREQUAL "tvOS"` (`GE_TVOS`), beside
the macOS one (`APPLE` is true for both; every existing `if(APPLE)` is
read for which it means). `scripts/port/tvos_build.py`, beside
`macos_build.py`, builds SDL2 2.32.10 for `appletvos` or
`appletvsimulator` with the scene patch, then the game, as static
libraries in one app. The app is an Xcode-free bundle like the macOS one:
`Info.plist` with the scene manifest, `UIDeviceFamily` 3, the icons and
Top Shelf image from `make_brand_art.py` (AGENTS.md: a new icon is a
generator output), the game, and its default files. Deployment target per
decision 7, with `-Werror=unguarded-availability`.

### The app's life

`port/src/port_tvos.m` (new, Objective-C, not strict tier) holds the
scene delegate and what UIKit needs: pausing on leaving the foreground,
the Menu button's meaning at the top level (tvOS returns to the Home
screen; the game's menus take it first), the idle timer off while
playing. SDL2's `SDL_main` stays the entry.

### Picture

The context list on tvOS asks for ES 3.0 first (decision 2). The window
is fullscreen at the display's size; the game's 4:3 and 16:9 handling and
the HUD scale as on other platforms. Strict-tier branch.

### Input

SDL2 delivers MFi, Xbox and PlayStation controllers and the Siri Remote.
The owner plays with PS5 DualSense controllers, which tvOS pairs over
Bluetooth and SDL2 reads through the Game Controller framework; their
touchpad, light bar and adaptive triggers stay unused unless asked for.
The remote is a small controller: the touch surface or clickpad as a
direction, select as A, Menu as B and back, play/pause as Start. Every
screen is checked with the remote alone and with a controller (AGENTS.md,
"Input idioms"); a prompt names the control the player holds. The
keyboard and mouse paths stay compiled and unused.

### Player data

The ROM per decision 4. Saves and settings per decision 5: the port's
root (`portGetRootDir` and friends) gets a tvOS form whose files live in
a store that survives a purge. The weapon icon cache, HD textures and the
Enhanced font pack may live in `Library/Caches`, since each can be
rebuilt or downloaded again.

### What needs a second process, or AppKit

- The weapon icon worker renders icons in a second run of the game. On
  tvOS it renders them in the game's own process during the stage load
  (load before play), or the icons fall back as when the cache is empty;
  measured in TV-003.
- The dialogs (`posix_dialog.cpp`) become an in-game message on tvOS.
- Save backup and restore (`save_transfer.cpp`, the macOS panels) are off
  on tvOS in this plan; a builder's saves stay on the device.
- The Enhanced font and HD texture downloads use `libcurl` through
  `dlopen`, which tvOS lacks: a small NSURLSession transport under the
  same interface, or the downloads are off; measured in TV-003.

### HDR Output (TV-006)

Added on 2026-12-12; [FORK-082](../../fork_changes/FORK-082.md) has the
measurements. SDL's framebuffer on tvOS is 8-bit and EAGL offers no other,
so it cannot carry what is above white. With HDR Output on, the renderer
uses its float targets as on Windows and the Mac, and its pass at the swap
draws the frame into one of two half-float IOSurfaces, in turn, which
OpenGL ES takes as a texture's storage (`texImageIOSurface`). A plain
`CALayer` over SDL's view shows the one just drawn, marked extended sRGB
with `preferredDynamicRange` high (tvOS 26). SDL's swap is kept, of a
framebuffer cleared to black under the layer, because it is what waits
for the screen. `port/src/port_tvos_hdr.m` (new, Objective-C, not strict
tier) has the surfaces, the layer and the television's mode; the hooks
are under `TARGET_OS_TV` in `port/fast3d/gfx_hdr.inl` and
`gfx_sdl2.cpp` (strict tier). HDR Brightness is shared with the Mac
(`port/src/port_edr_math.c`).

Two things tvOS does not do by itself, each a decision below: the
television stays in an SDR mode unless the game asks for an HDR one
(decision 8), and tvOS does not say how far above white the television
goes (decision 9). The first design, a Metal layer fed by a copy, was
dropped when a probe on the Apple TV showed the plain layer does the
same with no Metal and no copy.

### Signing and installing

The builder's own team signs with an Apple Development certificate and a
development provisioning profile for their Apple TV, which Xcode makes
when the Apple TV is paired. `tvos_build.py install` builds, signs and
installs on a paired Apple TV with `xcrun devicectl` (measured in
TV-004); on the simulator, `simctl install`. Nothing is notarized or uploaded.

## Verification

1. **The simulation.** The headless game built for the tvOS simulator and
   run there (`xcrun simctl spawn`, which runs a simulator executable
   without an app bundle; measured in TV-001): the 600-frame boot, the 20 missions, and the 38
   simulation streams against aarch64 Linux's, identical.
2. **The picture.** The app in the simulator draws the title screen,
   the menus and a mission; the play sets' pictures compared with the
   macOS build's where the ES path draws the same.
3. **On the owner's Apple TV.** The app installed from the Mac, played to
   a mission with a DualSense controller and with the Siri Remote; frame time at 4K and
   1080p; the 20 missions from the device if the harness can reach it.
4. **Storage.** A save made, the app's caches cleared (simulator: delete
   `Library/Caches`; device: the system's own purge where it can be
   forced), the save still there.
5. **Input.** Every screen reached and left with the remote alone, and
   with a controller.
6. **No ROM leaks.** The packager refuses to write a bundle with a ROM
   anywhere but a scratch folder it removes after installing; CI's tvOS
   job builds without a ROM; a check fails if a ROM-sized file or the
   ROM's hash appears in an artifact.
7. **Other builds unchanged.** `compare_win32.py` over each milestone's
   commits, the macOS whole check, the Linux 64-bit gate, CI.

## Milestones

Each milestone gets its own detailed plan before it starts, accepted by
the owner, as MAC-001 to MAC-006 did.

1. **TV-001 Headless on the tvOS simulator.** A tvOS toolchain file,
   the headless trees for `appletvsimulator` and `appletvos`, the link,
   and the harnesses run through `simctl spawn`. No strict-tier file.
   Done when verification 1 holds on `main`. [Its plan](apple_tv_tv_001.md)
   measured that the headless game needs no source edit for tvOS.
2. **TV-002 The app in the simulator.** `tvos_build.py`, SDL2 with the
   scene patch, `port_tvos.m`, the bundle and its icons, the ES context
   first, the four Cocoa window-handle uses and `port_macos.c`'s cursor
   calls kept to macOS, the three
   process uses kept off tvOS. Done when verification 2 holds at the
   strict branch's tip and the branch is on `main` through the laptop.
3. **TV-003 Player data, input and what tvOS lacks.** The ROM, saves and
   settings, the remote and controllers on every screen, the icon worker,
   the downloads and the dialogs. Done when verification 4 and 5 hold in
   the simulator.
4. **TV-004 On the owner's Apple TV.** Signing with the owner's team,
   `install`, the device measurements and fixes they call for, and the
   owner's list. Done when verification 3 holds.
5. **TV-005 The builder's guide and CI.** `tvos.md` (build, install,
   update, where the data is), a CI job that builds the simulator app
   and runs the headless checks that need no ROM, the ROM-leak check,
   and the hand-over. Done when verification 6 and 7 hold and a second
   checkout builds and installs from the guide alone.
6. **TV-006 HDR Output.** Added on 2026-12-12 (the owner's request; its
   plan was accepted that day). A probe on the Apple TV first, then the
   [design above](#hdr-output-tv-006): HDR Output and HDR Brightness in
   both menus on tvOS 26 or later. Done when the device checks pass with
   HDR Output on, the owner has looked at the game on the television, and
   the strict-tier branch is on `main` through the laptop.

## Decisions for the owner

**Accepted by the owner on 2026-12-07: all seven as recommended.** The
alternatives stay below for the record; reopening one needs the owner's
say.

1. **Who gets it.** *Recommended:* self-build only, as decided on
   2026-11-15: the builder installs from their own Mac onto their own
   Apple TV. *Alternatives:* TestFlight for a few people (reopens "No App
   Store distribution", needs App Store Connect review for outside
   testers, and a build without a ROM); ad hoc builds for registered
   devices (a signed app passed to others, which must then carry no ROM).
2. **Graphics.** *Recommended:* OpenGL ES 3 as it is, measured on the
   simulator, with ANGLE as the fallback if a device or a later tvOS
   refuses it. *Alternative:* ANGLE from the start.
3. **SDL.** *Recommended:* SDL2 2.32.10 with a pinned scene patch,
   measured in scratch. *Alternative:* SDL3 for every platform.
4. **The ROM.** *Recommended:* copied into the app on the builder's Mac at
   install time, never anywhere else. *Alternative:* a transfer page on
   the local network.
5. **Saves and settings.** *Recommended:* in the system's preferences,
   which survive a cache purge, on this Apple TV only. *Alternative:*
   synced through iCloud as well.
6. **Crash reporting.** *Recommended:* off on tvOS for this plan, the
   setting hidden there. *Alternative:* sentry-native's in-process
   backend, if TV-001 measures that it builds and reports.
7. **The oldest tvOS.** *Recommended:* tvOS 17, the target the
   measurements compiled at with no availability error; the plan claims
   only what a check runs on (the 27.2 simulator and the owner's Apple
   TV). *Alternative:* the owner's Apple TV's version only.

Decisions 8 and 9 are TV-006's, **made by the owner on 2026-12-12**
after the probe on the Apple TV:

8. **The television's mode.** *Chosen:* with HDR Output on, the game asks
   the television for an HDR mode, as a video player does
   (`AVDisplayManager.preferredDisplayCriteria`), and gives the mode back
   when it is turned off. tvOS grants it when Match Dynamic Range is on;
   the screen is black for about 2 s at each change. *Alternative:* never
   change the mode, so HDR Output works only with the Apple TV's Format
   set to an HDR one.
9. **How bright highlights may get.** *Chosen:* a fixed 4 times white
   (`PORT_TVOS_HDR_HEADROOM`), which HDR Brightness shares as on a Mac,
   75% to start. tvOS's own figure read 1.0 to 1.2 in every mode, the HDR
   one included, while the owner saw steps to 6 times white.
   *Alternative:* an HDR Peak row for tvOS, 2 to 8 times white; it can
   still be added.

## Left to the builder

- How each compile cause is kept to its platform.
- The scene patch's exact form, kept as small as the measurement's.
- Whether `simctl spawn` can run the play and smoke harnesses as they are,
  or they gain a simulator runner.
- The remote's mapping in detail, and the Menu button at the top level.
- Where the caches live, and the icon worker's in-process form.
- The NSURLSession transport, or turning the downloads off.

## Needed from the owner

- **Given (2026-12-07):** an Apple TV 4K, model A2843 (the third
  generation, 128 GB, Wi-Fi and Ethernet), on tvOS 27.2.1, and PS5
  DualSense controllers, to be paired with it. The simulator measured on
  runs tvOS 27.2; TV-004 checks that Xcode 27.2 installs on 27.2.1.
- **Before TV-004:** the Apple TV paired with the Mac in Xcode
  (Window > Devices and Simulators), on the same network, for
  development installs, and a DualSense paired with the Apple TV
  (Settings > Remotes and Devices > Bluetooth).
- **After TV-002:** a laptop session for the strict branch, as for
  `macos/strict`.
- **TV-004:** the owner's list: a session at the television with the
  remote and a controller, about 20 minutes (done 2026-12-10 and 11).
- **TV-004's landing:** a laptop session for `tvos/strict`: merge `main`,
  `worktree_build.py`, `hand_gallery.py generate` and `verify` (the icon
  stage and Hip-Fire Arms changed strict-tier files), the smoke benchmark
  and a profile for Hip-Fire Arms on by default (`--env
  GE_SPAWNWEAPON=rcp90`, figures to FORK-075), commit, fast-forward `main`,
  push (done 2026-12-11; `GE_SPAWNWEAPON` gave no SMG, so the figures were
  taken with `GE_BENCH_WEAPON=9`); then a Mac session's task check on
  `main` (passed 2026-12-11). Still to see on the
  Apple TV, at the owner's next session at the television: two
  controllers at once, and a fresh install's icon stage silent until the
  title.
- **The glyph border's landing (FORK-123, "Stray pixels beside text"):**
  a laptop session for `tvos/strict`, pushed on 2026-12-19 with `main`
  merged in: `worktree_build.py`, `hand_gallery.py generate` and `verify`
  (`port/fast3d/gfx_pc.cpp`, `gfx_opengl.cpp`, `gfx_cc.cpp` and `gfx_cc.h`
  changed; no picture should change off tvOS), commit, fast-forward `main`,
  push. The owner's own install on the Apple TV has the fix after the next
  `tvos_build.py app` and `install` from a tree that holds it.
  `macos/strict` holds it too since 2026-12-20 (merged there on the
  owner's word, after they saw the fault in that build's menus), so the
  laptop session for `macos/strict` lands it with the HDR work and this
  one is then not needed. Neither laptop session is needed since
  2026-12-20: the gallery gate is retired (FORK-022), and both branches
  go to `main` from the Mac.
- **TV-005:** the review of [its plan](apple_tv_tv_005.md) and its three
  decisions (the simulator in CI, what the ROM check covers, the second
  checkout's install): accepted as recommended on 2026-12-11. Done the
  same day; nothing of it is left for the laptop. The owner then had the
  Apple TV buttons open the guide, flagging the developer account, and
  gave the Apple TV a What's New line (2026-12-11).

## Milestone status

Update this table before handing off. Record evidence in the notes; do
not mark a milestone done without it.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004, 2026-12-30), not on
`main`:** the app builds on a static SDL 3.4.18, with SDL3's own scene
delegate, and was installed beside the owner's app under a bundle identifier
of its own; its logs show the icons made and the menus used, and no mission
played yet. It first skipped its weapon icons, since OpenGL ES
cannot read HDR Output's half-float picture back as bytes; HDR Output now
waits for them there. `main` has the same code since TV-006, and a fresh
install on a television with HDR should skip them too (not tried). The
milestones below describe `main`.
[UPS-004's plan](upstream_1_1_0_ups_004.md) has the record.

| Milestone | Status | Notes |
|---|---|---|
| Plan | Accepted (2026-12-07) | All seven decisions as recommended. The owner's device: Apple TV 4K A2843, tvOS 27.2.1, with PS5 DualSense controllers. Measured at `main` e81d798 on the Mac, with the tvOS 27.2 SDK and simulator and no Apple TV: SDL2 2.32.10 builds for tvOS; the game's sources compile for tvOS but for seven files with three causes; SDL2 stops at launch on tvOS 27 for want of the scene life cycle, and with a small shim draws an OpenGL ES 3.0 context in the simulator (FORK-123). |
| TV-001 | Done (2026-12-08) | **Verification 1 holds on `main` dcadd9f:** in the tvOS simulator the headless game boots 600 frames, passes the 20-mission smoke and the 117 play cases within every pool's budget, its sanitizer build passes the smoke with no report, and its simulation is identical to the aarch64 Linux build's in all 38 streams; the macOS trees are unchanged and the Windows program identical; CI builds both tvOS trees on every push (FORK-123, "TV-001 Task 8"). [Its plan](apple_tv_tv_001.md), drafted at `main` e1881f6 with three decisions for the owner, **accepted by the owner on 2026-12-07** with all three as recommended (an environment variable for the harnesses, `-undefined dynamic_lookup` kept, a CI link step now). **Task 1 (2026-12-07):** `cmake/tvos.cmake` builds the headless game for the simulator and the Apple TV at tvOS 17 with no source edit, and `test_tvos_cmake.py` checks it and that macOS is unchanged (FORK-123, "TV-001 Task 1"). **Task 2 (2026-12-08):** `scripts/port/tvos_sim.py` runs a command with a booted simulator and gives the harnesses `launch`, `environment`, `status` and `end`; it found that a SIGKILL of `simctl spawn` can leave the game running, which `end` settles (FORK-123, "TV-001 Task 2"). **Task 3 (2026-12-08):** the boot, mission smoke, play and equivalence harnesses start the game through the helper, so `tvos_sim.py run -- lp64_boot.py ...` boots 600 frames in the simulator (FORK-123, "TV-001 Task 3"). **Task 4 (2026-12-08):** in the simulator the 20 missions pass the smoke and the 117 play cases pass, every pool within its budget, with no change (FORK-123, "TV-001 Task 4"). **Task 5 (2026-12-08):** the sanitizer build boots and passes the 20 missions in the simulator with no report, as on macOS (FORK-123, "TV-001 Task 5"). **Task 6 (2026-12-08):** the comparison build's simulation in the simulator is identical to the aarch64 Linux build's in all 38 cases (FORK-123, "TV-001 Task 6"). **Task 7 (2026-12-08):** CI's macOS job builds both tvOS trees and runs `test_tvos_cmake.py` on every push; run 615 passed it, on Xcode 26.6 with the tvOS 26.5 SDKs (FORK-123, "TV-001 Task 7"). Measured in scratch, with no source edit: the headless game builds for the tvOS simulator and the Apple TV (`OK: 705 weak references, 0 strong`, `minos 17.0`) once a toolchain file sets the processor; in the simulator, through `simctl spawn`, it boots 600 frames, plays Dam, and its comparison and sanitizer trees boot (FORK-123, "TV-001 planned"). |
| TV-002 | Done (2026-12-09) | **Verification on `main` 7ec301b:** the game with its picture and sound builds for the tvOS simulator and the Apple TV, runs as an app in the simulator through OpenGL ES 3.0 and passes the 20-mission video smoke there, and matches aarch64 Linux's simulation, picture digests and sound; the macOS objects are unchanged (FORK-123, "TV-002 Task 9 step 3"). Hand-over to TV-003: the ROM, saves and settings, the remote and controllers on every screen, the icon worker, downloads and dialogs, which TV-002 stubbed or left off on tvOS; the picture fault near the camera stays with TV-004. [Its detailed plan](apple_tv_tv_002.md), from measurements on `main` at b80c631: with seven stubs the video tree links for both SDKs, and in the simulator the game boots, opens an ES 3.0 context, plays sound and sees the remote; the picture is still black (the screen is SDL's framebuffer, not 0), which its Task 4 starts on. Its three decisions accepted as recommended on 2026-12-08: digests without drawing for the 38 cases, the smoke and the comparison's shots drawn at 1080p, the drawn play sets left to TV-004; a layered Home screen icon and a Top Shelf image; the bundle identifier `io.github.prizz.iron-sights`. Tasks 1 to 7 done (2026-12-08): the game draws in the simulator and matches aarch64 Linux's simulation, picture digests and sound; large polygons near the camera draw wrong there, recorded unexplained for TV-004 (owner, 2026-12-08); `tvos_build.py app` and `run` make the app, with its layered icon and Top Shelf image, and run it there; CI builds the tvOS video trees on the strict branch. Ready for the laptop (2026-12-09): the full task check passed at `tvos/strict`'s tip. Landed (2026-12-09): the laptop regenerated the gallery (no image changed) and fast-forwarded `main` to the branch; a Mac session's check on `main` (Task 9 step 3) passed. |
| TV-003 | Done (2026-12-09) | **Verification on `main` 7409699:** the game keeps its saves and settings through a purge of its caches folder, carries the ROM in the installed app, plays with the Siri Remote and with a controller on every screen, hides what tvOS cannot do, and downloads the Enhanced and HD packs; the four tvOS trees built from clean (`OK: 705 weak references, 0 strong` headless and device, 702 both video trees), the simulator's boot and macOS's headless boot `OK: ran 600 frames`, the host tests and the store, remote, background, HTTP and platform-name harnesses passing, the simulator's video smoke at 10,000 frames 20 `PASS` in 861 s, the 64-bit gate (395 and 438 files, 0 failed, narrowing and unprototyped within their allowlists), the casts and overlays checks and the overlay pin test, `hand_gallery.py verify`, and `compare_win32.py` over the landing (cef5e39 to 7409699): identical in loaded code and data, only `.buildid` differing (FORK-123, "TV-003 Task 10 step 3"). Hand-over to TV-004: on the owner's Apple TV, Menu reaching the Home screen, the remote's Select on an alert, the touch surface's precision on sheets, whether the remote takes player 1 ahead of a controller, the in-process icon stage, a purge while suspended, the store's limit and the writable folders on a device, and a mission drawn with the HD pack. [Its detailed plan](apple_tv_tv_003.md), from one run of the app and a reading of the code at `main` a33c07e: on a device the root would be the read-only bundle; the files that must survive (about 7 KB) are mirrored into the system's preferences from a root in `Library/Caches`; the ROM rides in a copy of the app staged for the install; the remote gets its own layout (Play/Pause is Start, Menu is back) and Menu reaches the Home screen from the Files screen; rows tvOS cannot honour are compiled out behind `GE_TVOS`; four strict-tier edits land through the laptop. Its four decisions accepted as recommended on 2026-12-09: the remote plays the N64's one-stick way, Exit Game hidden on tvOS, error boxes as the system's alert with the remote let through, an NSURLSession transport for the downloads. Tasks 1 to 5 done (2026-12-09): the root in `Library/Caches`, the ROM in the staged app, the store in the preferences (compressed, 400 KB), the storage check, and the remote's layout and prompts, with the simulator's remote keys driving a virtual remote; the layout is confirmed on the device at TV-004. Task 6 done (2026-12-09): Menu may reach the Home screen on the title screens and an idle Files screen (an SDL patch hunk passes the remote's Menu to UIKit), the game waits while in the background and opens the watch on return, Exit Game hidden; Menu reaching the Home screen is not yet seen (the simulator tool sends a keyboard Escape). Task 7 done (2026-12-09): Display Mode, Resolution, Mute in Background, the Custom Texture Packs page and What's New's Full List are compiled out on tvOS, crash reporting is not built, the keyboard is never a player, and error boxes show as the system's alert (a third SDL patch hunk gives its window the scene); the remote's own Select on an alert is left to TV-004. Task 8 done (2026-12-09): every screen walked with the remote in the simulator or checked by reading, and with a controller through the play harness's 29 input cases; three fixed (no TYPE WITH KEYBOARD row on tvOS, a stick push steps a Yes / No box, the bind help names no key). Task 9 done (2026-12-09): an NSURLSession transport for the downloads (its tests pass on macOS and in the tvOS simulator; in the app the Enhanced pack and the 150 MB HD pack downloaded with the remote, switched the style and the textures, and were kept by a relaunch, 2026-12-09), the weapon icons built in-process (the simulator's stage gives up on a repeat capture, left to TV-004), About with Close only and named tvOS, the credits' hint naming Play/Pause. Task 10 steps 1 and 2 done (2026-12-09): CI runs the tvOS tests (the dispatched run's two failures fixed), the full check from clean trees passed at the branch's tip; the final review's fixes are in (the store survives a purge while the game runs, the simulator run cleans up after a failed install, the remote's input code compiled only for tvOS). Landed (2026-12-09): the laptop regenerated the gallery on `tvos/strict` (no image changed) and fast-forwarded `main` to it; the Mac's check on `main` (Task 10 step 3) passed the same day. Left to TV-004: Menu reaching the Home screen, the remote's Select on an alert, the touch surface's precision, whether the remote takes player 1 ahead of a controller, the icon stage, a purge while suspended. |
| TV-004 | Done (2026-12-11) | **Verification 3 holds on `main` d52bf4d8:** the game installs from the Mac onto the owner's Apple TV 4K (tvOS 27.2.1), signed with the owner's team, and was played there to a mission with a DualSense and with the Siri Remote; frame time measured at 4K and 1080p (1080 became tvOS's default `low_res`); the 20 missions ran from the device; the store kept saves through purges there; and the full task check passed on `main` after the landing, the check app on the device ending `uninstalled; no check app left` (FORK-123, "TV-004 Task 8 step 3"). Hand-over to TV-005: the builder's guide, CI's simulator app and the ROM check over packages; still to see at the television, two controllers at once and a fresh install's icon stage silent until the title. [Its detailed plan](apple_tv_tv_004.md), from read-only measurements at `main` 0d4940e: the Apple TV 4K (AppleTV14,1) on tvOS 27.2.1 is paired over the network with Developer Mode on and its developer disk image services available, so Xcode 27.2 can install on it; its display is 3840 x 2160; the Mac has an Apple Development identity and an account in Xcode but no tvOS profile; `devicectl` can install, launch with variables, copy files from the app's container, take screenshots and uninstall, but cannot press the remote. Eight tasks: signing (`tvos_build.py profile` and `app --sdk appletvos`), `install` and a device runner, harness runs kept from the icon stage, a first look (the pictures near the camera, the icon stage, the writable folders), storage on the device, frame time at 4K and 1080p and the 20 missions, the owner's session at the television, and the close. Four decisions wait for the owner: how the profile is made, a separate check copy beside the owner's, the 20 missions on the device, and the default resolution if 4K cannot keep 60 frames a second. Accepted 2026-12-09, all four as recommended. Tasks 1 to 7 done (2026-12-09 and 10): `tvos_build.py profile` and `app --sdk appletvos` sign for the Apple TV; `install` puts the owner's copy on it over any earlier one, and `device-run`, `device-bench`, `device-smoke` and `check-storage --device` run the check copy, uninstalled after; scripted runs skip the icon stage; the store keeps saves and settings on the device; at 4K a level's frames averaged about 60 to 110 ms, so the owner chose `low_res` 1080 as tvOS's default; at the television the remote and a DualSense drove every screen, a controller takes player 1 from the remote, Menu reaches the Home screen, the game survived 10 minutes there, and the HD and Enhanced packs installed; added at the owner's request, Look and ADS Sensitivity (ADS 0.6), Hip-Fire Arms on by default, the font download ten at once, and the icon stage drawn off screen behind a progress screen. Task 8 (2026-12-10 and 11): the full task check passed on `tvos/strict` at c9777a1c and on `main` but for the headless link (fixed) and the smoke's icon stage (the skip is on the branch); the final review's two player 1 faults fixed and seen on the device; CI on `main` green at baa8deb8 (FORK-123, "TV-004 Task 8"). Landed (2026-12-11): the laptop regenerated the gallery (no image changed), measured Hip-Fire Arms with a ZMG through the new `GE_BENCH_WEAPON` (about 0.4 to 0.6 ms a frame, FORK-075), and fast-forwarded `main` to the branch; the Mac's task check on `main` (Task 8 step 3) passed the same day. |
| TV-005 | Done (2026-12-11) | **On `main` f19e3da5..d5ac18c4, CI green at d5ac18c4:** `rom_leak.py` scans files, folders, zips, tars, disk images and AppImages for a 12 MiB file or a release's SHA-1, and `app` uses it; `tvos_no_rom.py` checks in a simulator that the headless game and the app stop by name without a ROM; CI's macOS job makes the simulator app, scans it and runs that stop (the runner has tvOS 26.2 to 26.5), and each job that keeps a player package scans it before the upload, all passing on `main` in their first run; [`tvos.md`](tvos.md), the builder's guide, took a fresh agent from a clean clone to the app installed on the Apple TV with every command passing, its 14 gaps fixed; the close's checks passed (`compare_win32.py` identical, macOS's whole check, the 64-bit gate). Task 3's red dispatch could not run, the package jobs being `main`'s only (FORK-123, "TV-005 Task 3" and "Task 6"). The owner removed `macos-arm64-oldest`, which seldom got a runner (FORK-093). [Its detailed plan](apple_tv_tv_005.md), from read-only measurements at `main` d52bf4d8: CI's macOS runner (Xcode 26.6, the tvOS 26.5 SDKs) builds the four tvOS trees and runs the tvOS host tests but makes no app and boots no simulator, and its tvOS runtimes are unknown; nothing checks the six player packages CI keeps for a ROM; `tvos_build.py` already refuses a ROM in an app. Six tasks: a ROM-leak scanner (`rom_leak.py`) that opens zips, tars, disk images and AppImages, the simulator app's stop without a ROM, CI building the app and scanning every package, the guide (`tvos.md`), a second checkout from the guide alone, and the close. Its three decisions accepted as recommended on 2026-12-11: the simulator in CI if the runner has a tvOS runtime, every player package scanned in its own job before the upload, and the second checkout installing over the owner's copy. |
| TV-006 | Made on `macos/strict` (2026-12-20); merged with `main` that day to land there (the gallery gate retired, FORK-022) | **On the owner's Apple TV 4K (tvOS 27.2.1), from the working tree over `macos/strict` 6e516dfe:** HDR Output and HDR Brightness show in both menus; with HDR Output on the game asks the television for its HDR mode (decision 8) and takes highlights to 4 times white (decision 9), holds 60 frames a second on Surface, switches off and on in play (`GE_HDR_FLIP`), passes `device-smoke` 20 of 20 and reports 0 state-shadow mismatches. **Its price:** about 8 ms a frame in four-player Temple (rested, 20 to 28 ms on 2026-12-19), Dam under 60; the last pass, tvOS's showing of the 4K float layer and the second swap share it, the pass's sums and the television's HDR mode cost nothing, and nothing tried has lessened it. HDR Output off is unchanged from the commit before (alternated, rested: 21.0 to 22.1 ms against 21.0 to 21.4). The simulator has no HDR and falls back. Host tests, the 62 Mac harnesses, the Mac platform check and the 64-bit gate pass. **`main` merged in (2026-12-20, 5604d1b9):** rested, alternated runs of the commit before and the merge are within 0.4 ms of each other with HDR Output off and on (four-player Temple 19.0 to 20.0 ms off, 27.0 to 27.9 on; `dam-walk` 17.0 ms off, a mean of 19.7 with it on, its first rested figure). **The owner's look (2026-12-20):** HDR Output on in the installed game looks good; the frame cost is left as it is for now. **On by default (2026-12-20, the owner's word):** a new install starts with HDR Output on, and `device-bench` keeps it off unless told; the check app with no setting saved asked the television for its HDR mode. With Match Dynamic Range off and an SDR Format the owner saw a blown-out picture (2026-12-20), kept the default on and had the row's help line say what to set. The first wording of that line was cut after 141 characters; the shortened one the owner saw whole (2026-12-20). **Outstanding:** leaving for Home and returning with it on; a television without HDR; tvOS 26 itself; the hand gallery's regeneration on the Windows laptop before `main`. Figures and method: [FORK-082](../../fork_changes/FORK-082.md). |
