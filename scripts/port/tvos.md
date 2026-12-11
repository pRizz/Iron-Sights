# Iron Sights on your Apple TV

Iron Sights builds as an Apple TV app on your own Mac, and you install it
on your own Apple TV with your own ROM. There is no download and no App
Store version: the app you build carries your ROM, so it is yours alone
(the [Apple TV plan](apple_tv_plan.md)'s decision 1). This guide is for
the builder: what you need, how to build, install and update it, where it
keeps your saves, how it plays, and how it is checked. The work and its
decisions are in the Apple TV plan, its milestones'
plans ([TV-001](apple_tv_tv_001.md), [TV-002](apple_tv_tv_002.md),
[TV-003](apple_tv_tv_003.md), [TV-004](apple_tv_tv_004.md),
[TV-005](apple_tv_tv_005.md)) and the inventory's FORK-123.

## Where it has run

- **The owner's Apple TV:** an Apple TV 4K (third generation, A2843) on
  tvOS 27.2.1, with the Siri Remote and a PS5 DualSense, installed from a
  Mac on Apple silicon with macOS 27.2 and Xcode 27.2 (its tvOS 27.2
  SDK).
- **The tvOS simulator:** Xcode 27.2's tvOS 27.2 simulator, Apple TV 4K
  (fourth generation), on the same Mac.
- **CI:** GitHub's `macos-26` runner (Xcode 26.6, the tvOS 26.5 SDKs)
  builds the headless and video games for the simulator and the device,
  makes the simulator app and checks that it carries no ROM, on every push
  (`macos-arm64-tests` in `.github/workflows/windows-release.yml`).

The app's oldest tvOS is 17 (`cmake/tvos.cmake`); nothing older than 27.2
has run it.

## What you need

- **A Mac on Apple silicon with Xcode** (from the App Store; open it once
  so it installs its components), CMake 3.16 or later, Ninja and Python 3
  (`brew install cmake ninja`). The tvOS SDK comes with Xcode; the
  simulator's runtime is a separate download in Xcode's Settings >
  Components, needed only for the simulator.
- **An Apple account signed in to Xcode** (Xcode > Settings > Accounts)
  with a developer team. `profile` below has Xcode make a development
  profile with it: the owner's account is in the paid Apple Developer
  Program, whose profiles last a year. A free account's profiles last
  seven days and have not been tried.
- **Your Apple TV, paired with the Mac** and on the same network: on the
  Apple TV, Settings > Remotes and Devices > Remote App and Devices; on
  the Mac, Xcode > Window > Devices and Simulators, where it appears to be
  paired with the code the television shows. Developer Mode must be on
  (tvOS asks once the Mac has paired; Settings > Privacy & Security >
  Developer Mode). Find its identifier, the UDID, with:

  ```bash
  xcrun devicectl list devices
  ```

- **Your own ROM** of GoldenEye 007: the US, European or Japanese release
  (the SHA-1s are `ge007.u.sha1`, `ge007.e.sha1` and `ge007.j.sha1` at the
  repository's root), as `.z64`, `.v64` or `.n64`. It stays on your Mac
  and goes only into the copy installed on your Apple TV.
- **A controller or the Siri Remote.** A PS5 DualSense or another
  controller tvOS supports, paired in Settings > Remotes and Devices >
  Bluetooth, plays best; the remote plays every screen.

## Build

Run these from the repository's root. `UDID` is your Apple TV's
identifier and `ROM` your ROM's path.

```bash
# SDL2 for the Apple TV, with the scene patch (once; it is reused while
# its inputs are unchanged).
python3 scripts/port/tvos_build.py sdl --sdk appletvos

# The game for the Apple TV.
cmake -S . -B build/tvos/video-device -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DGE_TVOS_SDK=appletvos -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON
cmake --build build/tvos/video-device

# The development profile, made by Xcode with your account (once a year).
python3 scripts/port/tvos_build.py profile --device UDID

# The app, signed with your Apple Development identity and that profile.
python3 scripts/port/tvos_build.py app --sdk appletvos
```

The link ends with `OK: N weak references, 0 strong`: the link check
fails on any symbol tvOS 17 would lack. Every check so far has used the
`Debug` build type, and the frame times TV-004 measured are its. `app` writes
`build/tvos/app-device/IronSights.app` and refuses to make an app that
holds a ROM-sized file or a ROM's SHA-1.

`profile` builds a small project in `scripts/port/tvos/profile/` with
`xcodebuild -allowProvisioningUpdates`, so Xcode registers your Apple TV
with your team and makes "tvOS Team Provisioning Profile: *". macOS may
ask once for your login keychain's password so that `codesign` can use
your identity: that prompt is yours to answer. No tool reads a key or a
password.

## Install and update

```bash
python3 scripts/port/tvos_build.py install --rom ROM --device UDID
```

`install` copies the app to `build/tvos/stage/`, puts your ROM in the
copy at `Data/rom.z64`, signs the copy again, installs it on your Apple
TV over any earlier one, and deletes the copy, after a failure too. The
app is `io.github.prizz.iron-sights`; it appears on the Home screen as
Iron Sights.

**To update,** pull, rebuild (the `cmake --build` and `app` lines) and
run `install` again: installing over the app keeps your saves and
settings. **Do not delete the app from the Home screen** unless you mean
to lose them: deleting an app on tvOS deletes its data.

**When the profile expires,** `app` says so, naming the profile; run
`profile` again, then `app` and `install`. Each command that talks to the
Apple TV gives up after a deadline, naming the call: if one does, wake
the Apple TV with its remote and run it again.

## Where your data is

The game's folder is the app's `Library/Caches/Iron Sights/`, which tvOS
may empty when it needs space. So the files that must survive (the
settings in `midas.ini`, `gamecontrolleruser.txt`, the campaign saves in
`Data/Saves`, the profiles and stats in `Data/Profiles`, and the mission
records) are also kept in the system's preferences for the app, up to 400
KB, and written back when the game starts and finds them gone. Downloaded
packs (Enhanced fonts, HD textures) and the weapon icon cache stay in the
folder only: if tvOS removes them, download the packs again from their
menu, and the icons are made again at the next start.

| What happens | Saves and settings | Packs and icons |
|---|---|---|
| `install` over the app | kept | kept |
| tvOS empties the caches | written back | downloaded again; icons remade |
| the app deleted on the Apple TV | gone | gone |

Saves stay on this Apple TV: they are not synced through iCloud.

## Playing

- **A controller** plays as on other platforms, and takes player 1 from
  the remote.
- **The Siri Remote** plays the original's one-stick way: the touch
  surface (and the clickpad's arrows) is the stick, a click of the
  clickpad is A, Play/Pause is Start, and Menu backs out of a menu. On
  the title screens and an idle Files screen Menu goes to the Home
  screen. Prompts name the remote's buttons when it is player 1.
- **Leaving the game:** the Home screen (the TV button) suspends it; the
  game waits in the background and reopens on the watch. There is no Exit
  Game on tvOS.
- **Picture:** levels are drawn at 1080 lines and scaled to the screen
  (`[display] low_res = 1080`, tvOS's default), since 4K could not keep 60
  frames a second on the Apple TV 4K; the menus stay sharp. The key can
  be changed in `midas.ini`; the Resolution row is not shown on tvOS.
- **Not on tvOS:** Display Mode, Resolution, Mute in Background, Mouse
  Auto-Aim, the Custom Texture Packs page, What's New's full list, Exit
  Game and crash reporting, which tvOS cannot honour or the Apple TV has
  no use for.
- **The first start** makes the weapon icons behind a progress screen;
  later starts reuse them.
- **Without a ROM** the game says so and stops. Its message names
  `tvos_build.py run`, the simulator's command; on the Apple TV, run
  `install` with your ROM.

## The simulator and the checks

For development, the same game runs in the tvOS simulator:

```bash
python3 scripts/port/tvos_build.py sdl --sdk appletvsimulator
cmake -S . -B build/tvos/video -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON
cmake --build build/tvos/video
python3 scripts/port/tvos_build.py app --sdk appletvsimulator
python3 scripts/port/tvos_build.py run --rom ROM            # 90 s, a screenshot in build/tvos/run
python3 scripts/port/tvos_build.py check-storage --rom ROM  # OK: restored N files
```

`run` boots the simulator if it is off, installs a copy with the ROM,
keeps its console and screenshots, uninstalls it and shuts down a
simulator it booted. The headless game, its boot and the 20 missions in
the simulator are in [TV-001's plan](apple_tv_tv_001.md); the mission
smoke with picture in [TV-002's](apple_tv_tv_002.md).

On the Apple TV, the checks use a second copy, the check app
`io.github.prizz.iron-sights.check`, made with `app --sdk appletvos
--check`, installed for one command and uninstalled with its ROM and data
after it, a failure too, so your own copy and its saves are never
touched:

```bash
python3 scripts/port/tvos_build.py device-run --rom ROM --device UDID --seconds 60
python3 scripts/port/tvos_build.py device-bench --rom ROM --device UDID --lowres 1080
python3 scripts/port/tvos_build.py device-smoke --rom ROM --device UDID
python3 scripts/port/tvos_build.py check-storage --rom ROM --device UDID
```

The full task check, from the simulator's trees to the Apple TV, is in
[TV-004's plan](apple_tv_tv_004.md) ("Task check"); it takes about 40
minutes, most of it the simulator's mission smoke.

## The ROM

A ROM goes in one place only: the staged copy `install` and the device
checks install on your own Apple TV, deleted from the Mac when the
command returns. `app` refuses a bundle that holds one, and so does every
package CI makes:

```bash
python3 scripts/port/rom_leak.py scan PATH...   # OK: no ROM in N files
```

scans files, folders, zips, tars, disk images and AppImages for a file of
a cartridge's size (12 MiB) or a release's SHA-1. CI scans each player
package before it is uploaded, and checks in a simulator that the game
without a ROM stops by name (`tvos_no_rom.py`). Never commit a ROM, or
anything made from one (`CONTRIBUTING.md`).

## What it lacks so far

- Saves are not synced through iCloud or backed up off the Apple TV.
- Only the owner's Apple TV 4K (third generation) has run it; no other
  model, and no tvOS before 27.2.
- Two controllers at once have not been seen on the device.
- The DualSense's touchpad, light bar and adaptive triggers are unused.
- No `Release` build has been measured; every check used `Debug`.
