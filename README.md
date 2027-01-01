# Iron Sights

<!-- bright-builds-rules-readme-badges:begin -->

<!-- Managed upstream by bright-builds-rules. If this badge block needs a fix, open an upstream PR or issue instead of editing the downstream managed block. Keep repo-local README content outside this managed badge block. -->

[![GitHub Stars](https://img.shields.io/github/stars/pRizz/Iron-Sights)](https://github.com/pRizz/Iron-Sights)
[![License](https://img.shields.io/github/license/pRizz/Iron-Sights?style=flat-square)](./LICENSE)
[![Bright Builds: Rules](https://raw.githubusercontent.com/bright-builds-llc/bright-builds-rules/main/public/badges/bright-builds-rules-flat.svg)](https://github.com/bright-builds-llc/bright-builds-rules)
[![OpenLinks profile](https://img.shields.io/badge/OpenLinks-profile-0F172A)](https://openlinks.us/)

<!-- bright-builds-rules-readme-badges:end -->

Iron Sights is an independent fork of [Project Midas](https://github.com/murkantor/Project-Midas), adding modern aiming, movement, and HUD options to the GE PC port. This fork is maintained separately from upstream.

## Download

<!-- Buttons drawn by scripts/port/make_brand_art.py; test_readme_downloads.py checks each link against the release. -->
<p align="center">
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-windows-x86.zip"><img src=".github/readme/windows.svg" width="260" alt="Download for Windows"></a>
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-macos-arm64.dmg"><img src=".github/readme/macos.svg" width="260" alt="Download for macOS (Apple Silicon)"></a>
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-x86_64.AppImage"><img src=".github/readme/linux.svg" width="260" alt="Download for Linux (x86_64 AppImage)"></a>
  <br>
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-steamdeck-i686.zip"><img src=".github/readme/steamdeck.svg" width="260" alt="Download for Steam Deck"></a>
  <a href="https://prizz.github.io/Iron-Sights/"><img src=".github/readme/browser.svg" width="260" alt="Play in your browser"></a>
  <a href="scripts/port/tvos.md"><img src=".github/readme/appletv.svg" width="260" alt="Apple TV: build it yourself, on a Mac with Xcode and an Apple developer account (guide)" title="Apple TV: build it yourself, on a Mac with Xcode and an Apple developer account (guide)"></a>
</p>

<p align="center">
  Other builds:
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-windows-x64.zip">Windows x64</a> ·
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-x86_64.tar.gz">Linux x86_64 tar.gz</a> ·
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-i686.AppImage">Linux i686 AppImage</a> ·
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-i686.tar.gz">Linux i686 tar.gz</a> ·
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-steamdeck-x86_64.zip">Steam Deck 64-bit</a> ·
  <a href="https://github.com/pRizz/Iron-Sights/releases/latest">All files and checksums</a>
</p>

Every download needs your own unmodified GoldenEye 007 USA ROM; none is included.
See [Install and play](#install-and-play) for where to put it on each platform,
and which builds keep suspend points.

<sub>Windows is a trademark of the Microsoft group of companies. macOS, Apple TV and
the Apple logo are trademarks of Apple Inc. Steam and Steam Deck are trademarks of
Valve Corporation. Linux® is the registered trademark of Linus Torvalds. Tux is by
Larry Ewing, made with The GIMP. Iron Sights is not affiliated with or endorsed by
any of them. Logos from Simple Icons and Bootstrap Icons.</sub>

[![Watch on YouTube: Iron Sights, aim down sights and more for the GoldenEye 007 PC port](https://img.youtube.com/vi/lq_tJ_B7bDY/maxresdefault.jpg)](https://youtu.be/lq_tJ_B7bDY)

**[▶ Watch on YouTube: Aim Down Sights and More for the GoldenEye 007 PC Port (3 min)](https://youtu.be/lq_tJ_B7bDY)**

Earlier video: [ADS Update — Hands, Better Sights & Sniper Scope Zoom (60 FPS)](https://youtu.be/dI-G7Lo12hA)

**[See the full list of changes from upstream →](FORK_CHANGES.md)** — the maintained inventory of this fork's additions, modifications, settings, and fixes.

**[What's new, day by day →](WHATS_NEW.md)** — one line for each change you can notice in the game.
The game has the same list under Iron Sights > System > What's New, and after an update the
file-select screen shows a What's New notice that opens the changes since your last build.

This fork includes upstream **1.1.0** (upstream `main` at `9930e8cc`): Co-Op
in split screen, four new multiplayer modes, gyro aiming, License to Kill and
Dark LTK, and the move to SDL3. Upstream's Vulkan renderer is left out. See the
inherited [changelog](CHANGELOG.md). Optional Weapon FOV applies in hip fire and blends
back to the calibrated scene projection for ADS; HUD Scale also scales our
vector sights. Existing ADS, HUD and browser controls retain their defaults.

## Install and play

The buttons under [Download](#download) fetch the newest build for each platform. [Release details and provenance](https://github.com/pRizz/Iron-Sights/releases/latest) · [Build status](https://github.com/pRizz/Iron-Sights/actions/workflows/windows-release.yml)

**Windows:**

1. Download **Iron-Sights-windows-x86.zip** and **extract the entire ZIP** into a writable folder, such as Documents. Keep `SDL3.dll` beside the executable. GitHub's “Source code” archives are for building, not playing.
2. Double-click **IronSights.exe**. With no ROM yet, it opens a window that asks for one: drop your own **unmodified GoldenEye 007 USA ROM** (`.z64`, `.v64`, or `.n64`) on it, or choose the file there. The game copies it into the extracted **Data** folder and starts; you can also put the ROM in **Data** yourself. Extract zipped ROMs first. No ROM is included or downloaded by the game.
3. On first launch, the game prepares weapon icons from your ROM in the background (a few seconds) and caches them locally. No Python, compiler, administrator access or asset downloads are required; a mission started before they are ready shows weapon names.

Windows 10/11, an x86-compatible CPU and an OpenGL 3.3-capable graphics driver are required. The 32-bit build also runs on 64-bit Windows. These are continuously published development builds from successful pushes to `main`.

**Windows x64:** [Iron-Sights-windows-x64.zip](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-windows-x64.zip) is a native 64-bit build of the same game for 64-bit Windows 10/11, installed the same way. It plays the same game as the 32-bit one (matched against the 64-bit Linux build stream for stream) and ran 6 to 14% faster on the benchmark's test machine, but it has no suspend points (campaign saves work), so the x86 ZIP stays the default and the one with suspend points. Keep the two in separate folders.

**Linux i686:** [portable tar.gz](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-i686.tar.gz) · [AppImage](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-i686.AppImage). Both require glibc 2.35+, a 32-bit loader/OpenGL driver stack and the system's 32-bit C++ runtime (`libstdc++6:i386` and `libgcc-s1:i386` on Ubuntu or Debian); this change from bundled copies has not yet been confirmed on a system with Mesa 25. Extract the tarball and run `./IronSights`, with your ROM in its `Data` folder. The AppImage uses `${XDG_DATA_HOME:-$HOME/.local/share}/iron-sights` for writable data and the ROM; mark it executable before launching. See the included `START-HERE.txt`. The AppImage packages the same 32-bit game. The i686 packages keep suspend points.

**Linux x86_64 (64-bit):** [portable tar.gz](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-x86_64.tar.gz) · [AppImage](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-linux-x86_64.AppImage). A native 64-bit build: it requires an x86_64 Linux with glibc 2.35+ and OpenGL 3.3 drivers, takes the C++ runtime from your distribution, and needs no 32-bit libraries. It runs the same way and shares the AppImage data folder with the i686 AppImage. Suspend points are unavailable in 64-bit builds; campaign saves work. It has run on GitHub's x86_64 runner and in one WSL session on Windows 11 (an RTX 3070, through Mesa's d3d12 driver), not yet on a native Linux desktop; see its `START-HERE.txt`. Known issue: under WSL with NVIDIA's driver, quitting the game ends in a crash inside the driver (exit status 139). WSL is not a way to play this build: mouse-look cannot be played under WSLg, and there the game reaches the graphics card only with `GALLIUM_DRIVER=d3d12` (and, beside an Intel chip, `MESA_D3D12_DEFAULT_ADAPTER_NAME=NVIDIA`); without them it draws with Mesa's software renderer.

**Steam Deck / SteamOS:** [Steam Deck ZIP](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-steamdeck-i686.zip) packages the same i686 game with a `run.sh` launcher. Extract it to a writable folder, put your ROM in `Data`, then run `sh run.sh` in Desktop Mode. The ZIP includes Gaming Mode setup steps and a `set-steam-art.py` helper that gives the Steam shortcut its icon, cover and library artwork. It still needs the system's 32-bit loader, glibc 2.35+, 32-bit C++ runtime and 32-bit OpenGL drivers; a Steam Deck device test remains pending. A 64-bit [Steam Deck ZIP](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-steamdeck-x86_64.zip) packages the x86_64 game the same way, without 32-bit libraries and without suspend points; it has not been run on a Steam Deck either.

**macOS (Apple Silicon):** [disk image](https://github.com/pRizz/Iron-Sights/releases/latest/download/Iron-Sights-macos-arm64.dmg). Open it, drag **Iron Sights** onto **Applications** and open it there. It needs macOS 11 Big Sur or later on a Mac with Apple Silicon (M1 or newer); Intel Macs are not supported. The app and the disk image are signed with a Developer ID and notarized by Apple, so they open with a double click. With no ROM yet, it opens a window that asks for one: drop your ROM on it, or choose the file there, and the game copies it into `~/Library/Application Support/Iron Sights/Data` and starts. You can also put the ROM in that folder yourself (Finder: Go > Go to Folder, or the window's Open Data Folder). It has run on macOS 15 and 27; macOS 11 to 14 are supported but untested. The Mac build updates itself: when it starts, at most once every twelve hours, it checks GitHub, installs a newer build and restarts into it, and your folder is kept. A copy that cannot replace itself where it is, such as one run from the disk image, moves itself to Applications when an update is waiting, without asking, and says so once; the old copy stays where it was: eject the disk image, or delete the copy if it was in a folder. Turn this off, or down to Notify, in **Iron Sights > System > Updates**. A Mac build without that page is too old to update itself: replace it by hand once. It has no suspend points; campaign saves work. See the `START-HERE.txt` in the disk image.

**Apple TV:** a build you make on your own Mac and install on your own Apple
TV with your own ROM; there is no download or App Store version. You need a
Mac on Apple silicon with Xcode and an Apple developer account signed in to
Xcode: the owner's is in the paid Apple Developer Program, whose signing lasts
a year; a free account's seven-day signing has not been tried. How to build,
install and update it is in [the Apple TV guide](scripts/port/tvos.md), and the
work behind it in [the Apple TV plan](scripts/port/apple_tv_plan.md).

For the embedded build time, commit and clickable source/build/release links, open **Options > Iron Sights > System > About / Build Info**; the watch has the same entry under Gameplay > Iron Sights. Windows links are blue and underlined and open in your default browser. Local or modified builds are labeled accordingly. The release page supplies signed provenance, hashes and build-input details; see [verification and maintainer instructions](scripts/port/releases.md).

To update by hand, replace the supplied program files while keeping **Data** and **midas.ini**. Normal campaign saves and profiles are separate from executable-specific suspend points.

## Play the browser preview

**[PLAY IN YOUR BROWSER](https://prizz.github.io/Iron-Sights/)** with your own stock US ROM. The desktop preview runs locally through WebAssembly and remembers your ROM, campaign saves, profiles and settings on this device. GoldenEye's four-save Files screen has **Import Save** and **Export Save** beside Copy, Erase, Options and Exit Game. Backups include all campaigns, profiles and settings; importing confirms replacement and restarts safely. The ROM stays separate. Chrome, Edge and Firefox have been tested; Safari is experimental.

On phones and tablets, touch controls turn on automatically. Startup, mission
selection and briefings use the cursor: drag to move it and tap to select.
Tap a slider such as Music Volume to edit it, then drag sideways or use − / +;
Done keeps the value and Cancel restores it. Long pick lists scroll with ▲ / ▼,
a rebind row offers Unbind and Cancel while it waits for a key, and the Files
screen's Erase prompt answers by tapping cancel or confirm. Drag along a 007-mode
bar to set it. Multiplayer screens built for controllers, such as Player Options,
show an on-screen D-pad with A, B and Start. When naming a layout, weapon set
or saved settings, tap **Phone keyboard** to type with your phone's keyboard; the
name shows in a bar at the top while you type.
Controller buttons stay hidden through cutscenes, then fade in when the game
hands control to you. Move with the left
thumbstick and drag any free screen area to look. **Touch layout** defaults to **N64
controller**, with blue A, green B and red Start in a vertical column (Start on
top, A on the bottom), beside gray Z on the right.
Hold/drag Z to shoot and turn; the gray rectangular **R** toggles ADS, and the weapon icon switches
weapons. You can also tap a free screen area, then touch it again and hold to fire while
that finger keeps aiming (**Double-Tap Fire** under Iron Sights > Aiming and Movement,
on by default; a single tap never fires). The controls rest at half strength while you play and
brighten to 80% under your finger (**Touch Controls Opacity** under Iron Sights > HUD
Additions: 25-100%). Pressing a button on a connected controller hides the touch controls;
tap the screen to bring them back (**Hide Touch With Controller**, same page, on by
default). Start opens the watch; A/B navigate its menus. Choose **Modern actions** in
settings for the previous Fire/Use/Reload controls and More tray. Touch controls
sit farther inside the safe screen edges. The mobile overlay omits browser
Pause/Options buttons and leaves gaps between controls available for gestures.
Hints near the top disappear after five seconds in missions or three in menus.
Use Start or Watch for the native pause menu. The
retained launcher has an
**On-screen touch controls** switch and saves the chosen layout. Mobile viewport tests are automated;
physical iPhone/iPad/Android performance and compatibility remain experimental.

Successful `main` builds deploy automatically to GitHub Pages. See [compatibility and measured limits](scripts/port/web_compatibility.md), [browser build instructions](web/README.md) and [milestone evidence](scripts/port/web_target_progress.md). Browser suspend points and offline application support are deferred.

## What's different in this fork?

The settings this fork adds are on the **Iron Sights** page: **Options > Iron Sights** on the main menu, and **Gameplay > Iron Sights** on the watch during a mission. Where this page says Iron Sights > System, start from there.

- **Aim down sights (ADS):** right-click ADS by default, individual sight alignment for 20 supported firearms, a sight picture for the taser (prongs either side of the aim point) and the watch laser (watch face just below it), and half-speed movement while aiming. Added hands and forearms support guns that originally lacked them. Rifle ADS arms, native pistol forearms and the karate-chop arm match the mission's watch-arm wardrobe with original fabric/skin textures and rolled or long sleeves. Unarmed HUD icons match that outfit too. The original red reticle mode remains selectable.
- **Sniper scope and wheel zoom:** aim through a centered scope, turn the whole view with the mouse, and adjust magnification with the mouse wheel.
- **Shift to sprint:** hold Left Shift to sprint; a gameplay setting can restore the original slow-walk behavior.
- **Sharper sights and combat feedback:** smooth reticles, optional hit markers, and directional damage indicators.
- **Objective notifications:** named alerts show when mission objectives are completed or failed.
- **Weapon inventory HUD:** a compact strip highlights your selected weapon, supports text or rendered model icons, and fades while idle.
- **Always-visible health and armor:** persistent gauges become thinner and dimmer between hits; the original temporary display is also available.
- **Fonts (Original by default):** **Iron Sights > System > Fonts** chooses **Original** or **Enhanced**. Our own MIT-licensed fonts (a squared title font and a grotesque body font, drawn as sharp distance fields) are in the code but hidden for now, because they still have deficiencies; see the [open assets plan](scripts/port/open_assets_plan.md). **Enhanced** draws both fonts from Carnivorous's CC0 GEPD redraw, which Iron Sights does not bundle: **Iron Sights > System > Enhanced Fonts** (also **Get Enhanced Fonts** in the Options folder until they are installed) downloads its 186 font images (250 KB) from GitHub when you choose Download there, in the browser version too, or you can copy them into `Data/FontPacks/gepd/` yourself (for example with `python scripts/port/enhanced_fonts_pack.py install --dest Data/FontPacks/gepd`). **Text Antialiasing** (on by default, beside Fonts) keeps small Enhanced text smooth with any Texture Filter. See the [font styles plan](scripts/port/font_styles_plan.md).
- **HD textures (Windows and Linux):** Iron Sights includes no texture pack. **Get HD Textures** in the Options folder (also **Iron Sights > System > HD Textures**) downloads intermissionfb's [GoldenEye 007 HD](https://github.com/GhostlyDark/GoldenEye-007-HD) pack, 150 MB, from its makers' GitHub when you choose Download; or put its PNG version's ZIP (`...-gliden64-png-hd.zip`), or the extracted folder, in `Data/TexturePacks` yourself. **Texture Pack** set to **HD** (the default) draws its campaign environment textures, the gunbarrel intro, sky clouds, explosions, smoke and bullet-impact effects, and the HUD's ammo icons. Any other GLideN64 PNG pack in that folder is a custom pack, used for every texture it names and ahead of the download: for example the artist repository's own ZIP (**Code > Download ZIP**, with more textures than the release) or a pack you are making, whose saved PNGs show up within seconds. **Iron Sights > System > Custom Texture Packs** explains this in the game, shows how many custom textures were found, and opens the folder. A custom pack's images load in the background and are reduced to HD size (at most 8x the original), so very large art appears a moment after a level starts. **Close HD Matches** (on by default, beside Texture Pack) also gives HD art to 17 textures whose colours only roughly match the pack's; turn it off to keep those originals. The first-person weapon and hands always keep their original look.
- **Fog (on by default):** **Iron Sights > System > Fog** turns the levels' distance fog off. How far you can see and how far guards see you stay the same.
- **Debug Position (off by default):** **Iron Sights > System > Debug Position** shows your room, x/y/z position, heading and pitch across the top of the view, and turns on or off while you play. The `GE_DEBUGPOS` environment variable still overrides it (`0` hides it, anything else shows it).
- **Skip Intro (off by default):** **Port Options > Tweaks > Skip Intro** starts the game at the file select: the legal screen is shown, then the logos, the gun barrel and the GoldenEye logo are left out, and a press ends the legal screen early. Left idle, the file select still plays the whole intro and the demos.
- **Graphics (on by default on Windows, Linux and desktop browsers, with the Vibrant Look):** **Iron Sights > Graphics** adds **Tone Mapping** (the 3D view regraded for richer colour and contrast without darkening it, with **Brightness**, **Contrast**, **Intensity**, **Vibrance**, **Clarity**, **Sharpen**, **Glow**, **Saturation**, **Temperature**, **Split Tone**, **Fade**, **Vignette**, **Film Grain**, **Auto Exposure** (eye adaptation: bright snow and walls are brought down, dark levels stay dark) and **Adaptation Speed** sliders, and **Looks** that set them all at once: Natural, Vibrant, Cinematic, Noir, Muted, Cold War, Warm Retro and Dark; the HUD keeps its colours), **Baked Lighting** (ray-traced shadowing in corners and under objects, with a touch of colour from nearby surfaces, baked into each level as it loads), **HDR Output** (Windows, while Windows HDR is on: graded highlights brighter than white, with **HDR Peak Brightness** and **HDR Paper White**; on a Mac, as far as the screen has headroom above white, which an XDR display always has and another gains as it is dimmed, starting with the launch after it is first turned on, with **HDR Brightness** for how much of that range the whole picture takes; on an Apple TV with tvOS 26 or later, on an HDR television, which changes to its HDR mode while it is on, with **HDR Brightness** too) and **Gun and Hands** (whether these also reach your gun, hands and arms). Tone Mapping and Baked Lighting start on, and so does HDR Output on Windows, a Mac and an Apple TV, which changes nothing on a screen that cannot show HDR; turn Tone Mapping off for the original look. In the browser they start off on phones and tablets: an older iPad could not draw its full landscape picture 60 times a second with Tone Mapping on. If you turn it on there and the picture becomes slow, the page says so once. See [Graphics hotkeys](#graphics-hotkeys).
- **Suspend points:** four manual slots, quicksave/quickload, and undo-load for solo missions (Windows and the i686 Linux and Steam Deck builds; 64-bit builds have none).
- **RetroAchievements (casual mode):** log in under **Options > Achievements** to earn the GoldenEye 007 set's achievements on your RetroAchievements account, with pop-ups, challenge marks and a list by mission. Not in the browser build. See [RetroAchievements](#retroachievements).
- **Reinforcements (Original by default):** each mission's difficulty page sets how many extra guards come after you: **Original**, **Relentless**, or **Relentless 2x**, **5x** or **10x**, through clones of guards who hear you and fresh guards sent from out of sight once you are spotted. See [Reinforcements](#reinforcements).
- **Headshots Only (off by default):** a second row on each mission's difficulty page makes only your head hits hurt guards. Runs completed this way get their own best-times column. See [Headshots Only](#headshots-only).
- **Visual Dead Bodies Kept (100 by default, Original in the browser):** solo missions keep dead guards where they fall instead of fading them out. **Iron Sights > Enemies** sets how many, **100**, **500**, **1000** or **5000 (unstable)**, or **Original** for none, with **Dead Bodies Shootable** (on by default) for whether they take your shots. See [Dead bodies](#dead-bodies).

See [Playing](#playing) below for controls and settings.

The underlying port is a work in progress built from the N64 decompilation. It runs on Windows and Linux and reads its game data from your own copy of the US cart.

## Download counts

<!-- Drawn every night by scripts/port/download_stats.py on the download-stats branch (FORK-145). -->
<p align="center">
  <a href="https://github.com/pRizz/Iron-Sights/tree/download-stats"><img src="https://raw.githubusercontent.com/pRizz/Iron-Sights/download-stats/downloads.svg" width="880" alt="Chart of Iron Sights downloads over time: the total, and Windows, Linux, Steam Deck and macOS, counted every night"></a>
</p>

How many times the game's packages have been fetched from this repository's releases, all
builds together, as GitHub counts them: a new player, the game updating itself and a mirror
all count the same, and the browser version is not a download. GitHub keeps only running
totals, so a job writes them down every night; the days before it began are an estimate that
places each build's downloads on the day the build came out. Click the chart for
[the figures as tables](https://github.com/pRizz/Iron-Sights/tree/download-stats), file by file.

## AI Disclaimer

Claude was used in the making of this project. If you don't agree with this, please do not download either the executables or the source.

## Playing

1. Run `IronSights.exe` (Windows) or `IronSights` (Linux).
2. With no ROM yet, the game opens a window: drop your GE (USA) cart image on it or choose the file, and the game copies it into the `Data` folder next to the executable. You can also put it there yourself. See `Data/README.txt` for the accepted formats and other ways to point the game at it.

Files next to the executable:

| Path | What it is |
| --- | --- |
| `midas.ini` | Settings. Written on first run; delete it to restore the defaults. See `midas_ini_help.txt`. |
| `Data/` | Your cart image goes here. |
| `Data/Saves/midas.sav` | Save file. An `eeprom.bin` from an older build is read into it once and kept; an older build cannot read `midas.sav`. |
| `Data/Textures/Base/Font/` | Font files of your own (`.ttf`, `.otf`) for **Video > HD > HD Font**: one with "zurich" in its name, one with "bank". Use only font files from someone you trust. |
| `Data/SaveStates/` | Solo suspend points, quicksave, and undo-load, separated by campaign folder. |
| `Data/Profiles/` | Player profiles (`.geprofile`) and lifetime multiplayer stats (`.gestats`). |
| `Data/WeaponSets/` | Custom multiplayer weapon sets (`.gewset`). |
| `Data/MatchSettings/` | Saved multiplayer settings (`.gemp`), from Load / Save Settings. |
| `Data/Devices/` | Per-device settings (`.gedevice`). Keyboard and mouse binds are in `kbm.gedevice`. |
| `gamecontrollerdb.txt` | SDL controller mappings. |
| `gamecontrollerdefault.txt` | Built-in controller layouts. |
| `gamecontrolleruser.txt` | Your saved controller layouts. |
| `Data/Logs/ge_direct.log` | The run log on Windows (the game opens no console window). |
| `Data/Logs/crash-<date>_<time>.log` | Written if the game crashes, a file each; the newest 30 are kept. |
| `Data/CrashReports` | Windows/Linux crash-report queue under the writable data root. Reporting defaults ON; opt out in Iron Sights > System or `[diagnostics] crash_reporting=0` in `midas.ini`. [Payload and privacy details](scripts/port/crash_reporting.md). |
| `Mods/` | Reserved for modded carts. This build loads the stock cart only. |

An older `ge.ini` is renamed to `midas.ini` automatically on first run.

**Mouse Right** aims down the sights by default. Change **Iron Sights > Aiming and
Movement > Aim Mode** to **Red Reticle** for the original aiming mode. The
existing **Aim Control** setting selects hold or toggle for either mode.
Hold **Mouse Right** for ADS with the default Hold setting. The separate
hold-to-ADS action is unbound by default and remains available for custom
keyboard/controller layouts; the former middle-mouse default is removed from
older saved keyboard bindings once, preserving other custom keys.
You can walk and strafe at half speed while aiming down sights.
Desktop missions briefly show the current gadget/ADS bindings when control
begins. **Iron Sights > HUD Additions > Mission Start Hints** turns them off manually;
after three complete displays they turn off automatically. Re-enabling resets
the count for subsequent missions.
ADS adds basic low-poly hands and forearms to the 13 firearms that lack them,
including the KF7 Soviet. Pistols retain their original hands.
**Iron Sights > Aiming and Movement > Hip-Fire Arms** (off by
default) keeps those hands and forearms on at the hip too, held the way they
are in ADS and moving with the gun. Taking up a second gun of the same kind
keeps the right hand on its gun while the left arm slides down out of view,
and it slides back when you go back to one gun.
Each firearm's ADS pose has a slight upward angle to reveal its front sight
and give a view along the top of the gun.
Sniper ADS raises the rifle into a zoomed scope view with the gun and hands hidden
and a centered red crosshair. Mouse movement turns the view while scoped;
the existing zoom controls still adjust magnification.
While ADS with the sniper rifle, **Mouse Wheel Up/Down** zooms in/out instead
of switching weapons. Outside sniper ADS, the wheel uses its normal bindings.

Aiming reticles, the sniper crosshair, the optional always-on crosshair,
and the menu/watch target cursor use thin, smoothed lines and circles.
Custom crosshair colors still apply. Directional damage indicators use smooth curves.

Hold **Left Shift** while moving to sprint at 1.5 times normal speed. On a
controller, click the **left stick** to sprint until you stop moving, click again,
aim or crouch; the right stick click crouches.
**Iron Sights > Aiming and Movement > Sprint** is on by default; turn it off to
restore Shift-to-walk at half speed. The **Walk / Sprint** and **Sprint (Toggle)**
controls can be rebound.
Aiming and crouching prevent the sprint boost; ADS keeps its half-speed movement.
While you sprint, the view widens slightly
(**Aiming and Movement > Sprint FOV**: Off, Normal, Wider or Crazy Wide; Normal
by default). **HUD Additions > Sprint Indicator**, off by default, also fades in
small chevrons at the bottom of the screen.

ADS steadies your aim. **Iron Sights > Aiming and Movement > ADS Bullet Spread**
sets how much of a weapon's bullet spread remains while aiming down sights, and
**Visual ADS Kick** sets how much of the gun's drawn kick remains. Both run from
**None** through 10% to 90% up to **Original** and default to 50%. Shotguns keep
their full pellet spread and kick.

**ADS Aim Assist**, on the same page and off by default, turns your view
towards a nearby armed enemy as you raise the sights. **Light** covers half the
distance to an enemy close to the centre. **Medium** and **Heavy** go all the
way and then keep pulling towards the enemy while you aim, leaving you alone
once you are on their body. **Aimbot** locks onto anyone on screen. It works
with the mouse, a controller and touch, and with the weapons the original
Auto-Aim covers. An enemy partly behind cover is still a target: the view goes
to the chest, or to the head or the side of them that shows. **Debug Aim Assist Cone**, the row below it, draws the
assist's reach while you play: a labelled ring that an enemy must be inside to
be picked, which turns green with a dot on the enemy that raising the sights
would take, and a dot and a box on the enemy it is holding.

**Visual Weapon Kick**, on the same page, makes every round kick the gun back and up,
including each shot of held automatic fire, which also climbs a little until
you let go. Visual ADS Kick scales it while aiming down sights. Settings named
Visual change only what is drawn:
where your shots go does not change. **Ludicrous** triples the muzzle flip,
sideways kick and climb, and **Cartoon** multiplies them by 5.5, both for fun
rather than realism. **Original** restores the native kick, which plays once
after the trigger is released.

**Reload Speed**, also on that page, slows down or speeds up your reloads:
**1/8x**, **1/4x**, **1/3x** or **1/2x** play the same reload that much
slower, **2x**, **3x**, **5x** or **10x** play it that many times faster, and
**Instant** refills the magazine with no reload at all, so a gun keeps firing
until your spare ammo runs out. **Original** is the default. Guards, weapon switches and
demo playback keep the original speed.

**Leaning**, on by default, lets you lean with **Z** (left) and **C** (right),
rebindable as **Lean Left** and **Lean Right** in Controls. It is the game's
own lean, the sidestep you could already do by strafing while aiming with the
red reticle, now available at the hip and in ADS too. **Lean Tilt** (Off by
default, Subtle or Strong) also rolls the view as you lean, which the stock
lean does not; where you aim stays the same.

**Allow Noclip**, also there and off by default, lets **N** (the rebindable
**Noclip** control in Controls) toggle Quake-style noclip: you fly where you
look, through walls, floors and doors, with no gravity, at three times walking
speed, or twelve times while holding **Left Shift** (Walk / Sprint). Hold
**Space** to rise and **Left Ctrl** (Crouch Hold) to fall; both are rebindable
as **Noclip Up** and **Noclip Down**. A **NOCLIP** label shows while it is on.
While flying, every room of the level draws, so the map no longer vanishes
when you rise above or sink below it, and **Noclip View Distance** (Normal,
Far by default, or Maximum) pushes the fog and far clip out with you. Drawing
everything costs frame time on big levels; choose Normal if flying stutters. Press it again to
drop onto the floor below you; with no floor there, you go back to where you
last flew over one. It is off in demo playback, in the tank and after death,
and each mission starts on foot. Browser touch has no Noclip button yet.

Iron Sights adds these HUD and feedback options under **Iron Sights >
Combat Feedback** and **HUD Additions**. Mission Timer is the original setting on
**Gameplay > HUD**, extended by Iron Sights:

- **Hit Markers:** thin, smoothed white lines confirm damage to a character; headshots use gold.
- **Kill Markers:** the hit that kills shows the marker in red and holds it a little longer.
- **Hit Sounds:** in solo play, a confirmed hit keeps its close-range flesh impact sound at any distance.
- **Damage Direction:** short red arcs point toward incoming damage and follow your view as you turn.
- **Debrief Hit Map:** the solo mission debrief shows front and back body figures, drawn as ink-outlined ovals shaded red by how often each part was hit, with a dot where each of your bullets hit; headshots are gold and kill shots ringed in red. The hit counts stack under the kill total to make room; select them or the figures for a closer look, whose PARTS tab lists hits, kill shots and shares of hits and damage by body part, plus gun and hat hits. Under the figures' legend, hat hits, gun hits and kills by explosion, melee, thrown knife, the tank's run-overs and others each get a line when there are any.
- **Tracer Strength:** bullet tracers, yours and enemies', are drawn wider and longer with a soft glow, and keep a minimum on-screen width so long shots stay visible. 100% is the original look; the default is 200%, up to 400%. Drawing only: hits are unchanged. The Moonraker laser and watch laser keep their own beams.
- **Shotgun Tracers:** on by default. Shotgun and Automatic Shotgun blasts draw a thinner tracer for each of the five pellets, which other players also see in multiplayer; a guard's shotgun fires a single shot and draws one, lighter than your own pellets. Styled by Tracer Strength. Drawing only: hits are unchanged.
- **Decorative Pellets:** on by default, and only in effect with Shotgun Tracers on. Enemies really fire a shotgun as a single shot; this adds four fake pellet tracers in a small cone around it so it looks like a blast, drawn at half opacity so the real shot stands out. Only the real shot can hit.
- **Explosive Rounds:** off by default. Every bullet makes a small blast where it lands: on a wall or floor, on the guard, object or door that stops it, and once per shotgun blast. **Visual** adds a quick flash, a brief pale puff, shrapnel and a small explosion sound without changing any damage; each blast is gone in under a second. **Explosive** also does splash damage to characters (you included, so mind point-blank walls) and to objects, so rounds can set off barrels and other explosive props. **Whose Rounds** chooses **Everyone** (the default: guards' bullets explode too, apart from shots that hit you) or **Players**. Rounds never shake the screen, always leave two explosion slots free for grenades and mines, and are off in demo playback.
- **Objective Alerts:** queued notifications show the objective name and its updated status. Turn this off for the original messages.
- **Mission Status Mark:** on by default, solo only. A small green check in a circle is drawn at the top right once every main objective is complete and the mission can be finished, and a red cross in a circle if an objective has failed, which the original game lets you play on after. Either appears at once, dimmed, with no animation. While an Objective Alerts card is up the mark sits at the card's right end, then moves to the corner. It stays, and leaves if it stops being true.
- **Mission Timer:** enable this to show elapsed mission time with hundredths at the top left, clear of gadget names and ammo. The clock stays visible during dialogue, with subtitles below its full timer/BEST block and objective alerts below the subtitles. On a mission/difficulty with a timed cheat unlock, its target appears beside your time (`00:42:50 / CHEAT 02:40`). The target is green while within time, amber with ten seconds remaining, and red once exceeded. Uses the same mission clock and whole-second deadline as the unlock check; pauses and suspend restores follow that clock. A saved best time for this mission and difficulty appears below as `BEST 02:03`; it is omitted if no record exists or in 007 mode. It is the time the debrief compares your run with: your normal record, the Headshots Only record during such a run, or at a Relentless level that level's own best. The campaign format stores whole seconds and caps records at 17:03, shown as `17:03+`; a Relentless level's best has no cap. Difficulties without a cheat target still show elapsed time and any best record. Defaults to Off (`[display] mission_timer=1` enables it). Objectives and normal cheat-unlock eligibility still apply.
- **Weapon Strip:** a compact list near the bottom, above the ammo counters (beside them in split-screen, where the views are shorter), highlights your equipped weapon. It shows fewer cards where it would cover the health and armor arcs. Cards, icons and text are scaled down by 30%. Larger inventories scroll with selection; `+N` shows how many weapons are outside the visible strip. After three seconds without switching weapons, the strip smoothly fades to 20% opacity; switching weapons brings it back. Each two-gun pair is its own card, in the order the weapon cycle visits it: doubles show **x2**, and a mismatched pair (such as an AR33 with an RC-P90) shows both guns, left hand first. While you own the sniper rifle, unarmed attacks club with its butt, so that card shows the rifle butt and reads **Buttstroke**.

**Number Format**, on HUD Additions, sets how the ammo counters group digits:
**System** (the default) follows your operating system's region, or choose
**1,000**, **1.000**, **1 000**, **1'000** or **1000**. Regions that group with
a space get a thin gap, and the fonts' ASCII stands in for other separators.
A counter above 7,000 reads **7k+**, and with the Infinite Ammo cheat on, your
reserve shows an infinity sign.

**Weapon Strip Style** switches between **Icons** (the default) and **Text**. Icon mode shows full-colour, static renders of the actual weapon models, including silenced guns, rifles, launchers, and explosives; the selected weapon stays highlighted. Its name appears underneath the selected icon, then fades out completely after three seconds without switching weapons (over a one-second transition). Set `[display] weapon_hud_icons=1` in `midas.ini` to select icons directly. Windows and Linux prepare these images from your ROM in the background on first launch, while the game starts; the browser version prepares them during its first start (a **Preparing weapon icons** step on the loading screen). All reuse a per-user cache; no rebuild or external tools are needed. Icons appear from the first mission that starts after they are ready; until then, or if preparation fails, the strip shows weapon names. See [the icon generation guide](scripts/port/weapon_icons.md) for cache details and optional developer exports.

**Health Display** defaults to **Always** on all platforms, keeping slimmer health and armor arcs visible during gameplay. Damage or a health/armor change restores full opacity at 75% of the original thickness; after three quiet seconds, they smoothly fade to 25% opacity and 20% thickness. Select **Automatic** for the original temporary gauges, or set `[display] always_health=0` in `midas.ini`. Existing saved preferences are preserved.

These displays hide during menus, cutscenes, and death. Each setting can be changed independently.

### Challenges

**Iron Sights > Challenges** makes a mission harder or easier
in ways the difficulty does not. Each setting starts at the original game's
behaviour.

**Ammo Capacity** changes how much ammo you can carry. The original
caps are per ammo type (800 9 mm rounds, 400 rifle rounds, 100 shotgun shells,
12 grenades, 10 of each mine, 3 rockets and so on), and a full player leaves
guns and ammo boxes on the floor. **1/4x** and **1/2x** lower every cap, never
below one (3 rockets become 1), for a run where you can never stock up;
**2x** and **5x** multiply every type alike, explosives included, and
**Unlimited** lifts the caps so you always pick up everything. **Original** is
the default. Gadgets and mission items keep their
counts, and demo playback keeps the original caps.

**Ammo Pickups** changes how much ammo each pickup gives: ammo
boxes, ammo crates and guns on the floor, including the guns enemies drop.
**None** gives no ammo at all, so a run lasts only as long as the ammo you
start with; **1/4x** and **1/2x** give less, and **2x** and **5x** give more,
explosives included. It works on top of the difficulty's own bonus (Agent
already gives twice the original, Secret Agent one and a half times). At
**1/2x** and **1/4x** the part of a pickup that does not make a whole round is
saved for your next pickup of that ammo, so single grenades and rockets still
come, only less often. **Original** is the default. Your starting weapons,
gadgets, mission items and demo playback keep their original amounts.

**Knockback** changes how far a hit pushes you. Every hit that
takes health or armor shoves you away from it for about half a second, a
bullet as hard as a rocket. **None** removes the push, **1/2x** halves it, and
**2x**, **3x** and **5x** push you that many times as far in the same half
second. Walls stop the push, but ledges don't, so a high setting can knock you
off a walkway. **Original** is the default, and demo playback keeps the
original push.

**Damage Cooldown** changes how long a hit protects you from the next one. In
the original game a hit makes you immune for about half a second, and for up
to a second when your health is low. **2x** and **3x** make that longer,
**1/2x** halves it, and with **None** every hit counts, so a group of guards
can kill you in moments. The damage flash, and the moment after a hit when you
can't fire, stay as they were. **Original** is the default, and demo playback
keeps the original.

**Indestructible Props** keeps props whole: shots and explosions, yours and
the guards', no longer break them. **Crates and Barrels** covers wooden,
metal, cardboard and ammo crates, crate stacks, oil drums, bins and fuel
cans, so a barrel no longer explodes; **All Clutter** adds furniture, plants
and trees, desk things, computers, consoles and monitors. **Off** is the
default. A crate that holds a gun or ammo stays whole too, and keeps it.
Anything a mission needs still breaks: an objective or a level script's
object, a prop holding a key, a prop that blocks the only way on (the two
consoles in front of Aztec's vents), glass, doors, cameras, alarms, drone
guns, vehicles, mines and barricades, and whatever the tank hits. Demo
playback keeps the original behaviour.

### Reinforcements

In the original game, a few guards (in Archives, Runway, Surface and Bunker)
call one copy of themselves when they hear you before you have seen them: the
copy runs at you while the original holds its post. **Reinforcements** sets how
many guards the level sends after you. It sits on each mission's difficulty page,
below the best times (point at it and confirm with A, Enter, a click or a tap to
step to the next level; a level above Original shows in red), and under
**Iron Sights > Enemies**:

- **Original** (the default): the original game's rule, unchanged.
- **Relentless:** any placed soldier can call clones, not just those few guards,
  with up to three of its clones alive at once and a new one at most every four
  seconds while it still hears gunfire. A guard you have already seen can call
  one more while it is off screen. Named characters, civilians, scientists,
  invincible characters and clones never call one. The level gets room for 24
  more guards.
- **Relentless 2x**, **5x** and **10x:** the same clones, with that many times
  the guards sent after you (below) and that many times the room: 48, 120 and
  240 more guards. Four bosses also get that many times their health and
  armour: Jaws on Aztec, Xenia on Jungle, Baron Samedi in all three of his
  fights on Egyptian, and Trevelyan on Cradle. Trevelyan's chase is as long as
  before; the added health is all in his last fight on the platform.
  Relentless itself and Original leave bosses as they are.

Clones need a guard to hear you before you see it, which open levels such as
Dam rarely allow, so every level above Original also sends reinforcements of
its own. Once a guard has spotted you or the alarm is on, a guard arrives every
10 seconds, with up to 8 of them alive at once, for as long as you stay noticed
and 20 seconds after. Each starts somewhere you cannot see, a short walk away
along the level's own paths, dressed and armed like the nearest soldier the
level placed, and comes straight for you. The multiples scale this:

| Level | A guard arrives every | Alive at once, at most |
|---|---|---|
| Relentless | 10 seconds | 8 |
| Relentless 2x | 5 seconds | 16 |
| Relentless 5x | 2 seconds | 40 |
| Relentless 10x | 1 second | 80 |

Guards start beside the level's own paths and out of your sight, several to a
starting point, so how quickly they reach you depends on the level's layout.
In test runs on Dam, Runway and Surface, Relentless 10x reached its 80.

None of these extra guards appear inside another character: each keeps a small
gap around it. They only appear while the level still has the original's ten
spare guard slots free, so the level's own scripted reinforcements always have
room. A change applies from the next mission start. Demo playback and
multiplayer keep Original.

Each Relentless level keeps its own best times. With the Reinforcements row at
a level, the page's two time columns show that level's records: the fastest
run at that level, and the fastest Headshots Only run at it. A level is
exact, so a 10x run counts for 10x alone. Step the row and the times change
to the next level's at once; at Original the page shows your normal records,
which still count runs at every level. A level's time opens its record card with
that level's run and counts, the debrief compares a Relentless run with its
level's best, and the Mission Timer's BEST shows that time while you play.
These records follow the normal rule (Agent to 00 Agent, no cheats), are not
capped at 17:03, and are kept per campaign folder in
`Data/Saves/reinforcementrecords.ini` (in the browser, with the other saves
and in save backups); erasing or copying a folder erases or copies them too.
A best time you already set at a Relentless level appears under that level.

There was a gentler level, **More**, until December 2026. A setting saved as
More now plays as Relentless, and a best time set at More still says so on its
record card. More has no best times of its own.

### Headshots Only

**Headshots Only** turns a solo mission into a test of aim: only your shots to
a guard's head do any damage. It sits on each mission's difficulty page, on the
Reinforcements line at the left (point at it and confirm with A, Enter, a click
or a tap to switch it; **ON** shows in red), and under **Iron Sights >
Enemies**.

- A bullet or thrown knife that hits anywhere else makes the guard flinch and
  notice you, and the hit sound still plays, but it does no damage and shows no
  hit marker. It still counts in your accuracy and on the debrief hit map.
- Shooting off a hat still exposes the head; a steel helmet still stops the shot.
- **Headshots Melee** (**Allowed** by default, under **Enemies**) decides whether
  punches and knife slashes still hurt, since they never count as head hits.
  Leave it on for missions that start you unarmed, such as Bunker's cell or
  Archives' interrogation room; set it to **Blocked** for a stricter run.
- Explosions are not affected (Explosive Rounds' splash included), nor are
  guards' own shots or multiplayer.

The setting is read when a mission starts, so a change made from the pause watch
applies to the next one. Completing a mission with it on (Agent, Secret Agent or
00 Agent, with no cheats on, as for the normal records) records your time in
the Headshots Only column. The page always shows two best-time
columns: your normal records under a red checkmark, then your Headshots Only
records under a red crosshair-and-head mark. A time slower than the save's
17:03 cap reads `17:03+`. The debrief shows **HEADSHOTS ONLY** after
**STATISTICS** for such a run. These records are kept per campaign folder in
`Data/Saves/headshots.ini` (in the browser, with the other saves and in save
backups); erasing or copying a folder erases or copies them too.

### Wallhack

Two cheats under **Iron Sights > Enemies** show enemies through
cover. Both are off by default and only draw: guards behave as they always do.
They mark armed enemies, and in multiplayer every other player.

- **Enemy Boxes** draws a box around every enemy in front of you, through
  walls too. It is green while you have a clear line to their chest and red
  while something is in the way. The bottom edge is their health, thick when
  unhurt and thinning as they take damage, and the number under it is the
  distance in metres.
- **Enemy X-Ray** shows enemies as red ghosts through whatever covers them: a
  crate, a pillar, a low wall, a door frame. It works for enemies in the rooms
  the game is drawing; Enemy Boxes marks the ones farther off.

### Dead bodies

The original game fades a dead guard out a second and a half after they fall.
**Iron Sights > Enemies > Visual Dead Bodies Kept** leaves them
where they fell in solo missions:

- **100**, the default, **500**, **1000** and **5000 (unstable)** keep that
  many bodies; when a mission has its count, the oldest body fades to make
  room for the next. **Original** keeps none: every body fades as before.
  The browser build starts at **Original**, since bodies cost it more;
  choose a count there to keep them.
- A kept body is only drawn. To the game the guard is gone, as in the
  original, so missions, scripts and reinforcements run as they always do,
  and you walk through bodies.
- Every body in view is drawn in full, so a large pile in view costs frame
  rate, and several times more in the browser than on a desktop build. If
  long firefights slow down, choose **Original**. At most 1,000 are drawn at
  once, the nearest first.
- **Dead Bodies Shootable** (on by default) lets kept bodies take your
  shots: the impact sound, the puffs and a blood stain, with no damage and no
  hit marker. A bullet goes on through them, so a pile of bodies is never
  cover for a living guard. Off, shots pass through as if nothing were there.

The setting is read when a mission starts, so a change applies from the next
mission. Multiplayer and demos keep the original fade.

### Mission records

Each best time on a mission's difficulty page opens its **record card**: point
at the time and confirm (A, Start or Z on a pad, Enter, a click or a tap). The
card shows the run behind that time in the debrief's layout: the time to the
hundredth and the date it was set, any modifiers it ran with (Headshots Only,
the Reinforcements level), accuracy, weapon of choice, shots, kills,
head, body, limb and other hits, and the health and armor Bond finished with
(for runs recorded since those were kept). Below them are that difficulty's counts over
every run: runs started, completed, deaths and kills. Any confirm or B closes
the card. The times no longer start a mission, and neither does an empty time;
anywhere else picks a difficulty by height, as before: above the list is Agent
and below it is the last unlocked difficulty.

After a recorded run, the debrief shows **NEW RECORD** and the time gained in
red on the **STATISTICS** line, or how far the run was off the best. The
debrief of every solo run also shows the **Health** and **Armor** Bond ended
it with, as percents of a full bar, under the kill total.

Records follow the normal rule (Agent to 00 Agent, no cheats) and are kept per
campaign folder in `Data/Saves/missionstats.ini` (in the browser, with the
other saves and in save backups); erasing or copying a folder erases or copies
them too. A best time set before this build has no run to show; its card says
so and still gives the counts from then on. While the Reinforcements row is at
a Relentless level, the times, their cards and the debrief's comparison are
that level's own (see [Reinforcements](#reinforcements)).

Completing a harder difficulty marks the easier ones complete, which unlocks
them as before, but the save gives them its 17:03 cap as their time. The page,
the Mission Timer's BEST and the debrief now show `--:--` for such a cap unless
a completion of that difficulty was recorded. A real completion slower than the
cap still reads `17:03+`. An old save's own 17:03+ completion reads `--:--`
until the difficulty is completed again.

### Mission cheat hints

The mission grid shows the highlighted mission's cheat status, required difficulty,
and target time. On the difficulty screen, a **Cheat target** badge marks the row
that can unlock it. **Cheat unlocked** means the selected campaign save has
earned it; **Cheat to unlock** means it is still to be earned. **Cheat available
- Unlock All** distinguishes temporary availability through that setting.
Both are printed on the dossier in the game's own text, with unlocked and
available status in its dark red. On the difficulty screen the footer appears
only when the required difficulty is still locked, so its row and badge are
hidden. The difficulty rows show best times rather than completion checkmarks; 007 has no timed
cheat target. These hints are always shown and do not require the HUD timer.

### Graphics hotkeys

Each Graphics setting has a key that flips it during play and saves it like
the menu row, with a console message: **F3** Tone Mapping, **F4** Baked
Lighting, **F2** HDR Output, **F7** Gun and Hands. **F11** (**F8** in the
browser, which keeps F11 for fullscreen) splits the view (left stock, right
tone mapped) for comparing; it is not saved. Every slider
on the page can also be changed in play: **Home** / **End** pick the slider
(each Tone Mapping and grading slider, Lighting Strength, and on Windows HDR
Peak Brightness and HDR Paper White, on a Mac HDR Brightness) and
**Page Up** / **Page Down** step it, with a message naming the slider and its
value. **Insert** cycles the Looks (and turns Tone Mapping on). All ten keys
can be rebound, and bound to a controller, in Controls. Baked Lighting takes about
half a second per level on a modern CPU (4-7 seconds in the browser, which
bakes in slices between frames); until it finishes the level shows its own
lighting.

### Suspend points

Press **F6** or open **Watch > Gameplay > Iron Sights > Suspend Points** for four manual slots,
a separate quicksave, and undo-load. Use arrows to choose a slot and Save/Load,
then Enter to accept. Saving over an occupied manual slot asks for a second
confirmation. Escape closes the menu. A controller can use its Move stick or
D-pad, Use/Menu Accept, and Menu Back; the actions can be rebound in Controls.

- **F5:** quicksave, replacing the previous quicksave.
- **F9:** quickload.
- **F8:** undo the last load and return to the mission state immediately before it.

Loads return directly to gameplay. A small toast identifies the loaded slot
and mission; saves and quicksaves show matching confirmations. Notifications
last three seconds, fading over the last half-second. You can load after dying
or from the title screen using the same campaign folder. Saving is
limited to solo gameplay while Bond is alive, or the fully opened watch menu.
Campaign progress and settings are not rolled back.

**64-bit builds have no suspend points.** The Linux x86_64 and 64-bit Steam
Deck packages show `Suspend Points: unavailable` on the watch row, and the
keys above say that suspend points are unavailable and that campaign saves
work as usual. Use a Windows or i686 Linux build for suspend points.

**First-version compatibility:** keep the same executable and ROM. A rebuild or
different executable makes existing suspend points incompatible; the game
refuses those files. These are local game-state images, separate from ordinary
campaign saves. See [save-state details and validation](scripts/port/save_states.md).

### RetroAchievements

Iron Sights can earn [RetroAchievements](https://retroachievements.org) for GoldenEye 007: the same set that emulators use, earned on your own RetroAchievements account while you play. It is in the Windows (x86 and x64), Linux, Steam Deck and macOS builds, and in an Apple TV build you make yourself. **The browser build has no achievements.**

- **Casual mode only.** RetroAchievements lets a port like this one earn achievements in casual (softcore) mode. There is no hardcore mode and there are no leaderboards, and the game never offers either.
- **Log in once.** You need a free RetroAchievements account. From the main menu open **Options > Achievements > Account**, choose **Log In**, and enter your username and then your password on the on-screen keyboard, with a keyboard, a mouse or a controller. The password is sent to RetroAchievements once and is never kept; the game keeps your username and a login token in its Data folder and logs in by itself from then on. **Log Out** forgets them. Nothing is sent to RetroAchievements until you log in.
- **While you play:** earning an achievement shows a pop-up and plays a chime, and a challenge under way shows a small mark, which **H** (the left shoulder on the Standard controller layouts) opens into a card. **Options > Achievements > Achievement List** groups the set by mission with what you have earned, and **View on RetroAchievements** opens the game's page in your browser. During a mission the watch has **Gameplay > Achievements**, which lists that mission's achievements; it cannot log in, because it has no keyboard.
- **Settings:** **Achievement Pop-ups** (All, Unlocks Only or Off), **Challenge Marks** and **Unlock Sound**, on the same page.
- **What pauses achievements.** Aiming down sights, sprint, leaning, suspend points and the original cheat options leave achievements active. They pause, with a notice that names the setting, while any of these is on: **Allow Noclip**, **Unlock All**, **Enemy Boxes**, **Enemy X-Ray**, **Explosive Rounds** at Explosive (Visual is fine), **Ludicrous Sprint**, **Reinforcements** above Original, **ADS Aim Assist** at Aimbot, **Reload Speed** at 2x or faster, and **Ammo Capacity**, **Ammo Pickups** or **Damage Cooldown** above Original, **Train Patch** and **Cutscene Actions**. So does starting the game with a debug switch that changes play. After Allow Noclip, Reinforcements, Ammo Capacity, Ammo Pickups, Damage Cooldown, Train Patch or Cutscene Actions, set it back and start a mission to earn achievements again. A setting that makes the game harder never pauses them.
- **Good to know:** an achievement earned while you are offline is sent when the connection returns, as long as the game stays open; one still waiting when you quit has to be earned again. A problem with an achievement in this port belongs in [this project's issues](https://github.com/pRizz/Iron-Sights/issues), not in a RetroAchievements ticket.

## Building

The 64-bit Linux build, its images and its package checks are described in the [64-bit Linux guide](scripts/port/linux_64bit.md).

The build runs in Docker, which has every tool and library both builds need. You also need the GE (USA) cart as `baserom.u.z64` in the repository root:

```
sha1: abe01e4aeb033b6c0836819f549c791b26cfde83
```

### On Windows: use WSL

The commands below are for a Linux shell. On Windows, run them in WSL:

1. Install WSL with Ubuntu (`wsl --install` in PowerShell), and turn on WSL integration in Docker Desktop (Settings > Resources > WSL integration).
2. Open the Ubuntu terminal and clone the repository inside WSL, not under `/mnt/c` (much faster):
   ```
   cd ~
   git clone https://github.com/pRizz/Iron-Sights.git
   cd Iron-Sights
   ```
3. Copy your cart in, for example from your Windows Downloads folder:
   ```
   cp /mnt/c/Users/<you>/Downloads/baserom.u.z64 .
   ```

### Build steps

1. Build the image (once):
   ```
   docker build --network=host --build-arg HOST_UID=$(id -u) --build-arg HOST_GID=$(id -g) -t goldeneye .
   ```
2. Start a container in the repository:
   ```
   docker run --rm -it -v $(pwd):/home/dev/project goldeneye
   ```
3. Extract the assets (once):
   ```
   ./scripts/extract_baserom.u.sh
   make convert_props convert_chrs convert_guns combine_images
   ```
4. Build for Windows (x86):
   ```
   cmake -B build_win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake -DCMAKE_BUILD_TYPE=Debug -DGE_VIDEO=ON -DGE_RETROACHIEVEMENTS=ON -DSDL3_MINGW_ROOT=$HOME/sdl3-mingw/SDL3-3.4.18/i686-w64-mingw32
   cmake --build build_win -j$(nproc)
   ```
5. Build for Linux:
   ```
   cmake -B build_pc -DCMAKE_BUILD_TYPE=Debug -DGE_VIDEO=ON -DGE_RETROACHIEVEMENTS=ON -DSDL3_LINUX_ROOT=$HOME/sdl3-linux-i686
   cmake --build build_pc -j$(nproc)
   ```
6. Optionally, build for Windows x64, the build released as `Iron-Sights-windows-x64.zip`. It has no suspend points; for Sentry reports, build and stage the x64 runtime (`sentry_tools.py build --arch x64`, [crash reporting](scripts/port/crash_reporting.md)) ([the Windows x64 plan](scripts/port/windows_x64_plan.md)).
   ```
   cmake -B build_win64 -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-x86_64.cmake -DGE_POINTER_BITS=64 -DCMAKE_BUILD_TYPE=Debug -DGE_VIDEO=ON -DGE_ROMDATA_FALLBACK=OFF -DGE_RETROACHIEVEMENTS=ON -DSDL3_MINGW_ROOT=$HOME/sdl3-mingw/SDL3-3.4.18/x86_64-w64-mingw32
   cmake --build build_win64 -j$(nproc)
   ```

| Build | Game | Next to it |
| --- | --- | --- |
| Windows | `build_win/IronSights.exe` | `SDL3.dll`, the controller files, `Data/` |
| Windows x64 | `build_win64/IronSights.exe` | `SDL3.dll`, the controller files, `Data/` |
| Linux | `build_pc/IronSights` | `libSDL3.so.0`, the controller files, `Data/` |

`-DGE_RETROACHIEVEMENTS=ON` builds the [RetroAchievements](#retroachievements) client, as the released builds have it; leave it out for a game without it.

Working in a Git worktree on Windows? Give each checkout its own `build_win`: `python scripts/port/worktree_build.py` builds the worktree's tree in the container with the main tree's options, and `--install` copies the game into the main checkout's `build_win`. Two checkouts sharing one build tree link each other's objects.

To play, put a copy of `baserom.u.z64` in that build's `Data/` folder. On Windows, copy the whole `build_win` folder somewhere in Windows (from WSL: `explorer.exe build_win`) and run `IronSights.exe` there. The Linux build has its SDL3 beside it and needs 32-bit OpenGL and the X11 and ALSA libraries SDL3 loads on the machine that runs it. On Ubuntu or Debian:

```
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install libgl1:i386 libx11-6:i386 libxext6:i386 libxcursor1:i386 libxfixes3:i386 libxi6:i386 libxrandr2:i386 libxss1:i386 libxtst6:i386 libasound2:i386
```

## Known issues

- On some Linux systems, levels draw as a few large blank triangles. Starting the game with these environment variables works around it:
  ```
  GE_FULLHEIGHT=0 GE_EDGEINSET=1 ./IronSights
  ```

## Contributing

Every repository change must update the [fork change inventory](FORK_CHANGES.md); see [AGENTS.md](AGENTS.md).

For hands, arms and weapon rendering, `python scripts/port/hand_gallery.py review` renders a visual review gallery from your own ROM before and after a change and shows the pictures that differ. It compares PP7, AK47/KF7 and Klobb in regular, ADS and Hip-Fire Arms poses across six wardrobes, plus all generated weapon icons. See [the gallery guide](scripts/port/hand_gallery.md).

If a gun, hand or arm sits wrong, or you have a better pose, use [Pose Lab](scripts/port/pose_lab.md). It is a development build of the game that shows one gun on a still scene and lets you move its hands and its aiming pose with the mouse while the game draws them. It runs on Windows with the `goldeneye` Docker image and your own ROM:

```
python scripts/port/pose_lab.py build
python scripts/port/pose_lab.py run
```

When the pose looks right, press Export and open a pull request that applies the export's changed rows, as [the guide describes](scripts/port/pose_lab.md#taking-an-export-into-the-game). Paste the export (`build_win/pose-lab-run/pose-lab-export.json`) into the pull request's description, so the pose can be loaded and reviewed. The lab's pictures are made from the ROM: do not commit them.

For aiming changes and bug reports, use [this fork's issues](https://github.com/pRizz/Iron-Sights/issues) and pull requests. The inherited [CONTRIBUTING.md](CONTRIBUTING.md) describes upstream contribution guidelines, including the rules for AI-assisted changes. General port development is coordinated in [upstream Project Midas](https://github.com/murkantor/Project-Midas).

## License

Iron Sights retains the upstream Project Midas port code's MIT license and attribution; see [LICENSE](LICENSE). The license does not cover the decompiled game code, GE itself or its assets. Bundled third-party code keeps its own license; see `tools/THIRD_PARTY_NOTICES.txt`.

## Acknowledgements

Iron Sights builds on [Project Midas](https://github.com/murkantor/Project-Midas) by murkantor and contributors, and the work of the people and projects credited below.

- [GoldenEye decompilation](https://github.com/n64decomp/007) by KholdFuzion and contributors
- [GoldenEye docs](https://github.com/kholdfuzion/goldeneye_docs)
- [Perfect Dark decompilation](https://github.com/n64decomp/perfect_dark) by Ryan Dwyer and contributors
- [Perfect Dark PC port](https://github.com/fgsfdsfgs/perfect_dark) by fgsfds
- [Perfect Dark netplay](https://github.com/murkantor/perfect_dark_netplay) (fork of fgsfds' `port-net`)
- [GE Plus](https://github.com/Joshua-1248/GoldenEye-007-Plus) by Joshua
- *The DOOM III Network Architecture* by J.M.P. van Waveren (id Software, 2006)
- Fast3D renderer by Emill and MaikelChan (MIT)
- [SDL3](https://github.com/libsdl-org/SDL) and [glad](https://github.com/Dav1dde/glad)
- [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB)
- [ENet](https://github.com/lsalzman/enet)
- [xdelta3](https://github.com/jmacd/xdelta)
- [ido-static-recomp](https://github.com/decompals/ido-static-recomp), [rabbitizer](https://github.com/Decompollaboration/rabbitizer), [qemu-irix](https://github.com/n64decomp/qemu-irix) and [armips](https://github.com/Kingcom/armips)
- The 1964 emulator and its GE/Perfect Dark mouse injector
- [pj64raphnetraw](https://github.com/raphnet/pj64raphnetraw) by Raphael Assenat ([raphnet-tech](https://www.raphnet-tech.com)), the reference for the raphnet adapter protocol

GE is owned by Rare, Nintendo and the Bond rights holders. No ROM, extracted game assets or pictures rendered from them are distributed.
