# Native macOS build plan

Iron Sights has no macOS build. This plan makes the 64-bit source build and
run natively on Apple Silicon macOS, and ends with a signed, notarized
download. It is the second of three projects: the
[64-bit port](native_64bit_plan.md) (done on 2026-11-26), this one, then an
Apple TV build, which gets its own plan once this one has a playable Mac
build.

The owner chose the audience, the graphics path and the outline on
2026-11-26 and approved the design on 2026-11-27. Approval is not evidence
that any milestone works; the [milestone status](#milestone-status) table
records what has been built and verified. A seventh milestone, MAC-007
(HDR Output), was added on 2026-12-11 at the owner's asking and is open.
**The first six milestones are done, and the plan was closed with them
(2026-12-07):** every release since
`build-596.1-6df976a9405b` carries a Developer ID signed, notarized
macOS download, and the owner opened one from a browser download.
MAC-002 landed from the laptop on 2026-12-05 and passed the Mac's check
on `main` that day; MAC-003 landed from the laptop on 2026-12-06, passed
the Mac's check on `main` that day, and its owner's list was through on
2026-12-07; MAC-004, MAC-005 and MAC-006 were each planned, built and
checked on 2026-12-07. The Apple TV build starts from
[its hand-over](apple_tv_handover.md); [its plan](apple_tv_plan.md) was
drafted on 2026-12-07 (FORK-123).

This plan was drafted under `AGENTS.md` (the fork inventory, the two-tier
gallery rule, render performance, load before play, direct-to-main
delivery), `standards-overrides.md`, the 64-bit plan's decisions and its
"After the 64-bit plan" section, and FORK-089 and FORK-031 of
`FORK_CHANGES.md`.

## Why

- Iron Sights ships for 32-bit Windows, i686 and x86_64 Linux and the
  browser. On the owner's Apple Silicon Mac it runs only as an aarch64 Linux
  build in a container, drawn in software.
- A native build gives Mac players a download and gives the project its
  first build on an Apple GPU.
- The Apple TV build depends on it: tvOS needs the same compiler, the same
  system libraries and the same signing.

## Goals

1. Iron Sights runs natively on Apple Silicon macOS: built by Apple clang
   from this repository, drawing with the Mac's GPU, with sound, keyboard,
   mouse and gamepad.
2. It is the same game as the 64-bit Linux build: its simulation matches the
   aarch64 Linux build tick for tick, or each difference is traced and
   recorded.
3. Players get a Developer ID signed, notarized download that opens with a
   double click, published beside the other packages by CI.
4. It has what the Linux 64-bit packages have: campaign saves and settings
   that move between platforms, crash reporting, the Enhanced font and HD
   texture downloads, the weapon icon cache, save backup and restore.
5. The 32-bit Windows, Linux and browser builds and the 64-bit Linux build
   are unchanged in behaviour.
6. The plan ends with a hand-over the Apple TV project can start from.

## Non-goals

- Intel Macs and a universal binary.
- Apple TV, iOS, and any choice of their graphics path.
- A Metal backend, ANGLE, Vulkan or MoltenVK. ANGLE is the recorded
  fallback; see [Approaches](#approaches).
- The Mac App Store, the App Sandbox, a Homebrew formula.
- Suspend points (unavailable in every 64-bit build), the sampling profiler
  (`port/src/port_profile.c`, Windows code). *HDR output stood here until
  2026-12-11, when the owner asked for it on the Mac: it is MAC-007 below.*
- Making the Mac a machine that regenerates `review/hand-gallery`.
- The 64-bit plan's open Linux and Windows items (its hand-over list).

## Anti-goals

These would make the project a failure even if a Mac build runs:

- A build that exists only on a branch when the plan closes.
- A download a player must override Gatekeeper to open.
- Signing material, ROM-derived data or generated game data in Git.
- A strict-tier file committed to `main` from the Mac.
- A change to a shipping build's maths, pools or timing made to suit macOS
  without the owner's say.
- Code copied from upstream's macOS pull requests (#42, #95). They are read
  for approach only; the 64-bit plan decided to write our own.

## Constraints

- **Strict tier (superseded on 2026-12-20:** the owner retired the gallery
  gate and its strict-tier branches, so macOS work is committed on `main`
  from the Mac; FORK-022. The rule as it stood:**)** Every file under
  `port/fast3d/` and the 16 files of
  `STRICT_FILES` (`scripts/port/hand_gallery.py`) needs a fresh, reviewed
  gallery. The Mac's clone has `midas.galleryDefer` set, so it may commit
  such a change on a branch other than `main`; the branch reaches `main`
  through a gallery regeneration on the owner's Windows laptop. A headless
  build compiles nothing under `port/fast3d/` (`CMakeLists.txt:582-644` adds
  those files only under `GE_VIDEO`). `port/src/main.c`, `CMakeLists.txt`,
  `port/crash/` and the headers under `include/` and `port/include/` are
  not strict tier.
- **The ROM** is in the checkout root, ignored by Git, used through
  `GE_ROM`. CI has no ROM, so every check that plays the game runs on the
  Mac.
- **Signing.** The Mac has one "Apple Development" identity and no Developer
  ID (`security find-identity -v -p codesigning`). Developer ID and
  notarization need the paid Apple Developer Program.
- **OpenGL.** macOS gives 4.1 core and 2.1 legacy and nothing else. Apple
  deprecated OpenGL in 2018 and still ships it in the macOS 27.2 SDK.
- **Recorded decisions stand:** no App Store distribution; widen pointers;
  write our own; no suspend points at 64 bits; a shipping build's maths does
  not change without the owner's say; the two-tier gallery rule.

## What was measured

On 2026-11-26, `main` at 843c143, on the owner's Mac: macOS 27.2.1, Apple M4
Max, Xcode 27.2 (Apple clang 21.0.0, `arm64-apple-darwin27.2.0`), CMake
3.27.9, Ninja, Homebrew SDL2 2.32.10. Scratch trees outside the repository;
nothing in it was changed.

1. **Apple clang nearly compiles the headless game.** `cmake -G Ninja
   -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON` configures
   (no `APPLE` branch exists; it takes the generic 64-bit branch). `cmake
   --build ... -- -k 0`: 61 of 361 compile steps fail and the link is not
   reached. Six causes:
   - `include/PR/os.h:1019-1033` redeclares `bcopy`, `bcmp`, `bzero` and
     `sprintf`, which the macOS SDK defines as checked-builtin macros (52
     files, plus a local `extern int sprintf` at `src/game/image.c:2690`);
   - `port/include/asmsym.h:29-31` emits ELF section names in top-level
     assembly (`ramrom_data.c`, `port_weapon_images.c`, `segments.c`,
     `ucode_dl_stubs.c`: "unexpected token in '.section' directive");
   - `port/src/port_lp64.c:29-33` is a deliberate `#error` off Linux: the
     executable's address range comes from `dl_iterate_phdr`;
   - `port/src/pcsched.c:1074,1083` uses `clock_nanosleep` with
     `TIMER_ABSTIME`;
   - `port/src/romdata.c:87` uses `__errno_location` (at `:195` and `:199`);
   - `src/game/lv.c:1017-1020` and `src/game/spectrum.c:272` declare one
     assembly name twice ("reference to ... is ambiguous").

   Every command also warns `unknown warning option
   '-Wno-discarded-qualifiers'` (`CMakeLists.txt:51-85` names GCC's classes).
2. **The video build fails in 14 more files.** With `-DGE_VIDEO=ON
   -DSDL2_LINUX_ROOT=/opt/homebrew`, 75 of 393 steps fail. Seven `port/src`
   files (`audio_pc.c`, `input_pc.c`, `video.c`, `raphnet.c`,
   `port_music_export.c`, `port_projectile_arc_audit.c`,
   `port_state_effects_audit.c`) fail on the same `os.h` lines and nothing
   else. Seven renderer files (`about.cpp`, `gfx_cc.cpp`, `gfx_opengl.cpp`,
   `gfx_pc.cpp`, `gfx_shiny.cpp`, `hd_textures.cpp`, `weapon_cache.cpp`)
   fail on `fabsf`, `acosf` and `expf` undeclared, unresolved
   using-declarations and an ambiguous `to_string`: the game's headers are
   found in front of libc++'s. A video build takes the Linux link line
   (`CMakeLists.txt:777-792`), and `-Wl,-Map=` (`:708`) is GNU ld's.
3. **The renderer already has the macOS path, never yet run.** A throwaway
   SDL2 probe got "4.1 Metal - 91.7", GLSL 4.10, renderer "Apple M4 Max" for
   a 4.1, 3.3 or 3.2 core request, and no context for 3.0 or 3.3
   compatibility, 4.3 or 4.6. An ES 3.0 request fails ("Could not initialize
   OpenGL / GLES library"; no ANGLE is installed). Maximum texture size
   16384, 4 samples; `KHR_debug`, `ARB_clip_control`, `ARB_buffer_storage`
   and `ARB_copy_image` are absent. `port/fast3d/gfx_sdl2.cpp:404-415` asks
   for 3.0 compatibility and then 4.1 core; `gfx_opengl.cpp:1797-1816` writes
   `#version 410 core`; `glad/glad.h:1-34` is generated for GL 4.1 core. A
   survey of the renderer found no unguarded call past 4.1 and no
   compatibility-only call. No shipped build has run that path: native
   builds get 3.0 compatibility first and the browser uses ES.
4. **Addresses.** A 64-bit build stops if a host address is below 4 GB. A
   macOS arm64 executable has a 4 GB `__PAGEZERO` (`otool -l /bin/ls`), so
   nothing maps below it.
5. **What stops working on macOS as the code is:**
   - `port/fast3d/save_transfer.cpp:141-146` reads `/proc/self/exe` and
     throws; `port/src/main.c:780-781` then returns 1, so the game would
     exit at startup;
   - crash reporting is Windows and Linux only
     (`scripts/port/sentry.cmake:4`, `port/crash/reporting_win.c`,
     `reporting_linux.c`; Linux builds sentry-native with
     `-DSENTRY_BACKEND=native`, `scripts/port/linux_build.py:71`); the plain
     signal handler (`main.c:821-831`) is portable;
   - downloads use WinHTTP or `dlopen("libcurl.so.4")`
     (`port/fast3d/enhanced_fonts_http.cpp:149-160`), else an empty
     transport. macOS has a system `libcurl.4.dylib` (loaded with Python's
     `ctypes`: libcurl 8.7.1);
   - the weapon icon worker is compiled for `_WIN32 || __linux__`
     (`port/fast3d/weapon_worker.cpp:4`, `weapon_cache.cpp:361`);
   - file pickers run zenity or kdialog
     (`port/fast3d/posix_dialog.cpp:51-100`);
   - the data root is the executable's folder, found through
     `/proc/self/exe` with `argv[0]` as the fallback (`main.c:621-639`). An
     absolute `GE_DATA_ROOT` already overrides it on every build that is not
     Windows or the browser (`main.c:627-630`). The ROM is looked for in
     `<root>/Data` (`port/src/romdata.c:17-23`). The AppImage's launcher
     script, not the game, makes the folder and copies four default files
     into it (`scripts/port/linux/AppRun`).
6. **Risks read in the code, not yet run:**
   - the render thread (`port/src/video.c:5570-5669`), on at the shipped 120
     Hz tick, takes the GL context and swaps buffers off the main thread;
   - HiDPI is switched off (`gfx_sdl2.cpp:289-300`). The probe's 320x240
     window had a 640x480 drawable when HiDPI was allowed, so today a Retina
     display would be drawn at half its resolution and scaled up;
   - borderless fullscreen is a display-sized window
     (`gfx_sdl2.cpp:219-243`), which leaves the macOS menu bar and Dock;
   - macOS arm64 pages are 16 KB and a bad access raises SIGBUS where Linux
     raises SIGSEGV (FORK-089); the tree has only run on 4 KB pages.
7. **Tools.** `lp64_boot.py`, `lp64_play.py`, `lp64_equiv.py` and
   `audit_buffers.py` are Python with no container in them. Their `--video`
   modes set `SDL_VIDEODRIVER=offscreen`; the Mac's SDL lists that driver,
   but under it the probe got no GL window for any version, so picture
   checks on the Mac need a real window. There are 46
   `scripts/port/test_*.sh` harnesses; the last count on macOS was 10 of 33,
   during LP64-005 (`native_64bit_lp64_005.md:265`). `package_linux.py`
   reads ELF only; `make_brand_art.py` has no `.icns` output; no workflow
   names macOS (`grep -rn macos .github/` is empty).
8. **Prior art.** Upstream's open pull request murkantor/Project-Midas#95
   changes the same places (`asmsym.h`, `main.c`, `pcsched.c`, `romdata.c`,
   `lv.c`, `spectrum.c`, `gfx_sdl2.cpp`, `CMakeLists.txt`) and reports
   playing on an M4 Pro with macOS 27.2, shipped as an ad-hoc signed
   universal zip.

## Approaches

### Graphics

| Approach | Cost | Verdict |
|---|---|---|
| OpenGL 4.1 core as it is | No new renderer code: the context list, shaders and loader already reach it. Deprecated by Apple; does not carry to tvOS, which has no desktop OpenGL. | **Chosen by the owner.** |
| ANGLE (OpenGL ES 3 over Metal) | The ES 3 path only the browser build uses today; two ANGLE libraries to build, pin, bundle and sign. Not measured: which fork features the ES path lacks, and whether ANGLE builds for tvOS. | Fallback, if Apple's GL has a defect that cannot be worked around or is removed. It is one more entry in the context list; nothing else in this plan changes. |
| A new backend (Metal, or Vulkan through MoltenVK) | About 5,740 lines of GL rewritten behind `struct GfxRenderingAPI` (`port/fast3d/gfx_rendering_api.h:35`), all strict tier. No Vulkan backend exists. | Rejected. |

### Who it is for

| Approach | Cost | Verdict |
|---|---|---|
| Self-build only | No packager, signing or CI. | The early milestones. |
| Ad-hoc signed zip | Players clear the quarantine by hand. | Rejected. |
| Developer ID signed, notarized download | The paid membership, signing secrets in CI, player data outside the app. | **Chosen by the owner.** |

### Order of work

| Approach | Cost | Verdict |
|---|---|---|
| Window first | Every early step is a strict-tier branch. | Rejected. |
| Headless first, then the window | One milestone without a picture. | **Chosen:** it lands on `main` from the Mac and proves the simulation before graphics are in question. |

## Design

### Build

`CMakeLists.txt` gains an `APPLE` branch: arm64 only, 64-bit pointers only,
clang's names for the warning classes, the same `-Werror=` pointer checks
and `-ffp-contract=off` as the 64-bit Linux build. Each of the six compile
causes is fixed so the other builds compile the lines they compile today.
Fixes in upstream-owned files (`include/PR/os.h`, `src/game/*.c`) are the
smallest that work. `port_weapon_images.c` is strict tier, so the section
names are fixed in `asmsym.h`. Where a renderer file fails to compile, a fix
outside `port/fast3d/` (an include path, a flag) is preferred to an edit
inside it.

### Addresses and timing

`port_lp64.c` learns the executable's range from dyld. The frame pacing
gets a macOS absolute sleep in place of `clock_nanosleep`. The crash handler
and the harnesses treat SIGBUS as they treat SIGSEGV. Anything that assumed
a 4 KB page is found by running the play sets and the sanitizer build, not
by reading.

### Maths

The comparison build replaces `tanf`, `atanf` and `cosf` with in-tree
versions (`port/src/port_compare_math.c`); the others were swept only on
glibc (`scripts/port/lp64_libm_sweep.c`). MAC-001 runs the sweep on macOS,
and a function that differs there joins the comparison build's in-tree set.
A shipped build keeps the system's maths. The sweep found three, `sinf`,
`expf` and `powf`; MAC-001's decision 3 (accepted 2026-11-27) takes them
from Arm's optimized-routines under its MIT licence, pinned to glibc's
hashes so that the Linux comparison streams do not move, with a notice
entry, in comparison builds only. As built they are not glibc's bits on
every input: glibc fuses multiply-adds on aarch64 and on x86_64 with FMA,
the comparison build never does, and the two differ by one unit in the
last place on a handful of inputs that no comparison case reaches
(FORK-093 has the counts). The owner accepted them as built on
2026-11-27; this is not reopened.

### Landing

**Superseded on 2026-12-20.** With the gallery gate retired (FORK-022),
every change lands on `main` from the Mac and `macos/strict` is no longer
used. What follows is the decision as it stood.

Changes outside the strict tier land on `main` from the Mac. Strict-tier
changes are committed on one branch, `macos/strict`, pushed to `origin`
and kept current by merging `main` into it, never rebased (the owner's
decision of 2026-11-28, MAC-002's decision 2: a pushed branch that is
rebased needs a force push, which `AGENTS.md` bars; this replaces "kept
rebased on `main`"). The window,
picture and platform checks run at that branch's tip, and later milestones
may be worked there before it lands. The owner lands it from the laptop when
a session allows: at least once before MAC-006's release, expected after
MAC-002 and after MAC-003. A milestone closes only when its strict-tier part
is on `main`, and the plan closes with nothing left on the branch.

Every edit under `port/fast3d/` is either compiled only on macOS or shown to
leave the Windows build's behaviour as it is. An edit that can be neither
also owes the laptop session the before-and-after benchmark `AGENTS.md`
asks for.

### Window and picture

SDL2 with Apple's OpenGL 4.1 core, through the context list as it is. On
macOS the window allows HiDPI and the framebuffer is sized from the
drawable, so a Retina display is drawn at its own resolution. Fullscreen
uses SDL's desktop fullscreen, which hides the menu bar and Dock. The render
thread is kept if a run at 120 Hz with resizing, fullscreen changes and a
display change shows no fault; if it cannot be made sound, macOS runs
without it and the status table records the measured cost. Sound
(`port/src/audio_pc.c:767-853`, SDL's queue at 22,050 Hz stereo) and input
are SDL's, unchanged.

### Player data

Run from an app bundle, the game's root is
`~/Library/Application Support/Iron Sights` (the ROM in `Data` there, saves,
`midas.ini`, logs), as the AppImage uses its own folder (FORK-031). Run from
a build tree it stays beside the executable. `GE_DATA_ROOT` overrides both.
With no ROM, the message box names the folder and the game offers to show it
in Finder.

The game itself makes the folder and copies the packaged defaults on first
run, since an app bundle has no launcher script. It refreshes
`shaders_base.txt` when the packaged one is newer, so it does not repeat the
AppImage's seed-once defect the 64-bit plan keeps deferred. The folder's
path has a space in it, which no Linux package's has; every path the game
hands to a helper process is checked for that.

### Platform features

Downloads load the system `libcurl.4.dylib`. The weapon icon worker takes
the Linux path. File pickers keep the helper-process shape of
`posix_dialog.cpp`, with `/usr/bin/osascript` as the helper.
`save_transfer.cpp` finds the executable through the system call for it.
The four defects the 64-bit plan's final review recorded in
`save_transfer.cpp` and `posix_dialog.cpp`
([its hand-over](native_64bit_plan.md#after-the-64-bit-plan)) are fixed in
the same landing, since it edits both files.

### Package

`Iron Sights.app` holds the executable, SDL2 built from the pinned 2.30.11
source the Linux packages use (`scripts/port/linux_build.py:20-21`;
*2.32.10 for macOS since MAC-004's decision 2, 2026-12-07*), the
shader list and notices, an `.icns` that `make_brand_art.py` generates
(with `brand-art.sha256`), and an `Info.plist` filled from the build
information. A `package_macos.py` beside `package_linux.py` builds it,
checks it (arm64 only, links only system and bundled libraries, never a
comparison build, no ROM-derived file), and writes
`Iron-Sights-macos-arm64.dmg` with its sums and build-information files.

*What MAC-003 leaves for the package (2026-12-06).* The game recognises a
bundle by its own path (`<x>.app/Contents/MacOS/<name>`) and copies four
defaults from `Contents/Resources/`: `gamecontrollerdb.txt`,
`gamecontrollerdefault.txt`, `midas_ini_help.txt` and
`Data/shaders_base.txt` (`portMacSeedDefaults`); a file added there
joins that function, the platform check's stand-in bundle and the
packager's list together. The stand-in bundle that
`macos_platform.py bundle` makes is a folder for checks, not a product:
it has no `Info.plist`, icon, SDL2 or signature. The platform check tells
a video build from a headless one by whether `otool -L` names `libSDL2`,
and watches only a video build for a Dock icon: a statically linked SDL2
would be taken for headless and go unwatched, so the packager's choice of
linking decides whether that check needs another test. A bundled game
whose player's folder cannot be named plays from the bundle's
`Contents/MacOS/` and logs it (MAC-003's open items): with a signed
bundle its writes there would break the signature, and MAC-004's plan
decides whether the game refuses that case instead.
*As MAC-004 decided it (2026-12-07):* SDL2 is a library in
`Contents/Frameworks` (decision 3), so the platform check still reads the
packaged game as a video build and watches it; the bundle is ad hoc
signed under `io.github.prizz.iron-sights`; every macOS tree is built for
macOS 26.0 (decision 4; MAC-006's decision 1 lowers it to 11.0); and a bundled game that cannot use the player's
folder shows a box and exits with status 4 (decision 5). The image is
written with `hdiutil create -srcfolder`. See "The package" in
[the macOS guide](macos.md).

### Crash reporting

`scripts/port/sentry.cmake` and `port/crash/` gain macOS, with the consent
flow as it is and symbols uploaded as on the other platforms. A macOS list
of crash cases runs on the real package: the cases of
`scripts/port/test_sentry_linux.py` that are not about the AppImage or the
Steam Deck zip, and one for the app bundle.

### Signing and release

The app, its SDL2 and any crash handler are signed with the owner's
Developer ID under the hardened runtime, notarized and stapled. From
MAC-001 a `macos-arm64-tests` job on GitHub's Apple Silicon runner builds
and checks the headless tree without a ROM (MAC-001's decision 4). A
`macos-arm64` job in `.github/workflows/windows-release.yml` on GitHub's
Apple Silicon runner builds, packages, signs and notarizes on a push to
`main`, and the release attaches and attests the download like the others.
The `publish` job needs neither macOS job: a red test job, a signing or
notarization failure, or an Apple outage, fails the workflow run visibly
but never holds back the Windows and Linux packages. Secrets live in
GitHub, never in the repository.

## Verification

Each item names what it proves. All game runs are on the Mac, with the ROM
through `GE_ROM`; their output is ROM-derived and stays out of Git.

1. **It compiles under the 64-bit rules.** A headless macOS tree (MAC-001)
   and a video one (MAC-002) pass `lp64_diagnostics.py gate`, and the
   narrowing and unprototyped checks run on them. This is the 64-bit plan's
   hand-over item "the aarch64 gate on macOS clang".
2. **It boots.** `lp64_boot.py --expect-run --frames 600` prints `OK: ran
   600 frames`, and the log has `ge: lp64: address space OK`.
3. **It plays.** `lp64_play.py run --set
   demos,stages,stops,menus,tours,attract` and `audit_buffers.py
   --mission-smoke` (20 of 20), headless (MAC-001), then in a window
   (MAC-002).
4. **It is the same game.** `lp64_equiv.py run` on a macOS comparison build:
   38 of 38 cases ran and agree with themselves, and `compare --streams sim`
   against the aarch64 Linux comparison build passes. A difference is listed
   in `lp64_equiv_expected.txt` with its first tick and cause, and with no
   hash pin unless the owner allows one for it.
5. **Memory is sound.** A clang sanitizer build (`GE_SANITIZE`) runs the
   boot check and the play sets with no report.
6. **It draws the same.** The picture digest (`CASE.gfx`) of a macOS video
   comparison build against the aarch64 Linux one is equal, or each
   difference is explained. Screenshots (`GE_SHOT`) of the cases are
   reviewed by eye.
7. **It sounds right.** The `sound` set's recordings pass on macOS.
8. **The harnesses hold.** Each of the 46 `scripts/port/test_*.sh` passes on
   macOS at 64 bits or is named with its reason.
9. **The other builds did not change.** CI passes, and the x86_64 and
   aarch64 Linux play sets and comparison pass again after each milestone
   that touches shared code. The 32-bit Windows program is unchanged or
   every changed function is named.
10. **It costs what it should.** A change to per-frame work gets the smoke
    benchmark and profile `AGENTS.md` asks for, and the late-load audit runs
    on macOS for the stages.
11. **The package is the game.** The packaged app boots, runs the mission
    smoke with its data in a folder whose path has a space, and sends the
    macOS crash cases.
12. **A player can open it.** `spctl` and `stapler validate` pass on CI's
    output, and the owner downloads the release in a browser and opens it
    with a double click.
13. **A person played it.** The owner plays a mission to its end with a
    gamepad and with mouse-look, in a window and fullscreen, on the built-in
    display and an external one. The session's log goes through
    `lp64_play.py peaks --budget scripts/port/lp64_budgets.txt`; a pool past
    half its size is a finding for the owner, not a pool this plan resizes.

### What no item above exercises

The cases most likely to meet a player that the list does not run. Each
milestone plan gives its own a check or records why not.

- The app is opened from the mounted disk image or the Downloads folder,
  where macOS runs it from a read-only, randomised path (MAC-004).
  *Checked in MAC-004: the package check runs the app from the attached
  image, and the owner ran a downloaded copy (2026-12-07).*
- The Mac sleeps and wakes, or a display is unplugged, while the game holds
  its GL context (MAC-002).
- The sound device changes during play, such as headphones connecting
  (MAC-002).
- A campaign save and `midas.ini` copied from a Windows install into the
  player's folder (MAC-003).
- A user name or folder with non-ASCII characters in the data root's path
  (MAC-003).

## Working machine

The owner's Apple Silicon Mac, as in the 64-bit plan, now running the game
itself as well as its containers.

- **Native macOS** is the build under test: Apple clang, the Mac's GPU, a
  real window. No Linux-only tool (`lp64_env.py`, the Docker images) is
  needed to build or run it.
- **The Linux containers** still supply the reference: the aarch64
  comparison build runs natively in its container and is what the macOS
  build is compared with; x86_64 runs under Rosetta 2.
- **The owner's Windows laptop** regenerates the gallery and lands the
  strict-tier branch.
- **CI** has no ROM and no GPU; from MAC-001 its Apple Silicon runner
  builds and checks the headless tree, and from MAC-006 it packages and
  signs.

## Milestones

Each milestone gets its own detailed plan before it starts, accepted by the
owner, as LP64-003 to LP64-007 did.

1. **MAC-001 Headless on Apple clang.** The `APPLE` branch, the six compile
   causes, the executable's range, the sleep, SIGBUS, the maths sweep, the
   harnesses and the gate on clang. No strict-tier file. Done when, on
   `main`, a headless 64-bit macOS tree builds with Apple clang and passes
   verification 2, 4, 5 and 8 and the headless halves of 1 and 3, and
   verification 9 holds. *Planned on 2026-11-27 in
   [its plan](macos_mac_001.md) and accepted by the owner the same day
   with its seven decisions. They read the done condition so: verification
   5 means no sanitizer report under the checks its decision 2 names;
   verification 4 means all 38 simulation streams identical to aarch64
   Linux's, with no line in the expected file; verification 8 means 44
   harnesses pass and `test_web_touch` and `test_xwayland_pointer` are
   skipped by name. They also bring the first macOS CI job, a build and
   test of the headless tree, forward from MAC-006.* *Done on 2026-11-27; the
   status table has what ran.*
2. **MAC-002 Window, picture, sound and input.** The video tree builds and
   links SDL2 and Apple's OpenGL; the executable is found without
   `/proc/self/exe`, so the game starts; Retina resolution, desktop
   fullscreen, the render thread decision; the `--video` tools run in a real
   window. Done when the video halves of verification 1 and 3, and 6, 7, 10
   and 13 hold at the strict branch's tip, verification 9 holds, and the
   branch is on `main` through the laptop. *Planned on 2026-11-27 in
   [its plan](macos_mac_002.md). The owner accepted its five
   recommendations on 2026-11-28 ("Accept all five"): the automated runs
   use a real window that is never shown, with one visible pass of the
   missions and the owner's session for the shown one; the strict branch
   is merged, never rebased; Retina is always on except in a run with
   `GE_WINDOW` set, with no new setting; the screenshot row buffer is
   fixed for every build on the branch; and the cost figures are a first
   macOS baseline. These are not reopened.*
3. **MAC-003 Platform features.** The player's folder and its first-run
   defaults, the no-ROM message, downloads, the weapon icon worker, the file
   pickers, the four recorded defects. Done when each works on macOS from a
   data root whose path has a space, verification 9 holds, and the branch is
   on `main` through the laptop. *Planned on 2026-12-05 in
   [its plan](macos_mac_003.md). The owner accepted its four
   recommendations the same day ("I accept all four"): build it without
   waiting for MAC-002's landing (overtaken that day: the laptop landed
   MAC-002 before any task started, so MAC-003 gets a laptop session of
   its own); the file pickers as the system's own panels called from C,
   in place of the drafting call below for `osascript`; the About
   dialog's platform line in every build; and, of the four things
   MAC-002's row hands on, the two that are macOS-only. These are not
   reopened.* *Built on 2026-12-05 and 2026-12-06: ready for the laptop;
   the status table has what ran and what waits.*
4. **MAC-004 App bundle and packager.** `Iron Sights.app`, the generated
   `.icns`, the pinned SDL2 build, `package_macos.py` and its checks, an
   ad-hoc signature for local use. Done when the packaged app passes
   verification 11 without the crash cases. *Planned on 2026-12-07 in
   [its plan](macos_mac_004.md). The owner accepted its six
   recommendations the same day ("Accept all six"): the identifier
   `io.github.prizz.iron-sights`; SDL2 2.32.10 pinned
   for macOS; SDL2 as a library in the bundle; every macOS tree built
   for macOS 26.0; a box in place of playing from inside the bundle; and
   CI's unsigned image kept as a workflow artifact. Nothing is built.*
5. **MAC-005 Crash reporting.** Sentry on macOS and its symbols. Done when
   the packaged app sends the macOS crash cases of verification 11.
   *Planned on 2026-12-07 in [its plan](macos_mac_005.md) and accepted
   by the owner the same day with its five recommendations ("Accept all
   five"): the `native` backend the other platforms ship; one adapter
   for Linux and macOS; symbols uploaded from CI on every push to
   `main`; macro-only path maps, so that the dSYM keeps the absolute
   source paths `sentry-cli` needs; and the crash cases on every CI run.
   Built on 2026-12-07, and done the same day when the owner's list
   passed.*
6. **MAC-006 Signing, release and hand-over.** Developer ID signing,
   notarization, the `macos-arm64` CI job (the packaging one; MAC-001
   adds the test job), the release, a developer guide
   beside `linux_64bit.md`, the README's download, and the Apple TV
   hand-over. Done when one push to `main` publishes the notarized download
   beside the other packages, attested; verification 12 holds; nothing is
   left on the strict branch; and the status table says Done with the
   hand-over written.
7. **MAC-007 HDR Output.** *Added on 2026-12-11, after the plan closed, at
   the owner's asking.* Graphics > HDR Output and its key on the Mac, shown
   through the window's own float OpenGL surface with the system's extended
   range switched on for it (FORK-082 has the design and what was measured
   for it). No Metal. Done when a Mac with a display that has headroom
   shows graded highlights above white with HDR Output on, a game with it
   off draws and costs what it did, the checks in FORK-082 pass, and its
   strict-tier files are on `main` from the laptop. *As built, only a game
   launched with HDR Output saved on has the float surface, so the second
   condition holds by construction: see the decision below.*

Every milestone leaves the 32-bit, web and 64-bit Linux builds passing their
existing checks, updates `FORK_CHANGES.md` with each change, and updates the
status table before handing off.

## Decisions

Owner's decisions:

- The first macOS build is a Developer ID signed, notarized download
  (2026-11-26). Self-build on the owner's Mac comes first, as the early
  milestones.
- Graphics are OpenGL 4.1 core as it is (2026-11-26). ANGLE over Metal is
  the fallback, and the choice of Apple TV's graphics stays with that
  project.
- Six milestones, Apple Silicon only (2026-11-26).
- The design, with the calls below (2026-11-27).
- MAC-001's plan with all seven of its recommendations (2026-11-27,
  "Accept all seven"); [its plan](macos_mac_001.md) lists them with the
  alternatives not taken. Four reach beyond that milestone: a clang
  sanitizer build switches off `array-bounds`, `object-size` and
  `float-cast-overflow` by name, and `pointer-overflow` for `model.c`,
  rather than editing the upstream and strict-tier lines they fire on; the
  comparison build's `sinf`, `expf` and `powf` are Arm's MIT-licensed
  routines, third-party code that no shipped build compiles; a macOS job
  builds and tests in CI from MAC-001 and holds back no release; and no
  harness runs a 32-bit half on macOS.
- The render thread stays on for macOS (2026-12-05, "Keep it on"), as it
  is on Windows and Linux at the shipped 120 Hz tick. MAC-002 measured it
  and the owner had played the build that day: paced at 120 Hz both ways
  hold the display's rate, with the main thread idle 96 to 98% of the
  time with the thread and 3 to 7% without it; unpaced, the thread costs
  5 to 11% of the average on this Mac (FORK-093, Tasks 8 and 9).
  `GE_RENDERTHREAD=0` still turns it off for a run.
- MAC-003's plan with all four of its recommendations (2026-12-05, "I
  accept all four"); [its plan](macos_mac_003.md) lists them with the
  alternatives not taken. Three reach beyond that milestone: the file
  pickers are AppKit's own panels, called from C through `objc_msgSend`
  in a file outside the strict tier, which corrects the drafting call
  below for `osascript` (it returns to the owner if the panel cannot be
  made sound over the fullscreen game); the About dialog of every build
  names its platform and processor, which answers the question the
  64-bit plan left; and of the four things MAC-002 handed on, the two
  that change shipped builds stay open with the owner (Baked Lighting's
  tree build depends on the host's sort on Windows and Linux; frames
  are uneven at `tickhz=60` on a 120 Hz display with vsync on). Its
  first, to build MAC-003 on the branch without waiting for MAC-002's
  landing, was overtaken the same day by that landing.

- MAC-004's plan with all six of its recommendations (2026-12-07,
  "Accept all six"); [its plan](macos_mac_004.md) lists them with the
  alternatives not taken. Four reach beyond that milestone: SDL2 for
  macOS is 2.32.10, built from its source archive by hash, which
  corrects the drafting call below for 2.30.11 (every macOS check and
  both of the owner's sessions ran with 2.32.10; it returns to the owner
  if that archive does not build); every macOS tree is built for macOS
  26.0, which answers "the deployment target" under "Left to the
  builder" and leaves MAC-006's question of what the download claims
  open; a bundled game that cannot use the player's folder shows a box
  and quits instead of playing from inside its bundle; and CI's
  `macos-arm64-tests` job packages on every push and keeps the unsigned
  image as a workflow artifact, never on a release, until MAC-006. The
  bundle identifier is `io.github.prizz.iron-sights` (the owner, 2026-12-07,
  "Use the GitHub fallback").

- MAC-005's plan with all five of its recommendations (2026-12-07,
  "Accept all five"); [its plan](macos_mac_005.md) lists them with the
  alternatives not taken. Three reach beyond that milestone: Linux and
  macOS share one crash adapter, `port/crash/reporting_posix.c`, read
  through `MIDAS_POSIX_CRASH` in place of `MIDAS_LINUX_CRASH`; the macOS
  release tree maps only macros (`-fmacro-prefix-map`), which corrects
  MAC-004's `-ffile-prefix-map` so that the unshipped dSYM keeps
  absolute source paths while the shipped game still names none; and
  CI uploads the macOS debug files on every push to `main` from then
  on, before any macOS release. The sentry-native backend on macOS,
  which "Left to the builder" names, is `native`, the one Windows and
  Linux ship.

- MAC-006's plan (2026-12-07, "I accept all 6 except, can we widen our
  supported macOS versions to allow for decently older versions of mac,
  whatever is reasonable, say, perhaps up to 5 to 10 years old mac os /
  OSX versions?"); [its plan](macos_mac_006.md) lists the six with the
  alternatives not taken. Decisions 2 to 6 as recommended: the app and
  the image each notarized and stapled; 30 minutes for each submission;
  `publish` needs the macOS job; no in-game updater on macOS in this
  milestone; the release guide in `macos.md`. Decision 1, the question
  below, answered by the owner's words: the download supports macOS 11
  Big Sur and later, the oldest macOS an Apple Silicon Mac runs, which
  replaces MAC-004's 26.0 for every macOS tree (MAC-006's Task 0). It
  built with no availability warning; CI runs the package on the oldest
  arm64 runner image, `macos-15` (`macos-14` was retired on 2 November
  2026), and 11 to 14 are checked by the
  compiler and linker only. Older than 11 would need Intel, which "Six
  milestones, Apple Silicon only" leaves out.
- HDR Output on the Mac (2026-12-11, "Plan it", then the plan accepted the
  same day), which had been a non-goal. Its picture goes through the
  window's own float OpenGL surface (`SDL_GL_FLOATBUFFERS` and the view's
  `wantsExtendedDynamicRangeOpenGLSurface`), measured on the owner's Mac
  before the plan was written. A Metal layer over a shared IOSurface is the
  fallback and comes back to the owner before it is built; it would be a
  presenter, not the Metal backend rejected under "Approaches". The two
  Windows sliders, HDR Peak Brightness and HDR Paper White, stay off the
  Mac: macOS sets white by the screen's brightness and gives the headroom
  above it. A call made in drafting, which the owner can still correct.
  The owner corrected half of it on 2026-12-12, after seeing no
  difference on Dam and a slight one on Surface: the Mac has a slider of
  its own, HDR Brightness, the share of the screen's headroom the whole
  picture takes (HUD and menus too, the owner's choice over the 3D scene
  alone), 75% by default, the value the owner stopped at playing Surface
  the same day. The two in nits
  stay Windows'.
  Two things the accepted plan said changed in the building, both inside
  what it allowed. The switch is the layer's
  `wantsExtendedDynamicRangeContent`, because the view's is read only when
  its surface is first made (measured). And the float surface is asked for
  only when HDR Output is saved on at launch, by the plan's own rule ("a
  cost beyond the runs' range, or a changed picture"): with anti-aliasing
  off the game draws straight into the window, and a float buffer there
  changed pictures by up to 3 levels in 255. HDR Output turned on in play
  therefore says it starts with the next launch. The plan's file names
  changed too: the presenter's six functions are in `gfx_sdl2.cpp`, with
  the window they act on, and the AppKit calls in a file of their own,
  `port/src/port_macos_edr.c`, the panel file being near its 500 lines.

Calls made in drafting, which the owner accepted with the design and can
still correct:

- Headless first.
- Strict-tier work sits on one branch that later milestones may build on,
  expected to land twice (after MAC-002 and after MAC-003); a milestone
  closes when its strict-tier part is on `main`.
- Player data is in `~/Library/Application Support/Iron Sights` when the
  game runs from a bundle, and the game, not a launcher script, makes that
  folder and copies the packaged defaults.
- The same features as the Linux 64-bit packages; no HDR, suspend points or
  profiler. *Corrected by the owner on 2026-12-11 for HDR: HDR Output on
  the Mac is MAC-007.*
- The download is a disk image, `Iron-Sights-macos-arm64.dmg`.
- CI signs and notarizes; the owner creates the certificate and key.
- A macOS signing or notarization failure does not hold back the Windows
  and Linux release.
- SDL2 is the 2.30.11 the Linux packages pin. *Corrected by the owner
  on 2026-12-07 (MAC-004's decision 2): 2.32.10 for macOS, the version
  its checks ran with; the Linux and Windows packages keep 2.30.11.*
- File pickers go through `osascript`, not a new Objective-C file.
  *Corrected by the owner on 2026-12-05 (MAC-003's decision 2): AppKit's
  panels from C, still with no Objective-C file.*
- MAC-003 also fixes the four recorded strict-tier defects in the two files
  it edits.
- The macOS build joins the comparison as a fourth build, compared with
  aarch64 Linux; its expected-difference lines carry no hash pin.
- A maths function that differs on macOS joins the comparison build's
  in-tree set; shipped maths is untouched.
- The plan lives here, with the status table below, a pointer from
  `AGENTS.md` and a `FORK_CHANGES.md` entry (FORK-093).

## Left to the builder

- How each compile cause is fixed, and the dyld and sleep calls used.
- Where macOS build trees live under `build/`.
- How the `--video` tools run in a real window on the Mac.
- Whether the context list starts at its core entry on macOS.
- The sentry-native backend on macOS and how its symbols are made.
- The deployment target: the oldest macOS a check can run on (the Mac and
  GitHub's runners); nothing older is claimed.
- Whether `lp64_lto.py` has a clang equivalent; if not, the GCC check in the
  containers stays the check (the 64-bit plan's hand-over item).
- Whether `bench.py` and `late_load_audit.py` run on macOS as they are.
- The app menu and keyboard conventions (Command-Q, fullscreen).

## Needed from the owner

- **Now:** start the Apple Developer Program enrolment. It can take days,
  and the plan cannot close without it.
- **Before MAC-004:** the app's bundle identifier. It goes in `Info.plist`
  and names the app to macOS (its signature, permissions and preferences),
  so it should not change after a release. *Given on 2026-12-07:
  `io.github.prizz.iron-sights` ("Use the GitHub fallback").*
- **Before MAC-006:** a Developer ID Application certificate and a
  notarization key, stored as GitHub secrets.
- **After MAC-002 and MAC-003:** a laptop session each, to regenerate the
  gallery and land the branch. The first also inherits the gallery review
  the 64-bit plan left pending (item 4 of its hand-over's laptop list).
  *The first came on 2026-12-05 (FORK-093, Task 13, "The laptop's
  session"); no image cell changed. MAC-003's came on 2026-12-06
  (FORK-093, "The laptop's session for MAC-003"): no image cell changed
  again, and its list's four checks on Windows and in WSL were made as
  far as they go without a person at the dialogs, the hand-over in
  [MAC-003's plan](macos_mac_003.md), Task 11, saying which.*
- **Since 2026-12-07:** one more laptop session, for one commit on
  `macos/strict` made after MAC-003 closed (99cc8ea, the weapon icon
  worker's log kept on Linux and macOS; FORK-019). Merge `origin/main`
  into the branch, regenerate the gallery there (the file draws nothing,
  so no image should change), fast-forward `main` and push. Until then
  `main` lacks it: a Linux or macOS game keeps no
  `last-preparation.log`, as before. *It came on 2026-12-07 (FORK-093,
  "The laptop's session for 99cc8ea"): no image cell changed, and
  nothing is left on the branch that `main` lacks.*
- **After MAC-003's build:** the owner's list in MAC-003's plan, Task 11,
  Step 4: about 20 minutes at the Mac with the stand-in bundle, including
  the Enhanced font and HD texture downloads, which only the owner
  starts. And a word on the open items that plan's "Decisions for the
  owner" ends with, if any should change (among them: a Mac's
  `midas.ini` binds are not read on Windows or Linux). *The list was
  through on 2026-12-07, with one fault found and fixed that day (the
  wheel with Shift held; FORK-093, "MAC-003 done"). The open items stay
  open: the owner has said nothing on them.*
- **During MAC-002:** the play session of verification 13. *Done on
  2026-12-05 (FORK-093, "After the owner's session").*

Questions the milestone plans bring to the owner:

- MAC-002: whether the render thread stays on macOS, once measured.
  *Measured on 2026-11-28 and put to the owner with the play session
  (MAC-002's plan, Task 13, "The render thread's question"). Answered on
  2026-12-05: it stays on (the decisions above).*
- MAC-003: whether the About dialog names the platform and architecture.
  The 64-bit plan left it because `about.cpp` is strict tier, and MAC-003 is
  its cheapest landing. *Answered on 2026-12-05 (decision 3 of
  [MAC-003's plan](macos_mac_003.md)): every build names both.*
- MAC-006: the oldest macOS the download claims to support. *Answered
  on 2026-12-07 (decision 1 of [MAC-006's plan](macos_mac_006.md)):
  macOS 11 Big Sur, the oldest an Apple Silicon Mac runs.*

## Milestone status

Update this table before handing off. Record evidence in the notes; do not
mark a milestone done without it.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004, 2026-12-30), not on
`main`:** the Mac game builds on SDL 3.4.18 in place of SDL2, passes its
checks hidden, is packaged and checked but not published, and was played by
the owner with no fault reported. The milestones below describe `main`.
[UPS-004's plan](upstream_1_1_0_ups_004.md) has the record.

| ID | Status | Notes |
|---|---|---|
| MAC-001 | Done (2026-11-27) | [Its plan](macos_mac_001.md), accepted with all seven recommendations, was carried out in eleven tasks on `main`; FORK-093 has each task's record and [the macOS guide](macos.md) the commands. At the close, on the owner's Mac (macOS 27.2.1, M4 Max, Apple clang 21.0.0): the headless 64-bit tree builds with no compiler warning and `OK: 705 weak references, 0 strong`; gate 361 files, 0 failed; clang's narrowing check `OK: 33 narrowings in 19 files, all allowed`; 600 frames; 20 of 20 missions; the play sets 117 of 117 with 291 pool and stage pairs within budget and 14 of 14 demo traces identical to i686's; the sanitizer build 600 frames, 20 of 20 and 117 of 117 at three times the frames with no report under decision 2's checks; all 38 simulation streams identical to aarch64 Linux's with no line added to the expected file (the comparison build takes Arm's `sinf`, `expf` and `powf`, decision 3); 46 harnesses pass and `test_web_touch` and `test_xwayland_pointer` skip by name. The `macos-arm64-tests` CI job builds and checks the headless tree on GitHub's `macos-26` runner without a ROM. The 32-bit Windows program is unchanged and the Linux gate and aarch64 boot pass. No strict-tier file was edited. **For MAC-002:** a macOS video tree now fails in 7 of 396 steps, all in the renderer (`port/fast3d/about.cpp`, `gfx_cc.cpp`, `gfx_opengl.cpp`, `gfx_pc.cpp`, `gfx_shiny.cpp`, `weapon_cache.cpp`, `hd_textures.cpp`): the game's `include/math.h` is found in front of libc++'s; the link line is still Linux's. Three sanitizer sites are in strict-tier files and stay switched off by name until fixed there (`src/game/gunfire.c:5455` by the compiler's numbering, `src/game/model.c:5959`, `src/game/bondview2.c:5505`). Two defects in debug traces are recorded, not fixed (`src/game/lightfixture.c:160-161`, `src/game/prop.c:839`). Of the 705 undefined weak references three are video-only functions. `lp64_pointer_types.py` misreads `offsetof` on GCC trees (FORK-093, Task 6's correction). |
| MAC-002 | Done (2026-12-05): landed on `main` from the laptop and checked there on the Mac. The owner's session is done and the render thread stays on | **The Mac's check on `main` (2026-12-05), at 14ca8a2,** the commit the laptop landed, which differs from the branch's checked tip 63664e2 in documentation and the gallery's manifest only: the video tree built from the main checkout with `OK: 702 weak references, 0 strong`, gate 425 files, 0 failed, `OK: 33 narrowings in 19 files, all allowed`; 20 of 20 missions in hidden windows; the headless tree `OK: 705 weak references, 0 strong` and `OK: ran 600 frames`; `macos_harnesses: 52 passed, 2 skipped by name, 0 failed`. The comparison against aarch64 Linux, the Linux gates and the Windows comparison were not rerun, since no source file differs from the tip they ran at; CI passed every job at 14ca8a2. **The laptop's session (2026-12-05), at the branch's tip 63664e2, which held `main` at e02893d:** the hand gallery regenerated on the branch with 108 cases verified in both passes and no image cell changed (only the manifest's fingerprints), so there was nothing to review; the smoke benchmark for the screenshot's rows, the one change every build compiles (decision 4), `main` before against the branch after, shows no frame-rate or render-time change beyond the runs' own range in Cradle, Dam and four-player Temple under both presets, and the browser build's Render ms none beyond its passes' spread (FORK-093, Task 13, "The laptop's session", has the figures and the profile); the 64-bit gate passes at the tip; `main` was fast-forwarded to the branch and pushed. The owner played the branch's build on 2026-12-05: "the game works very well", with one fault, the system's arrow drawn over the game, fixed that day on `main` (macOS 27 ignores SDL's invisible cursor once the mouse moves, so the game sets the window server's hide count as well, all over the screen in fullscreen by the owner's choice; FORK-093, "After the owner's session"). [Its plan](macos_mac_002.md) was carried out in its 13 tasks; FORK-093 ("MAC-002 as built") has each task's record and [the macOS guide](macos.md) the commands. Files outside the strict tier went to `main` as they were made; the strict-tier half was made on the branch `macos/strict` on `origin`, merged with `main` and never rebased, and until the laptop landed it `main` alone neither built nor started a macOS video game. At the branch's tip on the owner's Mac (macOS 27.2.1, M4 Max, Apple clang 21.0.0, Homebrew SDL2 2.32.10), every automated run in a hidden window: the video tree builds with no compiler warning and `OK: 702 weak references, 0 strong`; gate 398 files, 0 failed; `OK: 33 narrowings in 19 files, all allowed` (verification 1); 20 of 20 missions, and the play sets `OK: 119 of 119 cases` with 318 pool and stage pairs within budget (verification 3); a macOS comparison build against the aarch64 Linux one of the same commit, under the default profile and with every fork option on: `sim` 38, `gfx` 38 and `snd` 24 streams identical, no `a64:mac` line written (verification 6; 11 picture digests differed under `--profile all` until Baked Lighting's tree build stopped depending on the host's `qsort`, fixed on `main` for macOS); the two recordings of the `sound` set pass, and CoreAudio's default device opens (verification 7); the sanitizer build 20 of 20 and `OK: 117 of 117 cases` at three times the frames with no report. Verification 10, a first baseline (decision 5): at the shipped 120 Hz tick the game holds 117 to 121 pictures a second; the smoke benchmark shown at 1,280x720 gives 379, 583 and 394 pictures a second, Retina costs 13 to 24% of that (at most about 1 ms of render a frame), and the late-load audit of all 26 stages finds no kind of late load that Linux lacks. Verification 9: the aarch64 video play sets `OK: 117 of 117`, the x86_64 play sets `OK: 117 of 117`, `x64:a64` `sim` 38 identical, the Linux gates 0 failed; the 32-bit Windows program is identical for every commit on `main`, and for the branch differs in one function, the screenshot (decision 4). Retina is on with no setting (decision 3); Borderless is the system's fullscreen; the render thread is on, window queries stay on the main thread, and a deadlock between its swap and the main thread's join, found by the final review and reproduced 10 times in 60, is fixed. **Nothing waits for the owner:** the play session (verification 13) and the render thread's answer came on 2026-12-05, and the laptop session, whose list is in the plan, Task 13, the same day, as this row's first lines say. **CI:** `main` was red when this was written from other work's commits (FORK-093 names them); the branch's `macos-arm64-tests` job built and gated the video tree on GitHub's runner. **For MAC-003,** found here: a `midas.ini` bind spelled `Left Alt` or `Left GUI` for another platform is not read on a Mac (SDL calls the keys Option and Command there); the window's green button and Control-Command-F go fullscreen without the game knowing; Baked Lighting on the other builds still depends on the host's `qsort`; at `tickhz=60` on a 120 Hz display frames are uneven with vsync on, on any build. |
| MAC-003 | Done (2026-12-07): landed on `main` from the laptop (2026-12-06) and checked there on the Mac that day; the owner's list is through, its one fault fixed | [Its plan](macos_mac_003.md) was carried out in Tasks 1 to 10, and the whole branch has been reviewed; FORK-093 ("MAC-003 as built", and "MAC-003's strict-tier half" for the branch) has what ran for each, and [the macOS guide](macos.md#platform-features) the commands. **Built:** a bundled game keeps its data in `~/Library/Application Support/Iron Sights`, makes that folder and copies the package's four default files before the first frame (Dam's first frame then compiles no shader); the no-ROM box names the `Data` folder and offers Show in Finder; the unwritable-folder message names the folder; the Enhanced font and HD texture downloads use the system's libcurl; the weapon icon worker runs, ends with its game and stays out of the Dock; Export and Import use the system's own panels, called from C through a type-checked message table; About names the platform and processor in every build (decision 3); the four recorded save transfer defects are fixed for Linux and macOS; a `midas.ini` from Windows or Linux is read, other platforms' key names included; the game follows the green button's fullscreen and keeps it across a quit. **Where:** the commits from 5cf7d68 to e89e739 on `main` hold the half outside the strict tier; `macos/strict` holds `main` and adds eight files under `port/fast3d/` (the table in the plan's hand-over), cases (h) to (j) of the platform check and two CI lines. **Checked** (with both halves, in the branch's tree, on the owner's Mac): the video tree `427 files compiled, 0 failed` and `OK: 33 narrowings in 19 files, all allowed`; the headless tree `OK: 705 weak references, 0 strong`, gate `393 files compiled, 0 failed`; `macos_harnesses: 53 passed, 2 skipped by name, 0 failed`; the platform check `macos_platform: OK (13 checks)` with the ROM and `OK (7 checks)` without (10 with the ROM on `main` alone); every box, panel and fullscreen pass the tasks prepared was run visibly, announced, and passed. The whole check at the tip (the plan's Task 11, Step 2): passed on 2026-12-06 (13 platform cases, 20 missions, also under the sanitizers with no report, 119 play cases, every comparison stream identical to aarch64 Linux, the Linux gates and play sets, a Windows program differing only in the About line and the What's New list; figures in FORK-093). **The laptop's session (2026-12-06):** the gallery regenerated on the branch with no image cell changed, and `main` was fast-forwarded to the branch at its tip da2a1a2 with the gallery's commit; no benchmark was owed; of the hand-over's four checks, About's `Platform: Windows i686` was read from the real dialog, the game's zenity argument lists ran against WSL's zenity 4.0.1 (the game itself was not played there), a Windows bind to the Application or a Windows key was found not to survive a restart (as before this milestone; fixed for Windows the same day, FORK-122), and another Resolution is remembered on Windows at SDL's level (FORK-093, "The laptop's session for MAC-003"). **The Mac's check on `main` (2026-12-06), at dbd9978:** both macOS trees rebuilt and gated (`428` and `394 files compiled, 0 failed`), `macos_platform: OK (13 checks)` with the ROM and `OK (7 checks)` without, the 20 missions `PASS`, `macos_harnesses: 54 passed, 2 skipped by name, 0 failed`, the gallery verified (FORK-093, "The Mac's check on `main` for MAC-003"). **The owner's list (2026-12-07):** the owner tested at the Mac and reported one fault, that the weapon could not be changed with the wheel while Shift (Walk) was held; it was fixed that day in 798c7a8 (macOS turns the wheel sideways while Shift is held; FORK-093, "The wheel with Shift held"), and the owner then said all was fine and to mark the row Done. Which of the list's items the owner went through one by one, and a retry of the wheel after the fix, are not recorded. **Left with the owner:** the open items the plan's "Decisions for the owner" ends with. |
| MAC-004 | Done (2026-12-07) | [Its plan](macos_mac_004.md) was written on 2026-12-07 from measurements at `main` 2c1eed9; nothing is built and no source changed. It has eight tasks, none with a strict-tier file, so all of it lands on `main` from the Mac and it needs no laptop session: one deployment target for every macOS tree and a release tree with SDL2 built from a pinned source archive (`macos_build.py`); the `.icns` from `make_brand_art.py`; a bundled game that stops with a box instead of playing from inside its bundle; `package_macos.py`, which makes `Iron Sights.app` from an allow-list, signs it ad hoc and writes `Iron-Sights-macos-arm64.dmg`; a check that plays the 20 missions and the platform cases from the image; the same build, package and no-ROM check in CI's `macos-arm64-tests`; the guide, the rules and a list of about 20 minutes for the owner. **Measured for it** (FORK-093, "MAC-004 planned"): a hand-made bundle with Homebrew's SDL2 beside the game, an `Info.plist` and an ad hoc signature plays hidden, also from a read-only disk image, and writes nothing in itself; trees are built for the building Mac's own macOS (`minos 27.2`), and 26.0 and 11.0 both build; a bundled game that cannot name the player's folder leaves three files in the app and breaks its seal; an image written with `hdiutil makehybrid` fails `codesign` on the bundle, one written with `hdiutil create -srcfolder` passes. **Accepted by the owner on 2026-12-07** ("Accept all six"), with the plan's recommendations: SDL2 2.32.10 pinned for macOS in place of the drafting call for 2.30.11, because the Mac game has only ever run with 2.32.10; SDL2 as a library in the bundle; every macOS tree built for macOS 26.0; a box in place of the bundle-root fallback; CI's unsigned image kept as a 7-day workflow artifact. The bundle identifier is `io.github.prizz.iron-sights` (the owner, 2026-12-07). **Started on 2026-12-07** with the owner's leave to fetch SDL2's source archive and Pillow. **Task 1 done:** every macOS tree built for macOS 26.0, and `macos_build.py` builds the release tree with SDL2 2.32.10 from its pinned source archive. **Task 8 done:** the owner's list passed (2026-12-07). **Task 8, Steps 1 and 2:** the whole check passed at 24bd006 on macOS trees rebuilt from clean, with the package check `OK (6 checks)` and the Windows program identical for every commit; the guide has "The package" and the 64-bit rules the package's rules. **Task 7 done:** CI's `macos-arm64-tests` builds the release tree, packages it, checks it without a ROM (`OK (5 checks)` on the runner, 8 min 16 s for the job) and keeps `macos-arm64-package-unsigned` for 7 days. **Task 6 done:** `package_macos.py check` plays the 20 missions and the platform cases from the attached image and on copies (`package_macos: OK (6 checks)`). **Task 5 done:** the packager writes `Iron-Sights-macos-arm64.dmg` (3.2 MB) with its sums and records, and checks it attached read-only. **Task 4 done:** `package_macos.py` makes `Iron Sights.app` from an allow-list and signs it ad hoc; its first hidden run stayed out of the Dock. **Task 3 done:** a bundled game that cannot use the player's folder shows a box and exits with status 4 instead of playing from inside its bundle; the box's look is on the owner's list. **Task 2 done:** `make_brand_art.py` writes `port/mac/IronSights.icns` (FORK-059, FORK-093). **Done on 2026-12-07:** the owner's list passed, every item, with the image this Mac made at 4171955 and CI's downloaded artifact. Inherits from MAC-003 the notes under "Package" above. |
| MAC-005 | Done (2026-12-07): planned, accepted, built and checked that day, and the owner's list passed | [Its plan](macos_mac_005.md) was drafted on 2026-12-07 from measurements at `main` 8fda5f5; nothing is built and no source changed. It has six tasks, none with a strict-tier file, so all of it lands on `main` from the Mac and it needs no laptop session. **Measured for it** (FORK-093, "MAC-005 planned"): sentry-native 0.17.4 at the pinned commit builds on the Mac with its `native` backend and no warning, and a program with the game's options reports a SIGSEGV to a loopback receiver in 0.13 s, naming its image by the Mach-O UUID its dSYM carries; under the hardened runtime the crash helper needs no entitlement, but library validation refuses an ad hoc signed SDK (MAC-006's to settle); the game's dSYM is usable, but its relative source paths (MAC-004's prefix map) leave `sentry-cli` no game source to bundle. **Accepted by the owner on 2026-12-07** ("Accept all five"), with the plan's recommendations: the `native` backend; one adapter for Linux and macOS; symbols uploaded from CI on every push to `main`; macro-only path maps; the crash cases on every CI run. **Task 1 done (2026-12-07):** `macos_build.py` builds sentry-native 0.17.4 at the pinned commit (native backend, 114 steps, no compiler warning) and puts `libsentry.dylib`, with its bundle install name, and `sentry-crash` beside the release game, with their dSYMs, `include/sentry.h` and `Sentry-LICENSE.txt`, both files `minos 26.0` and linking only CoreFoundation, Security and libSystem; CI caches the SDK's checkout with SDL2's archive. **Task 2 done (2026-12-07):** Linux and macOS share `port/crash/reporting_posix.c` (`MIDAS_POSIX_CRASH`), which differs by platform in four functions; the release game finds `libsentry.dylib` beside itself, and its first macOS crash reached a loopback receiver as one event naming the game's image by its `LC_UUID` with frames inside it, then exited 139 after the game's own backtrace. The Windows code is unchanged, but Linux compiles the refactored adapter (FORK-093, "MAC-005 Task 2"). **Task 3 done (2026-12-07):** the bundle carries `sentry-crash`, `libsentry.dylib`, the SDK's licence and `sentry-build.json`. The packager strips and signs the inner code first, and the package check refuses a debug map that `nm -ap` finds. The image is 3,537,991 bytes, and the package check passed. **Task 4 done (2026-12-07):** the game maps only macro paths, so its dSYM bundles 701 of the tree's sources offline (`sentry_tools.py sources`). The pinned macOS `sentry-cli` checks all three dSYMs usable, and CI checks the sources on every run and uploads the dSYMs on a push to `main`. **Task 5 done (2026-12-07):** `test_sentry_macos.py` runs nine ROM-free crash cases against a loopback receiver, from the attached image and from copies, and refuses to run without that DSN. It passed on the Mac in 6.7 s, and CI runs it on every macOS run. The helper runs as long as the game, which corrected Task 3's record. **Task 6 (2026-12-07):** the whole check at a2c37a4 passed from clean trees, with the Windows program identical and the Linux gates and boot passing, and CI passed on 17d69b1 and a2c37a4. CI's first upload sent the three dSYMs and their source bundles, each `OK`. The guides cover macOS reporting (FORK-093, "MAC-005 as built"). **Owner's list passed (2026-12-07):** the owner ran CI's package of a2c37a4 (build 882), sent one real crash with `--test-crash-reporting`, and said "It passed, the event shows in Sentry" (issue 7887720146; FORK-093, "MAC-005's owner's list"). **Next:** MAC-006, signing, notarization and release. |
| MAC-006 | Done (2026-12-07): planned, accepted, built and checked that day, and the owner's download test passed | [Its plan](macos_mac_006.md) was drafted on 2026-12-07 at `main` 11d83e9 with six decisions for the owner. The paid membership is active. Measured: the bundle signed with one Team ID under the hardened runtime needs no entitlement, and passed the crash cases, the platform cases and the 20 missions (FORK-093, "MAC-006 planned"). **Accepted by the owner on 2026-12-07**, decisions 2 to 6 as recommended and decision 1 widened at the owner's asking to macOS 11 Big Sur, the oldest an Apple Silicon Mac runs: SDL2, the SDK and the release game built at 11.0 with no availability warning and `minos 11.0` on all four Mach-O files, so the plan gained Task 0 (the target, availability warnings as errors, and the package run on CI's `macos-15`, the oldest arm64 image since `macos-14` was retired on 2 November 2026; 11 to 14 are not run). Needs from the owner before Task 3: a Developer ID Application certificate, an App Store Connect API key, a `notarytool` profile on the Mac, five GitHub secrets; and before Task 7 the laptop session for `macos/strict`. **Task 0 (2026-12-07):** every macOS tree is built for 11.0 with unguarded availability an error, and passed the whole macOS check from clean; CI's `macos-arm64-oldest` ran the package on macOS 15.8.2 and passed its no-ROM check and the crash cases (FORK-093, "MAC-006 Task 0"). **Tasks 1 and 2 (2026-12-07):** the packager signs with a keychain identity under the hardened runtime and checks one Team ID throughout, and `notarize_macos.py` notarizes and staples the app and the image (`--notarize`); a package signed with the Apple Development identity passed the package check and the crash cases, and nothing has been submitted to Apple yet (FORK-093, "MAC-006 Tasks 1 and 2"). **Credentials (2026-12-07):** the owner made the Developer ID certificate, the App Store Connect key, the `iron-sights` profile and the five GitHub secrets with `macos_signing_setup.sh`. **Task 3 done (2026-12-07):** the first package signed with the Developer ID was notarized and stapled, app and image, each accepted by Apple in about 25 s; Gatekeeper accepts both and a quarantined copy as notarized, and the image passed the package check and the crash cases (FORK-093, "MAC-006 Task 3"). **Task 4 done (2026-12-07):** on a push to `main` CI imports the certificate into a temporary keychain, notarizes the app and the image (both accepted in 64 s on the runner), checks the notarized package and keeps it as `macos-arm64-player-package` (FORK-093, "MAC-006 Task 4"). **Task 5 (2026-12-07):** the `publish` job waits for the Mac package and releases the notarized image with its sums, build info and inputs; the README, the image's note and the crash-reporting guide say so (FORK-093, "MAC-006 Task 5"); release `build-596.1-6df976a9405b` (run 47965875352) is the first to carry it, attested with the others. **Task 6 (2026-12-07):** [the macOS guide](macos.md#making-a-release) gained "Making a release" (the credentials, signing on the Mac, CI and the release, renewal and leaks), and [the Apple TV hand-over](apple_tv_handover.md) says what a tvOS build inherits, what it does not (OpenGL, the ROM's way in, the remote, App Store signing, helper processes, AppKit and libcurl) and which checks carry over (FORK-093, "MAC-006 Task 6"). **Laptop session (2026-12-07):** `macos/strict` (99cc8ea) landed on `main` from the owner's Windows laptop with the gallery regenerated and no image cell changed (FORK-093, "The laptop's session for 99cc8ea"). **Task 7 (2026-12-07):** with `macos/strict` landed, every macOS tree rebuilt from clean at `main` a916e8a passed MAC-002's task check, the platform check, the package check with the ROM on the release's own image (`build-601.1-a916e8ae5efb`, the owner's download, `OK (6 checks)`) and the crash cases; the Windows program is unchanged by MAC-006 except for its What's New line and the crash setting's console line; the owner's download test passed (FORK-093, "MAC-006 as built"). Later (owner decision, 2026-12-11): `macos-arm64-oldest` removed from CI, since GitHub's `macos-15` runners were rarely given and the waiting run held back the next on `main`; macOS 11 to 25 are now held by the build's availability errors and `minos` checks alone (FORK-093). |
| MAC-007 | Built and checked on its branch (2026-12-12); seen by the owner on Dam and Surface, HDR Brightness added at their request, tried by them and set to 75% by default; made on `macos/strict`, merged with `main` on 2026-12-20 to land there (the gallery gate retired, FORK-022) | The owner asked for HDR Output on the Mac and accepted its plan on 2026-12-11. **As built:** Graphics > HDR Output and F2 are on the Mac (the two sliders in nits stay Windows'; the Mac has HDR Brightness, the share of the headroom the whole picture takes, default 75%); a game launched with it on asks for a float back buffer, the pass at swap copies the frame into it and swaps with the window's framebuffer bound, the layer behind the view asks for extended range, and the grade's peak is the screen's headroom, less HDR Brightness's share. **Measured on the way** (macOS 27.2.1, M4 Max, the built-in XDR display): the view's own flag is read only when its surface is first made, so the layer's switch is used; Apple's OpenGL shows black when another framebuffer is bound at the swap; a float back buffer changed pictures by up to 3 levels with anti-aliasing off, so only a game launched with HDR Output on has one and turning it on in play starts with the next launch; the headroom went from 1.20 to 4.00 in about 2 s in the game's own window. **Checked**, hidden: the host harness, the platform check (15 cases, the new (o) among them), the 20 missions, six cases with HDR Output on and no GL state mismatch, the late-load audit (the same late events in 26 stages), the smoke benchmark (no cost with HDR Output off), 62 harnesses, the 64-bit gate. **Seen by the owner (2026-12-12):** fullscreen and F2 in play; no difference on Dam, a slight one on Surface's snow, which is the grade (0.025% and 2.2% of those views are above white). **HDR Brightness** (same day): on Surface at headroom 4.00 the picture measured 1.99 and 3.99 times brighter at 50% and 100%. The owner tried it on Surface and chose 75% as the default. **Open:** a resize and a monitor without headroom. The work was made on `macos/strict` (2026-12-12, over FORK-134's pipeline warm-up) to wait for the laptop's gallery regeneration, since the renderer files were strict tier; that gate was retired on 2026-12-20 (FORK-022). **`main` merged in (2026-12-20, 5604d1b9):** the harnesses, the platform check and the gate pass, the smoke benchmark is no slower in any case and up to 10% faster with four players on Temple, and late loads are the same; HDR Output starts on in a new Mac install since that day, at the owner's word, as `main` made it in Windows; platform case (p) holds it. FORK-082 has the record, the figures and what was not done. |
