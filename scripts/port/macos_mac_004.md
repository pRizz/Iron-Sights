# MAC-004 App Bundle and Packager Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Status:** Planned on 2026-12-07 from measurements at `main` 2c1eed9,
and accepted by the owner the same day with all six recommendations
("Accept all six"); "Decisions for the owner" at the end lists them, and
the tasks are written for them. The owner then chose the identifier,
`io.github.prizz.iron-sights` (decision 1's fallback, "Use the GitHub fallback").
**Nothing is built.**

**Goal:** `python3 scripts/port/package_macos.py` turns a macOS release
tree into `Iron-Sights-macos-arm64.dmg`: a disk image holding
`Iron Sights.app`, which carries the game, a pinned SDL2 built from
source, the default files, the notices, a generated icon and an
`Info.plist`, signed ad hoc for local use. The packaged app boots and
plays the 20 missions with its data in a folder whose path has a space
(verification 11 of [the macOS plan](macos_plan.md), without the crash
cases), and writes nothing inside itself.

**Architecture:** The measurements below show the bundle already works
when made by hand: the game MAC-003 left recognises a bundle by its own
path, a copy of SDL2 beside it loads once the game's reference to it is
rewritten and both files are signed again, and the game plays from a
read-only disk image with its data in the player's folder. So the
milestone is tooling, in the Linux packages' shape: `macos_build.py`
beside `linux_build.py` builds the pinned SDL2 and a release tree, and
`package_macos.py` beside `package_linux.py` makes the bundle from an
allow-list, checks it and writes the image. Two things change in the
game's own build: one deployment target for every macOS tree (today each
tree is built for the macOS of the machine that built it), and what a
bundled game does when it cannot use the player's folder (today it plays
from inside the bundle, which breaks its signature). No file is strict
tier, so everything lands on `main` from the Mac and no laptop session is
needed.

**Tech Stack:** Python 3 standard library (`plistlib`, `struct`), Apple's
`codesign`, `install_name_tool`, `otool`, `lipo`, `strip`, `dsymutil`,
`plutil` and `hdiutil` (Xcode 27.2 on the Mac, Xcode 26.6 on CI's
runner), CMake 3.27 with Ninja, SDL2 from its source archive, Pillow for
the icon generator only, C for the one game change, GitHub Actions'
`macos-26` runner.

**Spec:** [macos_plan.md](macos_plan.md): "Design" (Package, with what
MAC-003 leaves for it; Player data), verification 11, the MAC-004 line of
"What no item above exercises" (the app opened from the image or from
Downloads), milestone MAC-004, "Left to the builder" (the deployment
target) and "Needed from the owner" (the bundle identifier). Read it
first, then `AGENTS.md`,
[the 64-bit rules](native_64bit_rules.md#macos-trees-and-checks) ("macOS
trees and checks" and "The macOS window"),
[the macOS guide](macos.md#platform-features), `package_linux.py` and
`linux_build.py` for the pattern, and FORK-031 and FORK-059.

## What was measured for this plan (2026-12-07, `main` at 2c1eed9)

On the owner's Mac (macOS 27.2.1, Apple M4 Max, Xcode 27.2, Apple clang
21.0.0, CMake 3.27.9, Homebrew SDL2 2.32.10), with the video game already
in the checkout (`build/mac/video/IronSights`, build 859-20261207, made
at ffde629 that day) and two scratch trees configured from the checkout's
sources. Everything was made in a scratch folder outside the repository,
since deleted; no source file was changed. Every game run was hidden
(`SDL_VIDEODRIVER=cocoa GE_WINDOW_HIDDEN=1 SDL_MAC_BACKGROUND_APP=1
GE_NOMSGBOX=1`), with a `HOME` and a `GE_ICON_CACHE_DIR` of its own, and
the ROM through `GE_ROM`. Nothing was opened with `open`, and no window,
box or Dock icon was shown.

- **The game links five system libraries and SDL2 by an absolute path.**
  `otool -L build/mac/video/IronSights`: `libSystem`, CoreFoundation,
  CoreGraphics, `libobjc`, `libc++`, and
  `/opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib`. The headless game
  links `libSystem` and CoreFoundation only. `lipo -archs`: `arm64`. No
  `LC_RPATH`.
- **Homebrew's SDL2 is 2.32.10, built for macOS 26.0, signed ad hoc.**
  `otool -D`, `otool -L`, `otool -l` and `codesign -dv` of
  `/opt/homebrew/lib/libSDL2.dylib`: its install name is the absolute
  path above, it links only `/usr/lib` and 16 system frameworks (four of
  them weakly), `minos 26.0`, `flags=0x2(adhoc)`. The Linux and Windows
  packages pin 2.30.11 (`scripts/port/linux_build.py:20-21`,
  `CMakeLists.txt:1004`); every macOS check to date, and the owner's
  sessions, ran with 2.32.10. No copy of either source archive is on this
  Mac.
- **Each tree is built for the macOS of the machine that builds it.**
  `otool -l build/mac/video/IronSights`: `minos 27.2`, `sdk 27.2`;
  `CMAKE_OSX_DEPLOYMENT_TARGET` is empty in its cache. A package made on
  this Mac today would not open on macOS 26, which CI's runner has.
- **A fixed, older target builds and runs.** `cmake -S . -B SCRATCH -G
  Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0`, then `cmake --build`: 431 steps in
  6 s, `OK: 702 weak references, 0 strong`, `minos 11.0`, no availability
  warning, and one new linker warning (`building for macOS-11.0, but
  linking with dylib ... which was built for newer version 26.0`). It ran
  Dam for 300 frames hidden, exit status 0. With `26.0` the linker's
  warning is gone and nothing else changes.
- **The built game names the build tree and the builder's home.**
  `nm -ap` lists 421 `OSO` entries (the debug map: absolute paths of the
  tree's object files), and `strings -a | grep -c /Users/` finds 6
  source paths (`__FILE__` in five audio files and `gfx_pc.cpp`).
  `strip -S` removes the debug map and keeps 14,166 symbol names
  (5,900,920 to 5,311,696 bytes); a tree configured with
  `-DCMAKE_C_FLAGS=-ffile-prefix-map=<root>/=` and the same for C++ has
  none of the 6. `dsymutil` makes a 15.7 MB `IronSights.dSYM` in 1.8 s,
  with the game's UUID (`dwarfdump --uuid`).
- **A bundled SDL2 loads only once both files are signed again.** The
  stand-in bundle of `macos_platform.py bundle`, with Homebrew's library
  copied to `Contents/Frameworks/` and `install_name_tool -change` giving
  the game `@executable_path/../Frameworks/libSDL2-2.0.0.dylib`: the game
  was killed at start, status 137, with nothing logged, because the
  tool's edit left the library's signature invalid (`codesign --verify
  --strict`: `invalid signature`). After `codesign --force --sign -` on
  the library and then on the bundle, `codesign --verify --deep --strict`
  passes (`Info.plist entries=15`, `Sealed Resources version=2 rules=13
  files=6`, `flags=0x2(adhoc)`).
- **That bundle plays, with an `Info.plist` and an identifier.** An
  `Info.plist` written with `plistlib` (`plutil -lint`: `OK`; a made-up
  identifier, `LSUIElement` set so that nothing could reach the Dock):
  Dam for 300 frames, status 0, `ge: root: made .../home é
  C/Library/Application Support/Iron Sights/`, `4 default file(s)
  copied`, 183 controller mappings, 89 shaders compiled ahead. `otool -L`
  still names `libSDL2`, so the platform check's `is_video_build` reads
  such a bundle as a video build. Afterwards the bundle's signature still
  verified and no file in it was newer than its `Info.plist`: the game
  wrote nothing in it. The real `~/Library` gained no defaults domain,
  saved state, preferences or cache for the identifier (`defaults
  domains`, `ls`).
- **A bundled game that cannot name the player's folder breaks its own
  signature.** The same bundle with the `HOME` of platform case (m) and
  the ROM: it played 300 frames from `Contents/MacOS/` and left
  `midas.ini`, `Data/Saves/eeprom.bin` and `Data/shaders.txt` there;
  `codesign --verify --deep --strict` then fails with `a sealed resource
  is missing or invalid` and three `file added` lines. From a read-only
  image the same run plays and keeps no save (`ge: romdata: could not
  create ...`, `ge: cannot write ...`), status 0, saying nothing a player
  would see.
- **An `.icns` is a list of PNG files, and the system reads one written
  by hand.** `iconutil -c icns` of ten sizes cut from
  `port/include/icon.png` with `sips` gives entries `ic07` to `ic14` as
  PNG, `ic04` and `ic05` (16 and 32 pixels) in Apple's packed form, and
  an `info` entry. A file written in 12 lines of Python (the four-byte
  name, the length, the PNG, with `icp4` and `icp5` for the two small
  sizes) is read back by `iconutil -c iconset` as all ten images, and
  `sips -g format` calls it `icns`. (Building it, Task 2 found that
  `iconutil` turns the PNG in `icp4` and `icp5` into coloured noise;
  the generator writes `ic04` and `ic05` in the packed form instead.) `make_brand_art.py` draws with
  Pillow, which this Mac's `python3` lacks (`import PIL`:
  `ModuleNotFoundError`), and has three styles: the master icon is a tile
  that fills its whole square with rounded corners.
- **A disk image: one way of writing it breaks the signature.** A folder
  with the bundle and a link to `/Applications` (8,376 KB):
  - `hdiutil create -volname "Iron Sights" -srcfolder FOLDER -fs HFS+
    -format UDZO -imagekey zlib-level=9`: 4.0 s, 3,408,768 bytes,
    `hdiutil verify`: `VALID`. While it runs it mounts `/Volumes/Iron
    Sights` with `nobrowse` (read from `mount` every 50 ms), which Finder
    does not list. Attached with `-nobrowse -readonly -mountpoint`, the
    bundle verifies on the image (`codesign --verify --deep --strict`,
    exit 0) and the link is kept.
  - `hdiutil makehybrid -hfs` then `hdiutil convert -format UDZO`: 0.2 s
    and no mount, but every file on the image has a `com.apple.FinderInfo`
    attribute (`xattr -lr`) and `codesign` refuses the bundle there
    (`resource fork, Finder information, or similar detritus not
    allowed`).
  - Two images of one folder differ (27 bytes of the uncompressed image),
    so an image's sum is of the file that was made, as an AppImage's is.
  - macOS 27 calls `hdiutil convert -format` and `hdiutil imageinfo`
    deprecated in favour of `diskutil image`; `create`, `verify`,
    `attach` and `detach` printed no such warning.
- **The game plays from a read-only image.** Run from the attached image
  (`touch` there: `Read-only file system`) with a `HOME` of its own: 300
  frames of Dam, status 0, the player's folder made and filled under that
  `HOME`.
- **The mission smoke cannot run a bundle as it is.**
  `audit_buffers.py --mission-smoke` copies the executable alone into
  each mission's folder (`scripts/port/audit_buffers.py:180-183`), where
  a game that loads `../Frameworks/libSDL2-2.0.0.dylib` finds no library.
- **One compiler warning is in the tree already, and is not this
  plan's.** Both scratch builds print `port_mission_record_card.c:344:
  warning: null character(s) preserved in char literal`, where the guide
  expects none; "no new warning" below means none beside it.
- **CI.** `macos-arm64-tests` (`.github/workflows/windows-release.yml`,
  `macos-26`, 45 minutes) builds both trees against Homebrew's SDL2,
  gates them, runs the harnesses and the platform check's `--no-rom`
  cases on the headless game. It has no ROM, so it cannot play; it has
  the same Apple tools the packager needs. `publish` does not need the
  job, and no macOS file is attached to a release. Read from the
  workflow.

### What could not be measured

- **Building SDL2 from its source archive** with Xcode 27.2, for either
  version: it needs a download nobody had asked for. Task 1's first step
  does it, and stops for the owner if the archive does not build.
- **Whether a hidden run of a bundle with a real `Info.plist` stays out
  of the Dock.** `portMacStayOutOfDock` sets `LSUIElement` in the running
  bundle's dictionary; the stand-in has no `Info.plist`, and the probe's
  had the key in the file so that it could not show. Task 6's first such
  run is announced.
- **The app opened by a person:** a double click in Finder, the icon at
  the Dock's and Finder's sizes, a quarantined copy that macOS runs from
  a read-only, randomised path, the system's prompts. These are the
  owner's list (Task 8).
- **The generator's bytes with today's Pillow**: whether rerunning
  `make_brand_art.py` reproduces the committed icons byte for byte.
- **CI's runner making a package**: nothing was pushed.

## What MAC-004 owns, and what it leaves

It owns the macOS plan's milestone 4 and verification 11 without the
crash cases; the case "What no item above exercises" gives it (the app
opened from the mounted image or the Downloads folder); the deployment
target, which the plan left to the builder; and the two things MAC-003
handed on: the platform check's reading of a statically linked SDL2
(decision 3) and the bundle-root fallback against signing (decision 5).

It leaves to MAC-005: the crash reporter in the bundle, the upload of the
`dSYM` this plan makes, and the crash cases of verification 11. To
MAC-006: a Developer ID signature, the hardened runtime and any
entitlement it needs, notarization and stapling, `spctl`, the
`macos-arm64` release job, the image on a release with its attestation
and notes, the README's download, an updater flavor and `package.txt`,
and the oldest macOS the download claims.

It does not reopen: the bundle's layout the game expects
(`<x>.app/Contents/MacOS/`, defaults in `Contents/Resources`), the
player's folder, the render thread, Retina, the hidden window for
automated runs, or that the download is a disk image.

## Landing: all on `main`

No task edits a file under `port/fast3d/` or a file of `STRICT_FILES`
(`scripts/port/hand_gallery.py`): `CMakeLists.txt`, `port/src/main.c`,
`port/src/port_macos_data.c`, `scripts/port/make_brand_art.py` and the
workflow are outside the strict tier. So each task is committed on `main`
from the checkout at `/Users/peterryszkiewicz/Repos/Iron-Sights` and
pushed, as MAC-001 was, and `macos/strict` is not touched. A task that
finds it must edit a strict-tier file stops and says so; that edit goes
on the branch and needs a laptop session. If the pre-commit hook reports
the gallery as pending for a file outside the strict tier, that is
allowed on this clone (`midas.galleryDefer`) and the commit's inventory
paragraph says so.

## Global Constraints

- **No strict-tier file is edited**, and none reaches `main` from the
  Mac. Before each push, `git diff --name-only origin/main..main` names
  no file under `port/fast3d/` and none of `STRICT_FILES`.
- **Edits to the game are macOS-only.** The `CMakeLists.txt` edit is
  inside `if(APPLE)` and the C edits inside `#if defined(__APPLE__)`.
  Before each commit that touches `src/`, `port/`, `include/` or
  `CMakeLists.txt`, `python3 scripts/port/compare_win32.py commits main
  WORKTREE` exits 0 with `identical in loaded code and data`, and the
  Linux gate passes.
- **The owner's files.** No automated run reads or writes
  `~/Library/Application Support/Iron Sights`, the icon cache
  `~/Library/Application Support/IronSights`, or the files beside
  `build/mac/video/IronSights`. Every run of a bundle gives `HOME` and
  `GE_ICON_CACHE_DIR` folders under its work folder, each with a space in
  its name. After a check that ran a bundle carrying the real identifier,
  `defaults domains` and `~/Library/Saved Application State` hold nothing
  of that identifier that was not there before; the check fails if they
  do.
- **The owner's screen.** Automated runs are hidden. The packager shows
  nothing: it never calls `open`, never asks Finder to lay out a window,
  and attaches an image only with `-nobrowse` at a mount point under its
  work folder. A step that can show a window, a box or a Dock icon says
  "visible", and is announced to the owner first with how long it takes.
- **The packager's list is an allow-list.** A bundle holds exactly the
  files Task 4 names; a file not on the list fails the check. No ROM, no
  save, no `midas.ini`, no shader or icon cache, no log.
- **Nothing ROM-derived, no signing material and no generated package is
  committed.** Trees, archives, bundles, images and run output stay under
  `build/mac/` and are deleted before the close, except the trees
  (`release`, `deps`). The icon is original art from the generator and is
  committed, as the other icons are.
- **Downloads.** Two tasks fetch a file: SDL2's source archive from
  libsdl-org's release on GitHub, checked against a pinned SHA-256
  (Task 1), and Pillow from PyPI into a virtual environment under
  `build/` (Task 2). Each step says so before it runs. No automated run
  fetches the font or texture packs.
- **No new setting, no new `midas.ini` key, no `WHATS_NEW.md` line**: the
  macOS build is not shipped, so every commit that touches `src/`,
  `port/` or `include/` ends its message with `Changelog: none`.
- **The inventory.** Every commit updates FORK-093; Task 2 also updates
  FORK-059 (the icon generator).
- New source files stay under 500 lines, Python uses the standard library
  only (the generator's Pillow aside), shell scripts start with
  `#!/usr/bin/env bash` and `set -euo pipefail`. Every command that waits
  has a deadline. Never `git commit --no-verify`. Commit messages end
  with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.

### Task check

A task that changes `CMakeLists.txt` or a file under `port/` ends with
[MAC-002's task check](macos_mac_002.md#task-check) in the checkout (both
macOS trees with their link check, gate and narrowing check; the 20
missions hidden; the headless boot and `macos_harnesses.sh`; the Linux
gates; `compare_win32.py`) and the platform check with its 14 cases;
about 35 minutes, said to the owner when it starts. A task that changes
only tools runs the tools' own tests, `python3
scripts/port/fork_inventory.py`, `bun scripts/bright-builds-check.ts all`
and `bash scripts/port/test_harness_widths.sh`. From Task 6 on, every
task also runs:

```bash
python3 scripts/port/package_macos.py check build/mac/dist/Iron-Sights-macos-arm64.dmg --rom "$ROM" --work "build/mac/package check"
```

Expected: `package_macos: OK (N checks)`.

## Review Focus

1. A file reaches the bundle that no list names: a save, a `midas.ini`, a
   log from the tree. Expected: the allow-list, and a check that compares
   the bundle's file list with it exactly. (Task 4.)
2. The packaged game loads a library from the build machine: Homebrew's
   SDL2, or a path under the builder's home. Expected: `otool -L` of both
   files names only `/usr/lib/`, `/System/Library/` and the bundled
   library, and `strings` finds no path of the tree. (Tasks 1 and 4.)
3. The game writes inside its own bundle. Expected: every run of the
   package check ends with the bundle's file list unchanged and its
   signature verifying. (Tasks 3 and 6.)
4. A step invalidates a signature after the bundle was signed. Expected:
   signing is the packager's last step on the bundle, and the check
   verifies the bundle again on the attached image. (Tasks 4 and 5.)
5. A check of the package shows something on the owner's screen or
   leaves something in the owner's `~/Library`. Expected: the hidden
   variables, the `lsappinfo` watch, and the before-and-after reading of
   the defaults domains. (Task 6.)

---

### Task 1: One deployment target, and the pinned SDL2

**Files:** `CMakeLists.txt` (the `APPLE` branch at `:44`),
`scripts/port/macos_build.py` (new), `scripts/port/test_macos_build.py`
(new), `.github/workflows/windows-release.yml` (the `tests` job's Python
tests), FORK-093. None is strict tier.

**Interfaces:**
- `GE_MACOS_DEPLOYMENT_TARGET`, one value (decision 4: `26.0`). In
  `CMakeLists.txt`, before `project()`: on a Mac host without a toolchain
  file (`APPLE` is not yet set there) it fills an empty
  `CMAKE_OSX_DEPLOYMENT_TARGET`, so every macOS tree is built for it,
  one configured before the line included, and a non-empty `-D` or
  `MACOSX_DEPLOYMENT_TARGET` still overrides for a measuring build.
  `macos_build.py` reads the same value out of `CMakeLists.txt`.
- `macos_build.py --work build/mac/deps --output build/mac/release`:
  - fetches `SDL2-<version>.tar.gz` with `linux_build.download` (its
    SHA-256 check) and builds it with CMake for arm64 at the target:
    `-DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
    -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF
    -DCMAKE_INSTALL_PREFIX=<work>/sdl
    -DCMAKE_INSTALL_NAME_DIR=<work>/sdl/lib` and the prefix map below.
    The install name is absolute, as Homebrew's is, so the tree's game
    runs where it is built;
  - configures the game as the Linux release does, with macOS's
    arguments: `-G Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64
    -DGE_VIDEO=ON -DGE_ROMDATA_FALLBACK=OFF
    -DSDL2_MACOS_ROOT=<work>/sdl` and
    `-DCMAKE_C_FLAGS=-ffile-prefix-map=<root>/=` (C++ the same), and
    builds it;
  - writes `symbols/IronSights.dSYM` with `dsymutil`, copies SDL's
    `LICENSE.txt` to `SDL2-LICENSE.txt`, and writes `macos-build.json`:
    the SDL version and SHA-256, the library's own SHA-256, the
    compiler's first line, `xcodebuild -version`, the SDK, the target.
- SDL's version and hash are two constants. With decision 2's
  recommendation they are 2.32.10 and the hash Step 1 records; with its
  alternative they are imported from `linux_build.py` (2.30.11).

- [x] **Step 1: Measure what the plan could not (a download, about 8 MB)**

Say so first. Fetch the archive into `build/mac/deps/downloads`, compare
its SHA-256 with the digest GitHub shows for the release's file, and
record it. Build it by hand with the arguments above. Record the time,
`otool -D`, `otool -L`, `minos`, `lipo -archs` and `strings | grep -c`
of the tree's path. Expected: one `libSDL2-2.0.0.dylib`, arm64, the
target's `minos`, only `/usr/lib` and `/System/Library` linked. If it
does not build with Xcode 27.2, stop: the choice of version returns to
the owner with the compiler's message.

- [x] **Step 2: Write the failing tests**

`test_macos_build.py`, as `test_linux_build.py` is written: the SDL and
game argument lists for placeholder paths, the target read from
`CMakeLists.txt`, the hash check refusing a changed archive. Run.
Expected: FAIL (no module).

- [x] **Step 3: The deployment target in `CMakeLists.txt`**

Rebuild `build/mac/headless` and `build/mac/video` from clean. Expected:
`otool -l` gives `minos 26.0` for both, the builds print no new warning
and `OK: 705` and `702 weak references, 0 strong`. Because every macOS
object is compiled again with another flag, run the comparison of the
macOS comparison build with aarch64 Linux once
([the guide](macos.md#the-comparison-with-linux); about 15 minutes with
the Linux half): all `sim`, `gfx` and `snd` streams identical, no line
added to the expected file.

- [x] **Step 4: Implement `macos_build.py`, and build the release tree**

Run the tests (PASS), then the tool. Expected: `build/mac/release`
builds with no warning; `otool -L` names `<work>/sdl/lib/...`; `minos
26.0` for the game and the library; `strings -a IronSights | grep -c
/Users/` is 0; the `dSYM`'s UUID is the game's.

- [x] **Step 5: The window's checks on the pinned SDL2**

The release tree's game, hidden, where it is built: the 20 missions with
`--video` (20 `PASS`, about 2 min 30 s), the play sets with pictures and
sound (`OK: 119 of 119 cases`, about 16 minutes on a quiet machine), the
platform check (`macos_platform: OK (14 checks)`), and one run with
`GE_WINDOW_EXERCISE` under Xcode's Main Thread Checker (the guide's
line; no `Main Thread Checker:` line). What only a person can see with
another SDL2 (the pointer, the green button, a panel) is on the owner's
list in Task 8.

- [x] **Step 6: Task check and commit**

`main`: "Build every macOS tree for one macOS, and a release tree with
its own SDL2". `Changelog: none`.

### Task 2: The icon

**Files:** `scripts/port/make_brand_art.py`, `port/mac/IronSights.icns`
(new, generated), `scripts/port/brand-art.sha256`,
`scripts/port/test_steam_art.py`, FORK-059, FORK-093. None is strict
tier; no existing icon changes.

**Interfaces:**
- `macos_icon(size)`: the detailed art on a tile set inside the
  square as Apple's grid has it (824 of 1,024 pixels, centred, corner
  radius 185), so the icon sits in the Dock at its neighbours' size. At
  48 pixels and below it uses the simplified art, as the other icons do.
  (`icon_art` takes the tile's corner radius for it.)
- `save_icns(path)`: the container written by the generator itself (the
  name, the length, the data), ten entries in a fixed order: `ic04` 16,
  `ic05` 32, `ic07` 128, `ic08` 256, `ic09` 512, `ic10` 1,024, and the
  four doubled sizes `ic11` 32, `ic12` 64, `ic13` 256, `ic14` 512.
  `ic04` and `ic05` hold Apple's packed form (`ARGB`, then the alpha,
  red, green and blue planes, each run-length coded), the rest a PNG.
  It depends on no Pillow writer and no macOS tool, so the generator
  runs on any platform.
- `port/mac/IronSights.icns` joins `checksum_outputs()`.

- [x] **Step 1: Write the failing test**

In `test_steam_art.py`: the file exists, is listed in
`brand-art.sha256`, starts `icns` with its own length, holds exactly the
ten entries, and each is a PNG whose header gives the entry's size (the
two packed ones: `ARGB` and a decoded length of four planes of that
size). Run.
Expected: FAIL.

- [x] **Step 2: The style and the writer**

Run the generator with `--icons-only` in a virtual environment under
`build/` with Pillow (a download from PyPI: say so first). Expected:
`git status` shows the new file and `brand-art.sha256` only. If another
output's bytes changed, Pillow's version did it and not the design:
restore those files, and let the checksum file gain one line only.

- [x] **Step 3: Check it with the system's tools**

`iconutil -c iconset port/mac/IronSights.icns -o SCRATCH` writes ten
PNG files; `sips -g pixelWidth` says 1024. Run the test. Expected: PASS.
Look at the 1,024, 128 and 16 pixel images (`Read` the PNG files): the
sight picture is whole and centred. How it looks in the Dock is the
owner's (Task 8).

- [x] **Step 4: Commit**

`main`: "Generate the macOS application icon".

### Task 3: A bundled game never plays from inside its bundle

**Files:** `port/src/main.c` (`portInitRootDir`, the `__APPLE__` lines
near `:866-885`), `port/src/port_macos_data.c`,
`port/include/port_macos.h`, `scripts/port/test_macos_host.c`,
`scripts/port/macos_platform_settings_cases.py` (cases (l) and (m)),
`scripts/port/test_macos_platform_settings_cases.py`,
`scripts/port/macos.md`, FORK-093. None is strict tier. Written for
decision 5's recommendation; with its alternative this task is dropped
and Task 6 expects case (m) to fail the bundle's seal.

**Behaviour:** a bundled game with no absolute `GE_DATA_ROOT` whose
player's folder cannot be named (no home, a path that does not fit) or
cannot be made shows one box and exits with status 4, having written
nothing: "Iron Sights cannot keep its settings and saves in <folder>:
<cause>." with one button, Quit. `GE_NOMSGBOX` and `GE_FRAMES` return
from the box at once, as for the others. The log keeps today's `ge:
root: could not name` or `could not make` line and adds `ge: root: not
playing from inside the application`. A bare executable, and any run
with `GE_DATA_ROOT`, are as they are. This also closes MAC-003's open
item that the no-ROM box asked for a ROM in a folder that cannot exist.

- [x] **Step 1: Change the cases first (failing)**

Cases (l) and (m) run with the ROM when the check has it, so that a game
that played on would be seen: status 4, the new log line, no file added
under the bundle, nothing made under `HOME`. The tests of how the cases
read a log follow. Run. Expected: (l) and (m) FAIL.

- [x] **Step 2: Implement**

The decision is a small function in `port_macos_data.c` with a host test
(in a bundle or not, a root given or not, named and made or not); the
box is `portShowErrorBox`. Run. Expected: `macos_platform: OK (14
checks)`, and `OK (7 checks)` with `--no-rom`.

- [x] **Step 3: See the box (visible, announced, about 10 s)**

The stand-in bundle with case (m)'s `HOME`: the box appears before any
window, the pointer is drawn over it, Quit ends the game with status 4.
The same in fullscreen cannot arise: no window exists yet. *Moved to the
owner's list (Task 8, item 8) when the task was built: the box waits for
a click, which no automated run may give, and nothing a session cannot
watch is shown on the owner's screen.*

- [x] **Step 4: Task check and commit**

`main`: "Stop a bundled macOS game that cannot use the player's folder".
`Changelog: none`.

### Task 4: The packager makes the bundle

**Files:** `scripts/port/package_macos.py` (new),
`scripts/port/package_macos_checks.py` (new),
`scripts/port/test_package_macos.py` (new),
`scripts/port/macos/START-HERE.txt` (new),
`.github/workflows/windows-release.yml` (the `tests` job's Python
tests), FORK-093. None is strict tier.

**Interfaces:**
- `package_macos.py --build build/mac/release --output build/mac/dist`
  refuses a folder that already holds a bundle, as `package_linux.py`
  refuses an AppDir, and a tree that is not a release tree:
  `package_linux.py`'s refusals by cache option (a comparison, Pose Lab,
  sanitizer, oracle or headless build, compiled-in assets, no video),
  and for macOS: `lipo -archs` is not `arm64` alone, `build-info.json`
  does not name `aarch64`, the tree has no `macos-build.json`, its SDL2
  is not the one that file describes (Homebrew's is refused), or a
  `minos` is not the target.
- The bundle, exactly these files:

  | Path under `Iron Sights.app/Contents/` | From |
  |---|---|
  | `Info.plist` | written by the packager |
  | `MacOS/IronSights` | the tree's game, `strip -S` |
  | `Frameworks/libSDL2-2.0.0.dylib` | the pinned build |
  | `Resources/IronSights.icns` | `port/mac/IronSights.icns` |
  | `Resources/gamecontrollerdb.txt`, `gamecontrollerdefault.txt`, `midas_ini_help.txt`, `Data/shaders_base.txt` | the tree's copies; `DEFAULT_FILES` of `macos_platform_cases.py` is the one list |
  | `Resources/LICENSE.txt`, `SDL2-LICENSE.txt`, `Save-Transfer-LICENSE.txt`, `Open-Assets-LICENSE.txt` | as the Linux packages name them |
  | `Resources/build-info.json`, `build-inputs.json` | the tree's, and the packager's record |
  | `_CodeSignature/CodeResources` | `codesign` |

- `Info.plist`, from `generated/build-info.json` and constants:

  | Key | Value |
  |---|---|
  | `CFBundleIdentifier` | `io.github.prizz.iron-sights` (decision 1) |
  | `CFBundleExecutable` | `IronSights` |
  | `CFBundleName`, `CFBundleDisplayName` | `Iron Sights` |
  | `CFBundlePackageType` | `APPL` |
  | `CFBundleInfoDictionaryVersion` | `6.0` |
  | `CFBundleDevelopmentRegion` | `en` |
  | `CFBundleShortVersionString`, `CFBundleVersion` | the build number (859 today) |
  | `CFBundleIconFile` | `IronSights` |
  | `LSMinimumSystemVersion` | the deployment target |
  | `LSApplicationCategoryType` | `public.app-category.action-games` |
  | `NSHighResolutionCapable` | true |
  | `NSPrincipalClass` | `NSApplication` |
  | `NSDesktopFolderUsageDescription`, `NSDocumentsFolderUsageDescription`, `NSDownloadsFolderUsageDescription` | one sentence: the game reads the ROM file its settings name |

  It has no `LSUIElement`: the app belongs in the Dock, and a hidden run
  keeps itself out.
- The order: copy by the list; `strip -S`; `install_name_tool -id` on
  the library and `-change` on the game, to
  `@executable_path/../Frameworks/libSDL2-2.0.0.dylib`; write
  `Info.plist` and `build-inputs.json`; then sign, the library first
  and the bundle last: `codesign --force --sign - --timestamp=none`.
  Nothing touches the bundle after that.
- `package_macos_checks.bundle_problems(app)` returns what is wrong,
  each by name: the file list is not the table's; a Mach-O file is not
  arm64 alone, has an `LC_RPATH`, a `minos` other than the target, or
  links anything but `/usr/lib/`, `/System/Library/` and the bundled
  library; `strings` finds `/Users/` or the source root; `plutil -lint`
  fails or a key differs; the icon or a default differs from the
  repository's bytes; `codesign --verify --deep --strict` fails; the
  signature is not ad hoc with the identifier.

- [x] **Step 1: Write the failing tests**

`test_package_macos.py` needs no Mac: the `Info.plist` dictionary for a
sample `build-info.json`; an identifier with a space, an underscore or
no period refused; `otool -L` listings (system only; the bundled
library; Homebrew's, refused); the refusals from sample `CMakeCache.txt`
texts; a file list with one extra file and with one missing. Run on the
Mac and on Linux, where the `tests` job runs it. Expected: FAIL (no
module).

- [x] **Step 2: Implement, and make a bundle**

Run the tests (PASS), then the packager on `build/mac/release`.
Expected: it prints the bundle's path, and `bundle_problems` is empty.
Break it on purpose, one at a time, and see each named: add a file
under `Resources`, `touch` a file in `MacOS`, pass the video tree with
Homebrew's SDL2.

- [x] **Step 3: Run it once by hand, hidden**

The bundle's game with the hidden variables, a `HOME` under the work
folder and 300 frames of Dam, with `lsappinfo` watched. This is the
first run of a bundle with a real `Info.plist` and no `LSUIElement` in
it: **announce it** (if `portMacStayOutOfDock` does not hold for such a
bundle, an icon shows in the Dock for about 3 seconds). Expected: status
0, never listed as Foreground. If it is listed, stop: the hook is fixed
before any other run of the bundle.

- [x] **Step 4: Commit**

`main`: "Package the macOS game as an application bundle".

### Task 5: The disk image

**Files:** `scripts/port/package_macos.py`,
`scripts/port/package_macos_checks.py`,
`scripts/port/test_package_macos.py`, FORK-093.

**Interfaces:**
- The packager stages `Iron Sights.app`, a link `Applications` to
  `/Applications` and `START-HERE.txt` in a folder, and runs `hdiutil
  create -volname "Iron Sights" -srcfolder FOLDER -fs HFS+ -format UDZO
  -imagekey zlib-level=9`, with a deadline. Never `makehybrid`: its
  image fails the signature (measured). The run mounts `/Volumes/Iron
  Sights` unlisted for about 4 seconds; the tool says so when it starts.
- It writes, in `--output`: `Iron-Sights-macos-arm64.dmg`,
  `SHA256SUMS-macos-arm64.txt`, `macos-arm64-build-info.json` and
  `macos-arm64-build-inputs.json` (the Xcode, compiler, SDK and macOS it
  was made with, the target, SDL's version and hashes, the identifier,
  `signature: adhoc`, the image's format), and prints the image's path.
  No `package.txt`: macOS has no updater flavor until MAC-006.
- `image_problems(image, work)`: `hdiutil verify`; attach with
  `-nobrowse -readonly -mountpoint <work>/image`; the image holds the
  three entries and the link's target; `bundle_problems` of the app
  **on the image**; detach in every case, with a deadline, naming the
  mount point if it could not.

- [x] **Step 1: Write the failing tests**

The argument list of `hdiutil create` (and that no list names
`makehybrid` or `convert`); the sums file's text; the image's entry
list read from a folder. Run. Expected: FAIL.

- [x] **Step 2: Implement, make an image, check it**

Expected: an image of about 3.5 MB, `image_problems` empty, nothing left
attached (`hdiutil info` names no image under the work folder). Run the
packager while an image of the same volume name is attached under the
work folder: it still makes its image.

*Built on 2026-12-07:* on macOS 27.2 `hdiutil create`, `attach` and
`detach` each print that they are deprecated in favour of `diskutil
image`; they still work, and the plan keeps them. A later macOS that
drops them needs the commands changed, with the image checked again.

- [x] **Step 3: Commit**

`main`: "Write the macOS disk image".

### Task 6: The package check (verification 11)

**Files:** `scripts/port/package_macos.py` (the `check` command),
`scripts/port/macos_platform.py`, `scripts/port/macos_platform_cases.py`
(a bundle given in place of the stand-in),
`scripts/port/audit_buffers.py` (the missions run from a bundle),
`scripts/port/run_copies.py` if its copy is where that goes, their
tests, FORK-093.

**Interfaces:**
- `macos_platform.py check --bundle "APP" --rom ROM --work FOLDER`: each
  case copies the whole bundle into its folder (a writable copy, as one
  dragged to Applications is) where it made a stand-in. Case (c), the
  bare executable, is left out by name. After a case's runs its copy
  must have the file list it started with and verify
  (`codesign --verify --deep --strict`). With `--in-place` the cases run
  on the bundle where it is, for one on a read-only image, and only
  cases (a) and (d) run.
- `audit_buffers.py --mission-smoke EXECUTABLE --in-place`: runs the
  executable where it is, each mission with its `HOME`, icon cache and
  log in a folder of its own, so that a game inside a bundle finds its
  library.
- `package_macos.py check IMAGE --rom ROM --work FOLDER` (`--no-rom`
  for CI) runs, in order: `image_problems`; the image attached read-only
  under the work folder; from the attached image, `macos_platform.py
  check --bundle --in-place` and the 20 missions with `--video
  --in-place`, hidden, each
  `HOME` under `<work>/home of a player/`; the bundle copied out and
  `macos_platform.py check --bundle` on the copy; the defaults domains
  and saved state read before and after; the image detached. It ends
  `package_macos: OK (N checks)` or names each failure, and refuses to
  start without the hidden variables.

- [x] **Step 1: Write the failing tests**

The tools' own tests (how a bundle is placed, which cases a bundle
skips, how an unchanged file list is told from a changed one, the
in-place environment). Run. Expected: FAIL.

- [x] **Step 2: Implement, and run the check (about 10 minutes)**

Say the time first. Expected: `package_macos: OK`, with 20 `PASS` from
the attached image, 13 platform cases on the copy, every copy verifying
afterwards, no domain of the identifier in `defaults domains`, and no
run listed as Foreground. With `--no-rom`: the structure, the image and
the cases that stop at the no-ROM exit.

- [x] **Step 3: Commit**

`main`: "Check the packaged macOS game from its disk image".

### Task 7: CI

**Files:** `.github/workflows/windows-release.yml`
(`macos-arm64-tests`, and the `tests` job's two Python test lines from
Tasks 1 and 4), FORK-093.

- [x] **Step 1: The job's new steps**

After the existing ones: restore a cache of `build/mac/deps/downloads`
keyed by `macos_build.py`'s hash; `python3 scripts/port/macos_build.py
--work build/mac/deps --output build/mac/release` with
`MIDAS_BUILD_TIME_UTC` and `MIDAS_RELEASE_TAG` as the Linux jobs set
them, then `git diff --exit-code HEAD` and the assertion that
`build-info.json` says `ci` and not `dirty`; `python3
scripts/port/package_macos.py --build build/mac/release --output
build/mac/dist`; `python3 scripts/port/package_macos.py check
build/mac/dist/Iron-Sights-macos-arm64.dmg --no-rom --work
"$RUNNER_TEMP/mac package"`. With decision 6's recommendation the image,
its sums and its two JSON files are uploaded as the artifact
`macos-arm64-package-unsigned`, kept 7 days. `publish` is not changed:
it neither needs the job nor attaches the image.

- [ ] **Step 2: Push, and read the job**

Read the run's result once it ends; it is not polled. Record the job's
time before and after, and raise its 45-minute limit only if the new
steps need it. The runner has no ROM and may have no window server a
game can check in with: if a no-ROM case cannot run there, that case is
left to the Mac by name and the entry says so.

- [ ] **Step 3: Commit**

`main`: "Build and check the macOS package in CI".

### Task 8: The whole check, the guide, the rules, and the owner's list

**Files:** `scripts/port/macos.md`, `scripts/port/native_64bit_rules.md`
("macOS trees and checks"), `scripts/port/macos_plan.md` (the status
row, and "Package" where a decision changed it), this plan, FORK-093.

- [x] **Step 1: The whole check at `main`'s tip**

The task check and the package check on trees rebuilt from clean. The
Windows program is identical for every commit of this plan.

- [x] **Step 2: The guide and the rules**

`macos.md` gains "The package": the three commands, what each prints,
the bundle's and the image's contents, what an automated run of a real
bundle must never do. "What it lacks so far" loses the bundle. The
rules gain: release trees live in `build/mac/release` with `deps` beside
them; a file the package carries is on the packager's list and checked
against it; an image is made with `hdiutil create -srcfolder`, never
`makehybrid`; nothing edits a bundle after it is signed; a run of a
bundle with the real identifier is hidden, has its own `HOME`, and
leaves no defaults domain.

- [x] **Step 3: The owner's list (about 20 minutes at the Mac)**

With the image the Mac made (not downloaded, so macOS asks nothing):

1. **The image.** Double-click `Iron-Sights-macos-arm64.dmg` in Finder.
   A window shows Iron Sights, Applications and START-HERE. The icon is
   ours and sharp at that size. Drag the app onto Applications.
2. **From Applications.** Open it. The Dock shows our icon at its
   neighbours' size, with the name Iron Sights; the menu bar says Iron
   Sights. The game finds the ROM already in your player's folder and
   plays, with your saves and settings. Get Info on the app shows the
   version (the build number).
3. **A ROM somewhere else.** If your `midas.ini` names a ROM in
   Downloads, Documents or Desktop, macOS asks once whether Iron Sights
   may read that folder, with our sentence as the reason.
4. **From the image itself.** Eject nothing; open the app inside the
   image's window instead of the copy. It plays and keeps its saves in
   the same player's folder.
5. **The window, with this SDL2** (about 5 minutes): mouse-look with
   the pointer hidden over the game and drawn outside it; the green
   button and Option-Return in and out; Export's panel over the game; a
   gamepad. In fullscreen, say whether macOS shows its Game Mode notice.
   The picture is as sharp as the build-tree game's.
6. **A downloaded copy** (with decision 6's recommendation). Download
   the artifact from the workflow run in a browser and open its image.
   macOS refuses the app, as it must until MAC-006: this build is not
   signed for distribution. Allow it once in System Settings > Privacy &
   Security, and say whether the game then plays, prepares its weapon
   icons on a first start, and restarts after an Import. macOS runs such
   a copy from a read-only place of its own choosing; no tool can make
   that happen without your click.
7. **Leaving.** Command-Q quits. Drag the app to the Trash: your
   player's folder stays.
8. **The box when the player's folder cannot be used** (Task 3, about
   10 s), from the repository in Terminal:

   ```bash
   python3 scripts/port/macos_platform.py bundle build/mac/video/IronSights build/mac/box
   HOME="/tmp/$(printf 'x%.0s' $(seq 1100))" "build/mac/box/Iron Sights.app/Contents/MacOS/IronSights"; echo "status $?"
   ```

   One box, "Iron Sights cannot keep its settings and saves in ...",
   comes before any window, with the pointer drawn over it and one
   button, Quit; Return presses it. Terminal then says `status 4`.
   Delete `build/mac/box`.

   *Seen by the owner on 2026-12-07:* the log named both causes, Terminal
   said `status 4`, and the one box appeared with one Quit button.

Report an icon that looks wrong or small, a name that is not Iron
Sights, a prompt you did not expect, or a step that did something else.

*Through on 2026-12-07:* the owner ran the list with the image made at
4171955 (build 873) and the downloaded CI artifact of 24bd006, and
reported every item passed.

- [x] **Step 4: Close**

The status row says Done only when the whole check and the owner's list
are through. Delete `build/mac/dist`, the check's work folders and the
virtual environment; keep the trees.

---

## What runs where

| | The Mac | CI (`macos-26`, no ROM) | Only a person |
|---|---|---|---|
| SDL2 and the release tree built | yes | yes | |
| The bundle's and the image's structure, links, signature | yes | yes | |
| The packaged game stops by name without a ROM | yes | yes, if the runner lets a video game start | |
| The packaged game plays: 20 missions, the platform cases | yes | no | |
| The tools' unit tests | yes | yes, also on Linux | |
| The icon in the Dock and Finder, the image's window, the name | | | yes |
| A quarantined copy, run from macOS's own read-only place | | | yes |
| The system's prompts, Game Mode, the pointer with this SDL2 | | | yes |

## What this plan does not do

- It does not report crashes or carry a crash handler (MAC-005), and
  uploads no symbols; it only makes the `dSYM`.
- It does not sign for distribution, turn on the hardened runtime,
  notarize or staple, and attaches nothing to a release (MAC-006). The
  ad hoc signature lets the app run on the Mac that made it and on one
  that is told to allow it.
- It gives the image no background picture and no arranged window:
  Finder lays a window out only on a mounted, listed volume, on screen.
- It does not let a ROM be dropped on the app or its Dock icon, adds no
  document types to `Info.plist`, and leaves the no-ROM box as it is.
- It gives macOS no updater, no `package.txt` and no release notes.
- It does not move development trees off Homebrew's SDL2, build a
  universal or Intel binary, or make a Homebrew formula.
- It does not move the weapon icon cache out of SDL's folder.
- It edits no strict-tier file and does not touch `review/hand-gallery`.

## Decisions for the owner

**The owner accepted all six recommendations on 2026-12-07** ("Accept
all six"), in the session that wrote this plan. They are kept here as
put, each with the alternative that was not taken; the tasks are written
for the recommendations. For decision 1 the owner then chose the
fallback, `io.github.prizz.iron-sights`, the same day. Decision 2 corrects a drafting call of the macOS plan (SDL2
2.32.10 for macOS, not 2.30.11) and returns to the owner if Task 1's
first step finds that the archive does not build; decision 4 settles
what that plan left to the builder; decision 5 closes an open item
MAC-003 left.

1. **The bundle identifier.** It names the app to macOS: its signature,
   its permission prompts and its preferences are kept under it, and
   MAC-006's certificate signs it, so it should not change after a
   release. It is lower-case letters, digits, hyphens and periods, in
   reverse-domain form. *Recommended:* the reverse of a domain you
   control, ending in `ironsights`; if you would rather not tie it to a
   domain, `io.github.prizz.iron-sights`, after the repository's home on
   GitHub. The alternative is any other name of that form. The Apple TV
   build will want a related one. Nothing is built until you give it.
   *Chosen on 2026-12-07: `io.github.prizz.iron-sights`.*
2. **Which SDL2 is pinned.** The macOS plan's drafting call was 2.30.11,
   the version the Linux and Windows packages pin. The Mac game has
   never run with it: every check of MAC-002 and MAC-003, and both of
   your sessions, ran with Homebrew's 2.32.10, and the pointer fix and
   the green button's follow were built against that version's
   behaviour. *Recommended:* pin 2.32.10 for macOS, built from its
   source archive by hash, so the package ships the version the checks
   ran with and development trees and the package differ only in who
   compiled it. The cost is two SDL2 versions in the repository's pins.
   The alternative is 2.30.11 as the plan said: one version everywhere,
   and Task 1's Step 5 and your list's item 5 become the first run of
   the Mac game on it.
3. **SDL2 as a library in the bundle, or inside the game.**
   *Recommended:* a library in `Contents/Frameworks`, as the Linux and
   Windows packages carry theirs. It was measured to work; the platform
   check still reads the game as a video build and watches it for a
   Dock icon; and the game's link line stays one library. The
   alternative, linking SDL2 into the game, leaves one file to sign in
   MAC-006, but the link line must then name SDL's 16 frameworks, and
   the platform check needs another way to tell a video build, or it
   stops watching the packaged game.
4. **The oldest macOS the build is made for.** Today it is whatever
   macOS built it (27.2 here). *Recommended:* 26.0 for every macOS tree,
   the oldest macOS any check runs on (CI's runner; Homebrew's own SDL2
   is built for it), so the Mac and CI build alike and nothing older is
   claimed. It is one line to change when MAC-006 asks what the download
   supports, and a lower claim needs a runner or a Mac of that version
   to check it. The alternatives: 11.0, the first macOS on Apple
   Silicon, which builds and runs here but would be claimed unchecked;
   or no fixed target, which makes a package from this Mac unopenable
   on macOS 26.
5. **A bundled game that cannot use the player's folder.** Today it
   plays from inside the bundle and says so only in the log: measured,
   that leaves three files in the app and breaks its signature, and
   from a read-only image it plays and keeps no save. *Recommended:*
   it shows a box naming the folder and the cause and quits, and the
   same when the folder cannot be made (Task 3), which also closes the
   open item MAC-003 left about the no-ROM box. The alternative is to
   leave it: the case needs a home that is missing or far too long, and
   MAC-006 would then have to accept a signed app that can unseal
   itself.
6. **CI makes the package now, and keeps it for a week.**
   *Recommended:* the existing `macos-arm64-tests` job builds, packages
   and checks on every push, and uploads the image as a workflow
   artifact named `unsigned`, kept 7 days and never attached to a
   release. It is what your list's item 6 downloads, and it means
   MAC-006 adds signing to a job that already works. Anyone signed in
   to GitHub can fetch a workflow artifact, and macOS will refuse to
   open it without an override. The alternative: CI builds and checks
   but uploads nothing, and item 6 waits for MAC-006.

**Calls made in drafting, which you can correct:**

- The names: `Iron Sights.app`, its program `IronSights`, the image's
  volume `Iron Sights`, the file `Iron-Sights-macos-arm64.dmg`.
- The icon for macOS is the same sight picture on a tile set inside the
  square to Apple's proportions, so it is not larger than its
  neighbours; the other icons do not change.
- The version macOS shows is the build number alone.
- The app is in the games category, which is also what lets macOS turn
  on Game Mode in fullscreen.
- `Info.plist` gives a reason for the Desktop, Documents and Downloads
  prompts, since a ROM path in `midas.ini` can point there.
- The image holds a `START-HERE.txt` beside the app and the
  Applications link; it has no background or arranged window.
- The image is HFS+ compressed with zlib, which every macOS reads.
- The game's symbol names stay in the package and its debug map is
  stripped; the `dSYM` is made and kept in the tree for MAC-005.
- Development trees and CI's gate keep Homebrew's SDL2; only the
  release tree uses the pin.
- The notices are inside the bundle's `Resources`.

**Needed from you:**

- Nothing more before building: the six decisions are answered and the
  identifier is `io.github.prizz.iron-sights`.
- Leave to fetch two things when the tasks reach them: SDL2's source
  archive from its GitHub release (about 8 MB, checked by hash) and
  Pillow from PyPI for the icon generator.
- The list of Task 8, Step 3: about 20 minutes at the Mac.
- No laptop session: nothing here is strict tier. The one commit that
  already waits on `macos/strict` (FORK-019's worker log) is separate
  and does not hold this milestone.
