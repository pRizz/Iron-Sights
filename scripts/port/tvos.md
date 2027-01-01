# Iron Sights on your Apple TV

> [!TIP]
> **Build it with an AI agent.** This guide is a run of Terminal commands
> and a few settings on your Mac and Apple TV. An AI coding agent (Claude
> Code, Codex or one like them) can run the commands for you, check each
> result, and tell you in plain words, one step at a time, the few things
> only you can do: sign in to Xcode, pair your Apple TV, choose your ROM.
> If you have never built software, do it this way. Open the agent on
> your Mac and give it this:
>
> ```text
> Help me build Iron Sights for my Apple TV and install it. If this
> folder is not a copy of https://github.com/pRizz/Iron-Sights, clone it
> first. Then read scripts/port/tvos.md and follow its section "With an
> AI agent": do every step you can yourself, and walk me through the
> steps that need me, one at a time.
> ```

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

## With an AI agent

This section is for the agent. A builder working by hand goes straight to
[What you need](#what-you-need).

**The job** is three sections in order: [What you need](#what-you-need),
[Build](#build), [Install and update](#install-and-update). It is done
when the check under `install` lists `io.github.prizz.iron-sights` on
the builder's Apple TV and the builder tells you the game has started
there: a progress screen on its first start, then the game's title
screens. The other sections are reference: read one when its subject
comes up, and [When a command fails](#when-a-command-fails) whenever one
does. The simulator and the device checks are development work that
takes up to 40 minutes; run them only when the builder asks.

In this guide "you" and "the builder" are the person you are helping.
"The owner" is the project's owner, whose Mac and Apple TV its times and
figures come from.

**How to work:**

- **Check before you ask.** "What you need" gives a command for each
  requirement the Mac can answer for. Run them all first, then ask the
  builder only for what is missing and for what has no command:
  Developer Mode on the Apple TV, and the ROM's path.
- **Run the commands yourself,** from the repository's root, one at a
  time. Each section says what a command prints when it has worked: see
  that before you run the next one.
- **Build while the builder works.** The first three Build commands
  (`sdl`, `cmake -S`, `cmake --build`) need only the Mac's tools, so run
  them as soon as those are there, whatever the builder is still doing.
- **Say what you are about to change, and go on when the builder
  agrees.** `brew install` puts software on their Mac. `profile`
  registers their Apple TV with their Apple developer team and makes a
  profile there. `tvos_update.py schedule` leaves a job on their Mac that
  builds and installs on a schedule: set it up only when the builder asks
  for it.
- **Hand the builder one step at a time,** in plain words, with the exact
  menu path, as if they had never opened Terminal. Wait until they say it
  is done, then run that requirement's check again.
- **Say how long a wait will be** before you start it: the Build section
  gives each command's time, and Xcode itself is a large download.
- **Keep the builder's answers for the whole job:** the ROM's path and
  the Apple TV's UDID go into the commands wherever they say `ROM` and
  `UDID`.

**Whose step it is:**

| Step | You, the agent | The builder |
|---|---|---|
| Xcode | check it; if it is missing, say so | install it from the App Store and open it once |
| CMake and Ninja | check them; `brew install cmake ninja` | install Homebrew first if `brew` is missing (its installer asks for the Mac's password) |
| Apple account | check for the signing identity | sign in to Xcode; make the identity there if there is none |
| Apple TV | find its UDID in `devicectl list devices` | pair it with the Mac and turn on Developer Mode |
| ROM | ask for its path and check its SHA-1 | supply their own ROM file |
| Build | every command | answer macOS's keychain prompt if one appears |
| Install | `install`, then the check that it is there | open Iron Sights on the Apple TV and say what they see |

**The builder's alone:**

- **The ROM.** Ask the builder where their ROM file is (dragging the
  file onto a Terminal window types its path) and use it where it lies:
  `install` is the one command that copies it, into the app it puts on
  their Apple TV, so it is never copied or moved by hand. A builder
  without a ROM has to supply their own before the job can go on; never
  download one or look for one online.
- **Passwords and codes.** The Apple account's sign-in, the Mac's
  password, the pairing code the television shows and the keychain
  prompt are typed by the builder into Apple's own windows. Tell them the
  window is coming and wait. A command that starts with `sudo` asks for
  the Mac's password in Terminal: give it to the builder to run in a
  Terminal window of their own.
- **The installed game.** Update it by running `install` over it, which
  keeps the saves. Removing the app from the Apple TV deletes them, so
  leave that to the builder.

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

Each requirement has a check: a command, and what it prints when the
requirement is met.

- **The source,** a copy of this repository on the Mac. In a copy,
  `git remote -v` names `pRizz/Iron-Sights`; bring an older one up to
  date with `git pull`. Without one, make it:

  ```bash
  git clone https://github.com/pRizz/Iron-Sights.git
  ```

  Every command in this guide runs from the folder the clone makes,
  `Iron-Sights`: the repository's root. Git comes with Xcode; on a Mac
  without it, `git` offers Apple's command line tools, which the builder
  accepts.
- **A Mac on Apple silicon with Xcode** (from the App Store; open it once
  so it installs its components), CMake 3.16 or later, Ninja and Python 3
  (`brew install cmake ninja`; Homebrew itself is from
  [brew.sh](https://brew.sh)). The tvOS SDK comes with Xcode; the
  simulator's runtime is a separate download in Xcode's Settings >
  Components, needed only for the simulator.

  ```bash
  uname -m                                    # arm64
  xcodebuild -version                         # 26.6, 27.2 and 27.3 have built it
  xcrun --sdk appletvos --show-sdk-version    # the tvOS SDK's version
  cmake --version                             # 3.16 or later
  ninja --version
  python3 --version
  ```

  If `xcodebuild` answers with an error about the command line tools,
  Xcode is not installed, or is not the selected developer folder: after
  installing it, `sudo xcode-select -s /Applications/Xcode.app` selects
  it and asks for the Mac's password.
- **An Apple account signed in to Xcode** (Xcode > Settings > Accounts)
  with a developer team. `profile` below has Xcode make a development
  profile with it: the owner's account is in the paid Apple Developer
  Program, whose profiles last a year. A free account's profiles last
  seven days and have not been tried. The tools sign with the account's
  Apple Development identity, which must be in the login keychain before
  `profile` runs:

  ```bash
  security find-identity -v -p codesigning | grep -c "Apple Development"    # 1
  ```

  With `0` there is no identity yet: in Xcode > Settings > Accounts,
  choose the team, then Manage Certificates, and add an Apple Development
  certificate. That path has not been walked for this guide, since the
  owner's Mac already had its identity. More than one is not yet
  supported ([What it lacks so far](#what-it-lacks-so-far)).
- **Your Apple TV, paired with the Mac** and on the same network: on the
  Apple TV, Settings > Remotes and Devices > Remote App and Devices; on
  the Mac, Xcode > Window > Devices and Simulators, where it appears,
  to be paired by typing in the code the television shows. Developer
  Mode must be on (tvOS asks once the Mac has paired; Settings > Privacy
  & Security > Developer Mode); no command on the Mac shows it. Find its
  identifier, the UDID, with:

  ```bash
  xcrun devicectl list devices
  ```

  The UDID is the Identifier column (without "(UDID)") of the row whose
  last column (Fidelity; Reality in Xcode 27.2) is `physical` and whose
  model is an Apple TV; a ready Apple TV's State is `connected`. A State
  of `available (paired)` is an Apple TV the Mac knows but is not
  connected to at that moment; the commands below have not been tried
  from it, so if one gets no answer, wake the Apple TV with its remote
  and list again. The same list holds simulators and other devices.

- **Your own ROM** of GoldenEye 007: the US, European or Japanese release,
  as `.z64`, `.v64` or `.n64`. It stays on your Mac and goes only into
  the copy installed on your Apple TV. To check a `.z64` dump, compare
  its SHA-1 with the first word of `ge007.u.sha1`, `ge007.e.sha1` or
  `ge007.j.sha1` at the repository's root:

  ```bash
  shasum -a 1 "ROM"
  cut -d' ' -f1 ge007.u.sha1 ge007.e.sha1 ge007.j.sha1
  ```

  The first line's first word is the same as one of the three under it.
  A `.z64` that matches none is not one of the three releases: say so
  and ask for another dump. A `.v64` or `.n64` dump is the same game in
  another byte order, which the game reads as it is, but its SHA-1
  differs and cannot be checked this way: go on without the check.
- **A controller or the Siri Remote.** A PS5 DualSense or another
  controller tvOS supports, paired in Settings > Remotes and Devices >
  Bluetooth, plays best; the remote plays every screen.

## Build

Run these from the repository's root. `UDID` is your Apple TV's
identifier and `ROM` your ROM's path, in quotes, since a ROM's name
usually has spaces and brackets. The times are the owner's Mac's, from a
fresh clone.

```bash
# SDL3 for the Apple TV, with OpenGL ES compiled in and the Menu patch
# (about 20 s; reused while its inputs are unchanged). It downloads SDL
# 3.4.18's pinned source archive (16 MB) once to
# build/tvos/deps/downloads/sdl.tar.gz and checks its SHA-256, or takes the
# macOS build's copy in build/mac/deps/downloads; without a network, put
# that archive there yourself.
python3 scripts/port/tvos_build.py sdl --sdk appletvos

# The game for the Apple TV (seconds to a few minutes, by your cores).
cmake -S . -B build/tvos/video-device -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DGE_TVOS_SDK=appletvos -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON
cmake --build build/tvos/video-device

# The development profile, made by Xcode with your account (4 s; once a
# year). It prints the profile's name and expiry.
python3 scripts/port/tvos_build.py profile --device UDID

# The app, signed with your Apple Development identity and a profile that
# lists your Apple TV (3 s).
python3 scripts/port/tvos_build.py app --sdk appletvos --device UDID
```

Run them one at a time. A command has worked when it exits with status 0
and its output ends as this says:

| Command | Its output ends with |
|---|---|
| `sdl` | the SDL3 folder's path, `.../build/tvos/deps/appletvos` |
| `cmake -S` | `Build files have been written to: .../build/tvos/video-device` |
| `cmake --build` | `OK: N weak references, 0 strong` |
| `profile` | the profile's name, `tvOS` and `expires` with its date |
| `app` | the app's path, `.../build/tvos/app-device/IronSights.app` |

The link's `OK` line counted 702 weak references at the time of
writing: the link check fails on any symbol tvOS 17 would lack. Three
warnings before it are expected: a null character in a character literal
in `port_mission_record_card.c`, far above the log's end, and the
linker's notes that
`-undefined dynamic_lookup` is deprecated on tvOS and that it reduced a
section's alignment. Every check so far has used the
`Debug` build type, and the frame times TV-004 measured are its. `app`
refuses, with an error and no app, a bundle that holds a ROM-sized file or
a ROM's SHA-1, and a profile that is expired, for another app or team, or
(with `--device`) does not list your Apple TV; it prints nothing for
these checks when they pass.

`profile` builds a small project in `scripts/port/tvos/profile/` with
`xcodebuild -allowProvisioningUpdates`, so Xcode registers your Apple TV
with your team and makes "tvOS Team Provisioning Profile: *". The team is
that of the one Apple Development identity in your login keychain; with
several, signing stops and says so, and choosing one is not yet
supported. macOS may
ask once for your login keychain's password so that `codesign` can use
your identity: that prompt is yours to answer. No tool reads a key or a
password.

## Install and update

```bash
python3 scripts/port/tvos_build.py install --rom "ROM" --device UDID   # 2 s
```

It ends `installed io.github.prizz.iron-sights on UDID`. To see that the
app is there:

```bash
xcrun devicectl device info apps --device UDID | grep -i iron
```

No output means the app is not installed. Then open Iron Sights from the
Apple TV's Home screen: its first start makes the weapon icons behind a
progress screen ([Playing](#playing)).

`install` copies the app to `build/tvos/stage/`, puts your ROM in the
copy at `Data/rom.z64`, signs the copy again, installs it on your Apple
TV over any earlier one, and deletes the copy, after a failure too. The
app is `io.github.prizz.iron-sights`; it appears on the Home screen as
Iron Sights.

**To update,** pull, run the Build section's `sdl`, `cmake` and `app`
lines again (`sdl` reuses what is current, and the configure line is
quick), and run `install` again; `profile` is needed only when `app`
says the profile has expired
([When a command fails](#when-a-command-fails)). Installing over the app
keeps your saves and settings. The app's build is the game's build
number, the one About / Build Info shows with the commit: the list above
gives it after the version, as in `1.0` and `1137`. **Do not delete the app
from the Home screen** unless you mean to lose them: deleting an app on
tvOS deletes its data.

### Updating on a schedule

`tvos_update.py` keeps the Apple TV at `main`'s tip without anyone at the
Mac. It is optional, and it follows `main` as it is pushed, whatever CI
says of a commit.

```bash
# Every day at 04:00. --at HH:MM is another time, by the Mac's clock and
# time zone; --days mon,fri is those days only.
python3 scripts/port/tvos_update.py schedule --rom "ROM" --device UDID
# The schedule, what it last installed, and main's tip.
python3 scripts/port/tvos_update.py status
# One run now.
python3 scripts/port/tvos_update.py run --rom "ROM" --device UDID
python3 scripts/port/tvos_update.py unschedule
```

`schedule` ends `scheduled io.github.prizz.iron-sights.tvos-update daily
at 04:00` (or `mon, fri at 09:00`) with the paths below. Run it again to
change the time or the days. It needs the Build section to have worked
once on this Mac (the tools, the signing identity and the profile), and
it asks nothing of the Apple TV.

Each run asks GitHub for `main`'s tip. When that is the commit it last
installed and the Apple TV still reports that build, it does nothing.
Otherwise it builds that commit, runs `install`, which keeps the saves,
and checks that the Apple TV then reports the new build.

- **Its own checkout.** It builds in a linked worktree beside the
  repository, `REPOSITORY-tv-update` (`--checkout` for another place),
  which `schedule` or the first `run` makes; a first build there compiles
  everything. Your own checkout, its branch and its build trees are not
  touched, except that the fetch moves your `origin/main`. Leave the
  update's checkout alone: a run refuses one with local changes.
- **What it has installed** is that checkout's
  `build/tvos/update/installed.json`, the commit and its build number.
  A build you install by hand reports another number, so the next run
  replaces it with `main`'s tip. One with the same number (a branch as
  many commits long, or the tip's tree with changes) stays until `main`
  next moves.
- **launchd, not cron.** The job is the agent
  `~/Library/LaunchAgents/io.github.prizz.iron-sights.tvos-update.plist`.
  A cron job could not sign the app, having no login keychain, and would
  miss a time the Mac slept through; launchd runs a missed job when the
  Mac next wakes, and the job holds the Mac awake until it ends. It runs
  only while you are logged in.
- **A run that skips** writes why and tries again at its next time: GitHub or
  the Apple TV did not answer (the Mac away from home, say), or Iron
  Sights is open on an Apple TV that is awake, since an install ends the
  game. A sleeping Apple TV is updated, with the game left open or not.
- **An install wakes a sleeping Apple TV,** to its Home screen, and with
  it a television that follows the Apple TV; the queries before it do
  not. It sleeps again by its own Settings > General > Sleep After. The
  Mac cannot put it back to sleep: `devicectl` has no command for that,
  and a Shortcut's Sleep Apple TV action does not run on macOS ("a
  required app is missing"). So on a night when `main` has moved, the
  television may come on at the job's time.
- **A run that fails** (the build, the signing, the install, a profile
  that has expired) posts a notification on the Mac and leaves the Apple
  TV as it was. `~/Library/Logs/Iron Sights/tvos-update.log` has a line
  or two for each run, and the checkout's
  `build/tvos/update/last-build.log` the last build's output.
- **The job runs the checkout's copy** of `tvos_update.py`, the one from
  the commit it last built, so a change to the tool takes effect an
  install later. After moving the ROM, the repository or the tools, run
  `schedule` again: the agent holds their paths.

## When a command fails

A `tvos_build.py` command that fails ends with a Python traceback whose
last line is the message. Find it here, do what the row says, and run
the same command again, once: a second failure of the same kind goes to
the builder as it is.

| The message has | What it means | What to do |
|---|---|---|
| `0 Apple Development identities in the keychain` | Xcode has made no signing identity | the builder makes one in Xcode ([What you need](#what-you-need)) |
| `N Apple Development identities in the keychain`, N above 1 | the tools cannot choose among several | not yet supported ([What it lacks so far](#what-it-lacks-so-far)) |
| `no tvOS profile signs io.github.prizz.iron-sights`, with each profile's reason | no profile yet, or it has expired, is for another app or team, or does not list this Apple TV | run `profile`, then `app` and `install` |
| `devicectl ... no answer in N s` | the Apple TV is asleep or off the network | the builder wakes it with its remote and sees its Home screen |
| `devicectl ... failed (N):` and devicectl's own last line | the call reached devicectl and was refused | see that `xcrun devicectl list devices` shows the Apple TV `connected`; its pairing is in [What you need](#what-you-need) |
| `the staged copy ... could not be removed` | `install` could not delete its copy, which holds the ROM | delete the folder the message names, under `build/tvos/stage` |

When `profile` fails inside `xcodebuild`, Xcode's own message is above
the traceback; the account, the team and the Apple TV's registration it
may name are the builder's to settle in Xcode. Give the builder any
failure without a row here as it is, with its last lines.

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

### Achievements

A build made with `-DGE_RETROACHIEVEMENTS=ON` has RetroAchievements
(FORK-136, RA-TV); no build has it by default. The scheduled update
above installs one with it (since 2026-12-24, when the owner marked
RA-TV done), from the second install after that change, since the job
runs the copy of the tool it last built. For a build by hand, add the
switch to the `cmake -S` line under "Build". Log in from Options >
Achievements with the remote on the on-screen keyboard: the name, then
the password, which is sent once and never kept.

The login is a token in `Data/RetroAchievements/login.ini`. It is kept
in the system's preferences with the saves, readable by the game alone,
so it survives tvOS emptying the caches; logging out removes it from
both places at once. The achievements' badge pictures stay in the
folder only and are fetched again when they are gone. There is no View
on RetroAchievements row: an Apple TV has no browser.

`python3 scripts/port/tvos_sim.py run -- python3
scripts/port/ra_stub_server.py --exe build/tvos/ra-test/IronSights`
runs a test build (`-DGE_RA_TEST=ON` as well) against a stand-in server
in the simulator, with your ROM in `GE_ROM`; it takes about six
minutes.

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
- **HDR Output** (TV-006, FORK-082; tvOS 26 or later, and not yet on
  `main`): Iron Sights > Graphics > HDR Output shows the
  picture brighter than white on an HDR television, and HDR Brightness
  below it sets how much of that range the whole picture takes (75% to
  start; 0% leaves white where it was and lifts highlights only). A new
  install starts with HDR Output on (2026-12-20). The
  game asks the television for its HDR mode while HDR Output is on, so
  the screen goes black for about two seconds when it is turned on or
  off. For that, turn on **Match Dynamic Range** on the Apple TV
  (Settings > Video and Audio > Match Content), or set its Format to an
  HDR one. With neither, the television stays in SDR and the picture
  is blown out (the owner saw it on 2026-12-20); the game cannot tell,
  so the row's help line says what to set. The owner kept the default
  on all the same. tvOS does not
  say how bright the television can go, so highlights are taken to reach
  4 times white. It is best with Tone Mapping on. It costs frames: a
  light level holds 60 a second, Dam falls from 59 to about 51 and four
  players on Temple from 50 to 36, each measured after a rest (FORK-082
  has the runs and where the time goes).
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
python3 scripts/port/tvos_build.py run --rom "ROM"            # 90 s, a screenshot in build/tvos/run
python3 scripts/port/tvos_build.py check-storage --rom "ROM"  # OK: restored N files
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
python3 scripts/port/tvos_build.py app --sdk appletvos --check --device UDID
python3 scripts/port/tvos_build.py device-run --rom "ROM" --device UDID --seconds 60
python3 scripts/port/tvos_build.py device-bench --rom "ROM" --device UDID --lowres 1080
python3 scripts/port/tvos_build.py device-smoke --rom "ROM" --device UDID
python3 scripts/port/tvos_build.py check-storage --rom "ROM" --device UDID
```

`device-bench` and `device-smoke` take `--ini K=V`, a `[display]` line
for the run's `midas.ini` (`--ini hdr_output=1`). `device-bench` runs
with HDR Output off unless that key is given; `device-smoke` runs with
what a new install has, HDR Output on. What ran before a
`device-bench` run changes it: the Apple TV slows by about 40% when
heavy runs follow each other (one scene took 21.9 ms, then 26.9, 29.1
and 30.2 over four runs of two builds) and two idle minutes restore it
(FORK-082). Leave two idle minutes before each run and alternate the
builds being compared.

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
- HDR Output has run on one Apple TV and one television. Leaving for the
  Home screen and coming back with it on, a television without HDR, Dolby
  Vision and tvOS 26 itself have not been tried. Its cost in frames has
  not been reduced: the last pass, tvOS's showing of the 4K float layer
  and the second swap share it (FORK-082).
- The app's build number is a count of commits. A branch's build, or
  one from a tree with uncommitted changes, can carry the number of a
  build of `main`; About / Build Info tells them apart.
- The tools sign with the login keychain's one Apple Development
  identity; with several there is no way to choose.
