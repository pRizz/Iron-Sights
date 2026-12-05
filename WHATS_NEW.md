# What's new in Iron Sights

Changes a player can notice, by the day they were committed, newest first.
Every push to `main` publishes a build, so a day's lines are in the builds
published from that day on. Each line ends with its entry in the
[fork inventory](FORK_CHANGES.md), which has the details, the settings and the
validation. Work that changes nothing a player sees (tests, tooling, ports in
progress) is not listed. Upstream Project Midas's own changes are in
[CHANGELOG.md](CHANGELOG.md).

The days before 2026-12-05 were written on that day from the commit history.
[AGENTS.md](AGENTS.md#whats-new) has the rule for adding a line.

## 2026-12-05

- Added Visual Dead Bodies Kept and Dead Bodies Shootable: dead guards stay where they fall, 100 by default (none in the browser), and can take shots. (FORK-114)
- Added best times for each Relentless level: the difficulty page, the debrief and the Mission Timer show the records of the level Reinforcements is set to. (FORK-115)
- Added What's New: after an update the file-select screen shows a What's New notice with a blue dot, and Iron Sights > System > What's New lists every change, the ones since your last build first. (FORK-117)
- Added Random Blood, from upstream Project Midas, on the Port Options page: with the Paintball cheat on, each blood stain on a character takes a random colour. (FORK-118)
- Added tougher bosses to Relentless 2x, 5x and 10x: Jaws, Xenia, Baron Samedi and Trevelyan get that many times their health and armour. (FORK-119)
- Added Health and Armor to the debrief and to record cards: what Bond finished the mission with, as percents of a full bar. (FORK-098)
- Fixed the browser game running ahead of a phone or tablet that cannot keep up, which made play stutter while the frame counter read 50; a notice now suggests turning Tone Mapping off. (FORK-120)
- Added Skip Intro in Iron Sights > System: the game starts at the file select after the legal screen, without the logos and gun barrel, and a press ends the legal screen. (FORK-121)

## 2026-12-03

- Added Relentless 2x, 5x and 10x to Reinforcements and removed More. (FORK-081)
- Fixed Glow's pale band on snow beside the gun and hand. (FORK-082)

## 2026-12-01

- Added Enemy Boxes and Enemy X-Ray, which show enemies through cover. (FORK-110)

## 2026-11-30

- Added ADS Aim Assist: raising the sights turns the view to an enemy. (FORK-109)

## 2026-11-29

- Added Reset Settings: everything, or one page, back to its defaults. (FORK-103)
- Added 1/2x to 1/8x Reload Speed choices. (FORK-071)
- Added Kill Markers: the hit that kills shows a red marker. (FORK-106)
- Changed aiming with two guns: the view turns and the red reticle stays centred. (FORK-108)
- Changed the names of the ADS spread and kick settings and named the ends of their scales. (FORK-045, FORK-061)
- Fixed Runway's ending song being cut short. (FORK-104)
- Fixed option values and the page counter overlapping long labels and titles. (FORK-105)
- Fixed the watch's Q and commas losing the part that hangs below the line. (FORK-107)
- Fixed the browser game not filling the screen after a turn in Chrome on an iPad. (FORK-025, FORK-028)

## 2026-11-28

- Added the in-game updater, with an Updates page and Automatic as its default. (FORK-095)
- Added mission records behind each best time, shown on the dossier. (FORK-098)
- Added Ammo Capacity: carry more of every weapon's ammo. (FORK-099)
- Added Number Format for ammo counters, with an infinity sign for Infinite Ammo. (FORK-100)
- Changed Room Seams to hide Dam's seams with dark ground, and turned it off by default. (FORK-086)
- Changed HDR Output and Baked Lighting to show no notice at launch or at a mission's start. (FORK-082)
- Fixed the truck being cut away in Dam's under-the-truck intro. (FORK-101)

## 2026-11-27

- Added a native Windows x64 build to the releases. (FORK-094)

## 2026-11-26

- Added x86_64 Linux packages: a tarball, an AppImage and a Steam Deck ZIP. (FORK-031, FORK-089)

## 2026-11-25

- Fixed the cursor after focus returns under XWayland. (FORK-091)
- Fixed weapon icons under Mesa and the Linux save transfer dialogs. (FORK-092)

## 2026-11-15

- Added Reinforcements: more clones and a reinforcement director. (FORK-081)
- Added the Graphics settings Tone Mapping, Looks, HDR Output and Baked Lighting, in the browser too. (FORK-082)
- Added Headshots Only, a mission modifier with its own records. (FORK-083)
- Added Debug Position as an in-game setting. (FORK-084)
- Changed HD textures to load with the stage instead of when first seen. (FORK-090)
- Changed the renderer to answer GL state queries from memory, for faster frames. (FORK-088)
- Fixed the sky showing through Dam's level seams. (FORK-086)
- Fixed Clarity's halo around the gun and hands. (FORK-082)

## 2026-11-14

- Added Hip-Fire Arms: the long guns' ADS arms at the hip. (FORK-075)
- Added Explosive Rounds: a small blast where each bullet lands. (FORK-078)
- Added controller stick-click sprint, Sprint FOV and a sprint indicator. (FORK-006)
- Added a gun filter to the debrief hit map's closer look. (FORK-048)
- Added Double-Tap Fire for browser touch. (FORK-079)
- Added Touch Controls Opacity for browser touch. (FORK-080)
- Changed the idle weapon list to fade to 10%. (FORK-009)
- Changed objective alerts to replace scripted messages that repeat them. (FORK-008)
- Fixed Statue's ground decals and smoothed distant HD grass. (FORK-077)

## 2026-11-11

- Added Lean Left and Lean Right controls and Lean Tilt, an optional camera roll. (FORK-073)
- Added a Fog setting that turns the levels' distance fog off. (FORK-074)
- Changed the browser game to fill the window and follow rotation. (FORK-025)

## 2026-11-10

- Added Projectile Arc: predicted paths and impact markers for thrown and launched weapons. (FORK-069)
- Added Reload Speed: faster player reloads, up to instant. (FORK-071)
- Added Noclip: Quake-style flight through walls. (FORK-072)

## 2026-11-09

- Added ADS for the taser and the watch laser. (FORK-064)
- Added Glass Reflections: the level reflected in glass and shards. (FORK-066)
- Added a build stamp under SELECT FILE. (FORK-020)
- Fixed player options being lost when a stage started before the saves were read. (FORK-067)
- Fixed wall bullet holes not showing on the wall they hit. (FORK-068)
- Fixed outlined digits clipping. (FORK-056)

## 2026-11-08

- Added scene reflections and Gun Glint on weapon metal. (FORK-058)
- Added an ADS Crosshair and aligned the sights to it. (FORK-060)
- Added Weapon Kick: a per-shot recoil spring with Ludicrous and Cartoon modes. (FORK-061)
- Added Tracer Strength: wider, longer, glowing bullet tracers. (FORK-062)
- Added Shotgun Tracers and Decorative Pellets. (FORK-063)
- Added a PARTS tab to the debrief hit map's closer look. (FORK-048)
- Changed the application, favicon and Home Screen icons to the Iron Sights sight mark. (FORK-059)

## 2026-11-07

- Added Shiny Gold Guns: tuned reflections on the gold guns. (FORK-058)
- Added Close HD Matches and closed gaps in HD texture coverage. (FORK-053)
- Added a Custom Texture Packs help page. (FORK-053)
- Changed weapon icons to be prepared in the background, on Linux and in the browser too, and made icons the default. (FORK-019)
- Changed the intro logos to draw with at least 4x MSAA. (FORK-054)
- Changed the weapon strip's icons to be antialiased. (FORK-009)
- Fixed outlined text's outlines at high resolution. (FORK-056)

## 2026-11-06

- Added an in-game download for the Enhanced fonts, in the browser too. (FORK-052)
- Added HD textures as a download the player starts, and custom texture packs. (FORK-053)
- Added Text Antialiasing for small Enhanced text. (FORK-052)
- Fixed browser audio after the page was hidden. (FORK-041)

## 2026-11-05

- Added the debrief hit map of where each bullet struck. (FORK-048)
- Added a Fonts choice between Original and Enhanced, with Enhanced read from files the player installs. (FORK-052)
- Changed scaled text to sit at sub-pixel positions. (FORK-049)
- Removed the bundled HD texture packs and HD HUD ammo icons. (FORK-033, FORK-047)
- Removed the bundled community Enhanced fonts. (FORK-021)

## 2026-11-04

- Added touch controls for the Options folder's sliders and the remaining menus. (FORK-028)
- Added Ludicrous Sprint and stick-overdrag sprint for touch. (FORK-006)
- Added two-gun pairs as their own weapon strip cards. (FORK-009)
- Changed browser startup to prepare shaders in parallel and show each stage's progress. (FORK-025)

## 2026-11-03

- Added distance-independent Hit Sounds. (FORK-043)
- Added the Iron Sights settings page. (FORK-044)
- Added ADS Spread and ADS Recoil settings. (FORK-045)
- Added Steam library artwork to the Steam Deck ZIP. (FORK-046)
- Fixed depth testing after the pistol hand layer in split screen. (FORK-004)

## 2026-11-02

- Added a tank card to the weapon strip. (FORK-009)
- Changed objective alerts to last 3.5 seconds and fade out. (FORK-008)
- Fixed the rocket launcher, shotgun, plated PP7 and detonator ADS poses. (FORK-003)
- Fixed browser audio glitches during transitions. (FORK-041)
- Fixed stray polygons from shell casings in the browser. (FORK-042)

## 2026-11-01

- Added a cue when the main mission objectives are complete. (FORK-008)
- Added a Steam Deck ZIP to the Linux releases. (FORK-031)
- Added offline mission music WAV export. (FORK-040)

## 2026-10-31

- Added a notice when the browser game hitches. (FORK-038)
- Fixed flicker in Dam scenes in the browser. (FORK-024)

## 2026-10-30

- Added HD environment textures across the campaign, on by default. (FORK-033)
- Added portable save import and export on desktop. (FORK-034)
- Added mission-start control hints. (FORK-035)

## 2026-10-29

- Added swipe-look on touch buttons and an independent left trigger. (FORK-028)
- Changed build timestamps to show in the player's local time zone. (FORK-020)

## 2026-10-28

- Added Linux releases: an i686 tarball and an AppImage. (FORK-031)
- Added best times beside the mission difficulties. (FORK-032)
- Changed the rocket launcher's ADS to line up with its iron sights. (FORK-003)

## 2026-10-27

- Added an N64-style touch layout, the default on mobile. (FORK-028)
- Added save import and export to the browser room. (FORK-025)
- Added Windows crash reporting. (FORK-030)
- Added the names of earned cheats to mission selection banners. (FORK-016)
- Changed the health and armor gauges to Automatic by default. (FORK-013)
- Fixed objective alerts covering subtitles and the mission timer. (FORK-008)

## 2026-10-26

- Added a size slider for the always-on crosshair, with live previews. (FORK-010)
- Changed the fork's name to Iron Sights; the Windows game is IronSights.exe. (FORK-002)
- Changed the shared video defaults and the Video options' paging. (FORK-029)
- Fixed mobile touch zoom, menu gestures and stuck controls. (FORK-028)

## 2026-10-25

- Added browser touch controls for phones and tablets. (FORK-028)
- Added throwing-knife ADS grips and throw transitions. (FORK-004)
- Changed the inherited base to Project Midas 1.0.2b. (FORK-026)
- Changed the browser's Exit Game to return to the room, and a remembered ROM to start by itself. (FORK-025)

## 2026-10-24

- Added the browser version, with saves kept in the browser. (FORK-024)
- Added the immersive browser room: a CRT, a console and a cartridge to start the game. (FORK-025)
- Changed rifle forearms to be thicker and completed the watch bracelets in ADS. (FORK-004)

## 2026-10-23

- Added solo suspend points with save and load notices. (FORK-014)
- Added cheat target times beside the HUD mission timer. (FORK-015)
- Added cheat unlock status and target difficulty to mission selection. (FORK-016)
- Added mission wardrobes on the first-person arms and weapon icons. (FORK-017)
- Added Windows player releases built by CI, and an About page. (FORK-018, FORK-020)
- Added Enhanced community fonts. (FORK-021)

## 2026-10-22

- Added hands and forearms in ADS for 13 firearms. (FORK-004)
- Added a sniper scope view with mouse wheel zoom. (FORK-005)
- Added Shift sprint, on by default. (FORK-006)
- Added optional combat feedback. (FORK-007)
- Added named objective notifications. (FORK-008)
- Added the weapon inventory HUD strip with rendered weapon icons. (FORK-009, FORK-011)
- Added smooth aiming reticles and cursors. (FORK-010)
- Added adaptive health and armor gauges. (FORK-013)

## 2026-10-21

- Added aim down sights (ADS) with per-weapon alignment. (FORK-003)
