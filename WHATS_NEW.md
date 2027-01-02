# What's new in Iron Sights

Player-visible changes, by the day they were committed, newest first.
Every push to `main` publishes a build, so a day's lines are in the builds
published from that day on. Each line ends with links to its entries in the
[fork inventory](FORK_CHANGES.md), which have the details, the settings and
the validation. Work that changes nothing a player sees (tests, tooling, ports
in progress) is not listed. Upstream Project Midas's own changes are in
[CHANGELOG.md](CHANGELOG.md).

The days before 2026-12-05 were written on that day from the commit history.
[AGENTS.md](AGENTS.md#whats-new) has the rule for adding a line.

## 2027-01-01

- Added Co-Op: 2 to 4 players play the missions together in split screen, each after the first with a controller; achievements are paused in it ([FORK-150](fork_changes/FORK-150.md), [FORK-136](fork_changes/FORK-136.md))
- Added King of the Hill, Pad Intentions, Capture the Flag and Swop 'n' Pop to multiplayer, and teams of four colors ([FORK-150](fork_changes/FORK-150.md))
- Added Mirrored to multiplayer's arenas, Statue and Cradle as arenas, and a page to choose which arenas Random may pick ([FORK-150](fork_changes/FORK-150.md))
- Added a Music page and a head picker to multiplayer, Overhead Names above players, and Radar Height for who is above or below you ([FORK-150](fork_changes/FORK-150.md))
- Added a Cheats page to multiplayer: its switches last until you close the game, so Turbo Mode, Paintball Mode and the five others you could leave on start off now ([FORK-150](fork_changes/FORK-150.md))
- Changed You Only Live Twice from a scenario to a set-up under Load Settings ([FORK-150](fork_changes/FORK-150.md))
- Changed 3P Wide Top to work in a three-player split, and Flag Tag's score to the time the flag was held ([FORK-150](fork_changes/FORK-150.md))
- Added Player Windows: players 2 to 4 each get a window of their own ([FORK-150](fork_changes/FORK-150.md))
- Added LTK Difficulties (Tweaks): License to Kill and Dark LTK below 00 Agent, with their own best times ([FORK-150](fork_changes/FORK-150.md))
- Added Tweaks and Fixes pages, with Cheat Hints, More Guard Heads, More Bullet Holes, Easy Pickups, Cutscene Actions, Train Patch and Cradle Patch; Train Patch and Cutscene Actions pause achievements ([FORK-150](fork_changes/FORK-150.md), [FORK-136](fork_changes/FORK-136.md))
- Changed Skip Intro's place: it moved from Iron Sights > System to the Tweaks page ([FORK-121](fork_changes/FORK-121.md), [FORK-150](fork_changes/FORK-150.md))
- Fixed guards thinking twice as often as on the N64, which made them quicker to react and harder ([FORK-150](fork_changes/FORK-150.md))
- Changed automatic guns to fire at the N64's measured rate, a third slower than before, for you and for guards ([FORK-150](fork_changes/FORK-150.md))
- Changed Shoot-Through Fix to start off in solo for new installs, as the original plays; your saved choice is kept ([FORK-150](fork_changes/FORK-150.md))
- Fixed Jungle ignoring its special room portals in the 32-bit Windows game ([FORK-150](fork_changes/FORK-150.md))
- Added Gyro Aiming, Touchpad and Player Light for controllers that have them ([FORK-150](fork_changes/FORK-150.md))
- Added Rumble Strength, and Trigger Rumble for Xbox controllers ([FORK-150](fork_changes/FORK-150.md))
- Fixed rumble ending too soon at high frame rates; it now lasts as long as on the N64 ([FORK-150](fork_changes/FORK-150.md))
- Added Adaptive Triggers for the DualSense, off to start: each gun has its own trigger feel without delaying a shot ([FORK-127](fork_changes/FORK-127.md), [FORK-150](fork_changes/FORK-150.md))
- Changed the name of Iron Sights' Adaptive Triggers to Trigger Break; your setting is kept ([FORK-127](fork_changes/FORK-127.md))
- Added mouse Acceleration, Outer Deadzone, Mine Auto-Switch and a screenshot key you can bind ([FORK-150](fork_changes/FORK-150.md))
- Added HD Font (Video): the game's text from font files of your own, put in Data/Textures/Base/Font ([FORK-150](fork_changes/FORK-150.md), [FORK-052](fork_changes/FORK-052.md))
- Added Adaptive and VRR to VSync ([FORK-150](fork_changes/FORK-150.md))
- Fixed see-through surfaces, such as shot glass and foliage, drawing in the wrong order ([FORK-150](fork_changes/FORK-150.md))
- Changed the save file to Data/Saves/midas.sav: your eeprom.bin is read into it once and kept, but an older build cannot read the new file ([FORK-150](fork_changes/FORK-150.md))
- Added best times to the hundredth of a second, and times above 17:03 are kept exactly ([FORK-150](fork_changes/FORK-150.md))
- Changed what happens to a damaged save: it is set aside as midas.sav.damaged and your last backup is loaded, where the game used to start over ([FORK-150](fork_changes/FORK-150.md), [FORK-093](fork_changes/FORK-093.md))
- Changed crash reports to a dated file each in Data/Logs, the newest 30 kept, in place of crash.log ([FORK-150](fork_changes/FORK-150.md), [FORK-094](fork_changes/FORK-094.md))
- Changed the game to SDL3, which reads controllers, sound and the window; the update puts its file beside the game by itself ([FORK-150](fork_changes/FORK-150.md))
- Fixed the game closing itself on slower PCs while it was still starting, loading a level or restarting after an update ([FORK-094](fork_changes/FORK-094.md))
- Fixed a crash in long fights with Visual Dead Bodies Kept on, once there was too much blood to keep it on every body ([FORK-114](fork_changes/FORK-114.md))
- Fixed a crash in long fights where hundreds of dropped guns lay in one area ([FORK-146](fork_changes/FORK-146.md))
- Fixed the Apple TV giving up on its weapon icons, and so showing names instead, when it first started with HDR Output on ([FORK-019](fork_changes/FORK-019.md))
- Fixed updates not installing on Windows and Linux after some releases: the game looked for a download that was not there ([FORK-095](fork_changes/FORK-095.md), [FORK-139](fork_changes/FORK-139.md))
- Fixed the sight being half size in two-player Co-Op ([FORK-010](fork_changes/FORK-010.md))
- Fixed black windows with HDR Output and Player Windows both on; HDR Output is off while the windows are open ([FORK-082](fork_changes/FORK-082.md))
- Changed thrown grenades to stop sooner after they land, as on the N64; the Projectile Arc shows the new distance ([FORK-070](fork_changes/FORK-070.md), [FORK-069](fork_changes/FORK-069.md))

## 2026-12-28

- Added the in-game updater to the Mac build: it updates itself at launch, and a copy that cannot update where it is moves to Applications first ([FORK-095](fork_changes/FORK-095.md))

## 2026-12-27

- Changed the Challenge Ended and Achievements Active pop-ups to stay 5 seconds instead of 3 ([FORK-136](fork_changes/FORK-136.md))
- Changed the Mission Status Mark to appear at once, with no animation ([FORK-147](fork_changes/FORK-147.md))

## 2026-12-26

- Added RetroAchievements (Options > Achievements): log in to earn the GoldenEye 007 set's achievements as you play, in casual mode; not in the browser build ([FORK-136](fork_changes/FORK-136.md))
- Fixed Indestructible Props: a crate that holds a gun or ammo now stays whole and keeps it, and the two consoles in front of Aztec's vents break again with All Clutter, so the level can be finished ([FORK-141](fork_changes/FORK-141.md))
- Fixed a crash with many guards in view, which Reinforcements together with Enemy X-Ray could cause on some levels ([FORK-146](fork_changes/FORK-146.md))
- Fixed guards' bullet tracers breaking up into blotchy orange strips for seconds at a time on Surface ([FORK-062](fork_changes/FORK-062.md))
- Fixed the All Main Objectives Complete alert on Bunker 2 and Archives showing before Natalya can leave with you, and changed its second line to name what is left, such as To Finish: Escape With Natalya ([FORK-008](fork_changes/FORK-008.md))
- Fixed the Achievement List showing each Surface mission's achievements under both Surface 1 and Surface 2, and each Bunker mission's under both Bunker 1 and Bunker 2; challenge marks are fixed the same way ([FORK-136](fork_changes/FORK-136.md))
- Added Mission Status Mark: a green check at the top right when the mission can be finished, a red cross when an objective has failed ([FORK-147](fork_changes/FORK-147.md))
- Changed the objective alert card, achievement pop-ups and challenge marks to share one margin and top line; HUD Layout Wide puts the pop-ups at the window's edge ([FORK-008](fork_changes/FORK-008.md), [FORK-136](fork_changes/FORK-136.md), [FORK-147](fork_changes/FORK-147.md))
- Changed the achievements' challenge marks to hide with the rest of the HUD while the health display shows after a hit ([FORK-136](fork_changes/FORK-136.md), [FORK-147](fork_changes/FORK-147.md))
- Fixed a Challenge Ended pop-up showing as a mission began for an achievement's challenge that was still under way ([FORK-136](fork_changes/FORK-136.md))

## 2026-12-24

- Added Damage Cooldown (Iron Sights > Challenges): how long a hit protects you from the next one, from none at all to three times as long ([FORK-143](fork_changes/FORK-143.md))
- Added Visual Snow Impacts: your bullets kick up a puff of snow and leave a smaller hole in Surface's snow ([FORK-144](fork_changes/FORK-144.md))

## 2026-12-23

- Fixed bullet tracers that pass close to you looking bent and broken up at Tracer Strength above 100% ([FORK-062](fork_changes/FORK-062.md))
- Changed the menu cursor to your system's hand pointer over rows that open your web browser ([FORK-138](fork_changes/FORK-138.md))
- Changed Iron Sights to open from the Options screen itself instead of from Gameplay; the watch still has it under Gameplay ([FORK-044](fork_changes/FORK-044.md))
- Changed menu rows to pick the one nearest the cursor, so pointing just above a row no longer picks the row before it ([FORK-140](fork_changes/FORK-140.md))
- Added Indestructible Props (Iron Sights > Challenges): shots and explosions no longer break crates and barrels, or all clutter; anything a mission needs still breaks ([FORK-141](fork_changes/FORK-141.md))
- Changed where Ammo Capacity, Ammo Pickups and Knockback are: they moved from Aiming and Movement to the new Iron Sights > Challenges page ([FORK-099](fork_changes/FORK-099.md), [FORK-135](fork_changes/FORK-135.md), [FORK-137](fork_changes/FORK-137.md), [FORK-141](fork_changes/FORK-141.md))
- Changed the on-screen keyboard to take typing straight away when it is opened with a key or a mouse click, and added paste with Ctrl+V or Command+V ([FORK-142](fork_changes/FORK-142.md))

## 2026-12-20

- Added HDR Output on Apple TV (tvOS 26 or later), on to start: a picture brighter than white on an HDR television; turn on Match Dynamic Range in the Apple TV's Video and Audio settings first (Iron Sights > Graphics) ([FORK-082](fork_changes/FORK-082.md), [FORK-123](fork_changes/FORK-123.md))
- Changed HDR Output to start on in new Mac installs: highlights are brighter on an XDR display or a dimmed one, and nothing changes otherwise; others can turn it on in Iron Sights > Graphics ([FORK-082](fork_changes/FORK-082.md))
- Fixed some characters, such as 1 and 6, sitting a pixel lower than their neighbours with Enhanced fonts after the Files screen ([FORK-052](fork_changes/FORK-052.md))
- Fixed bullet tracers at Tracer Strength above 100% turning into large flat orange sheets when they pass close to the camera, most often on Surface ([FORK-062](fork_changes/FORK-062.md))
- Fixed Bond's wrist not matching his hand's colour during a karate chop: it now takes the room's light and tint as the hand does ([FORK-017](fork_changes/FORK-017.md))
- Fixed Bond's hands and arms on rifles, SMGs and shotguns looking dim and ignoring the room: they now darken and tint with the gun, and match his hands on pistols ([FORK-017](fork_changes/FORK-017.md))
- Changed the red reticle and the menu cursor: thicker lines, pointed at the centre ([FORK-010](fork_changes/FORK-010.md))
- Added Visual Reticle Weight, Visual Reticle Inner Ends and Visual Reticle Outer Ends to HUD Additions: how thick the red reticle's lines are, and flat, round or pointed ends for them ([FORK-010](fork_changes/FORK-010.md))
- Changed the always-on and ADS crosshair to thicker lines, and added Always Crosshair Weight to HUD Additions to set them; Fine is the old look ([FORK-010](fork_changes/FORK-010.md))
- Changed the red of the reticle, the menu cursor and the crosshairs to the original cursor's pure red ([FORK-010](fork_changes/FORK-010.md))
- Added Visual Reticle Shading to HUD Additions, on to start: the red reticle and crosshair are lit from above like the original cursor, bright on top and dark below ([FORK-010](fork_changes/FORK-010.md))
- Fixed the red reticle's lines drawing darker where they cross its circle ([FORK-010](fork_changes/FORK-010.md))
- Added 1/4x and 1/2x to Ammo Capacity (Iron Sights > Aiming and Movement), so you can carry less ammo than the original game allows ([FORK-099](fork_changes/FORK-099.md))
- Added Knockback (Iron Sights > Aiming and Movement): hits can push you not at all, half as far, or 2x, 3x or 5x as far ([FORK-137](fork_changes/FORK-137.md))

## 2026-12-19

- Fixed stray dark pixels beside text on Apple TV, such as a dot under each digit with Enhanced fonts ([FORK-123](fork_changes/FORK-123.md))
- Changed the game in the browser to draw each frame in over a third less processor time, and to load a level about a fifth sooner ([FORK-130](fork_changes/FORK-130.md))
- Changed Adaptive Triggers to start Off in new installs: waiting for the trigger's break can delay rapid fire, and its help line now says so; turn it on in Iron Sights > Combat Feedback ([FORK-127](fork_changes/FORK-127.md))
- Changed HDR Output to start on in new Windows installs: highlights are brighter while Windows has HDR on for the display, and nothing changes otherwise; others can turn it on in Iron Sights > Graphics ([FORK-082](fork_changes/FORK-082.md))
- Changed the default controller layouts so L1 (LB) no longer switches Classic Mode on and off; bind it in Controls if you want it on a button ([FORK-133](fork_changes/FORK-133.md))
- Changed outlined HUD text to draw in less processor time, for faster frames, most of all in four-player matches and in the browser ([FORK-130](fork_changes/FORK-130.md))

## 2026-12-18

- Fixed freezes of about a tenth of a second in play with HD textures on, by doing more of their loading with the level; a level takes a moment longer to load ([FORK-130](fork_changes/FORK-130.md))
- Fixed the game sometimes freezing or crashing instead of closing on Windows ([FORK-132](fork_changes/FORK-132.md))
- Added a window on Windows, Linux and macOS that asks for your ROM when the game finds none: drop the file on it or choose it, and the game copies it into its Data folder and starts ([FORK-131](fork_changes/FORK-131.md))
- Fixed freezes in a mission's first seconds in the browser, by preparing more shaders at startup; the first start takes about a second longer ([FORK-130](fork_changes/FORK-130.md))
- Changed HD textures and explosions to show sharp the first time they are seen; a level takes a moment longer to load ([FORK-130](fork_changes/FORK-130.md))

## 2026-12-12

- Changed Glass Reflections, Tone Mapping and pistol arms to draw in less time, for faster frames ([FORK-130](fork_changes/FORK-130.md))
- Fixed short stalls on a Mac the first time each kind of surface was drawn after installing or updating the game; that work is now done as the game starts, so the first start after an install or update takes two seconds longer ([FORK-134](fork_changes/FORK-134.md))
- Added HDR Output on Mac: a picture brighter than white on an XDR or dimmed display, from the launch after you turn it on; HDR Brightness sets how much of the screen's range it takes, 75% to start (Iron Sights > Graphics) ([FORK-082](fork_changes/FORK-082.md))

## 2026-12-11

- Fixed guards sent by Relentless and its 2x, 5x and 10x levels arriving without guns or hats once about 30 of them were alive ([FORK-081](fork_changes/FORK-081.md))
- Fixed a failed or cancelled Enhanced Fonts download on Windows taking up to a minute to say so, and a busy server's wait being cut short ([FORK-052](fork_changes/FORK-052.md))
- Added the Apple TV: build it on your own Mac and install it on your own Apple TV with your own ROM; it needs a Mac with Xcode and an Apple developer account, and the README's Apple TV button opens the guide ([FORK-123](fork_changes/FORK-123.md), [FORK-124](fork_changes/FORK-124.md))
- Added Adaptive Triggers for the DualSense: each gun has its own trigger pull that breaks as the shot fires, single-shot guns fire once a pull, and automatic fire rattles (Iron Sights > Combat Feedback) ([FORK-127](fork_changes/FORK-127.md))
- Added Reload Feel: the controller pulses as a gun is reloaded or drawn, and a DualSense's trigger ticks (Iron Sights > Combat Feedback) ([FORK-128](fork_changes/FORK-128.md))
- Fixed a DualSense paired by Bluetooth not rumbling on Windows, for hits and Reload Feel alike ([FORK-128](fork_changes/FORK-128.md))

## 2026-12-10

- Added Look Sensitivity and ADS Sensitivity (Iron Sights > Aiming and Movement): slow the controller's Look stick, or only while aiming, without slowing walking or running; ADS Sensitivity starts at 0.6 ([FORK-126](fork_changes/FORK-126.md))
- Changed the Enhanced Fonts download to fetch ten files at once, about 17 times faster ([FORK-052](fork_changes/FORK-052.md))
- Changed Hip-Fire Arms to start on in new installs: rifles, SMGs, shotguns and launchers show both hands at the hip too; others can turn it on in Iron Sights > Aiming and Movement ([FORK-075](fork_changes/FORK-075.md))

## 2026-12-08

- Added Hide Touch With Controller (Iron Sights > HUD Additions, browser): pressing a controller button hides the touch controls; tap the screen to bring them back ([FORK-125](fork_changes/FORK-125.md))
- Added Ammo Pickups (Iron Sights > Aiming and Movement): ammo boxes, crates and dropped guns can give no ammo, 1/4, 1/2, 2x or 5x as much ([FORK-135](fork_changes/FORK-135.md))

## 2026-12-07

- Fixed Dam's music and gun sounds being heard over the startup screens the first time the game prepares its weapon icons ([FORK-019](fork_changes/FORK-019.md))
- Fixed binds to the Menu key being lost at the next start on Linux, and binds to the Windows, Command, Option and Menu keys being lost when the keyboard's binds are copied between Windows, Linux and a Mac ([FORK-122](fork_changes/FORK-122.md))
- Fixed the blue dot beside What's New on the file-select screen looking blocky and sitting low; it is now a smooth circle level with the text ([FORK-117](fork_changes/FORK-117.md))
- Added a macOS download for Apple Silicon Macs ([FORK-093](fork_changes/FORK-093.md))

## 2026-12-06

- Fixed Export on Linux replacing a backup without asking when its name was typed without .json ([FORK-092](fork_changes/FORK-092.md))
- Fixed Export on Linux showing an error after the backup was saved ([FORK-092](fork_changes/FORK-092.md))
- Fixed the Linux file chooser sometimes keeping the game waiting after a file was chosen ([FORK-092](fork_changes/FORK-092.md))
- Added the platform and processor type to About / Build Info ([FORK-020](fork_changes/FORK-020.md), [FORK-093](fork_changes/FORK-093.md))
- Fixed binds to the Windows and Menu keys being lost at the next start on Windows ([FORK-122](fork_changes/FORK-122.md))

## 2026-12-05

- Added Visual Dead Bodies Kept and Dead Bodies Shootable: dead guards stay where they fall, 100 by default (none in the browser), and can take shots. ([FORK-114](fork_changes/FORK-114.md))
- Added best times for each Relentless level: the difficulty page, the debrief and the Mission Timer show the records of the level Reinforcements is set to. ([FORK-115](fork_changes/FORK-115.md))
- Added What's New: after an update the file-select screen shows a What's New notice with a blue dot, and Iron Sights > System > What's New lists the changes, those since your last build first, with a Full List on GitHub button. ([FORK-117](fork_changes/FORK-117.md))
- Added Random Blood, from upstream Project Midas, on the Port Options page: with the Paintball cheat on, each blood stain on a character takes a random colour. ([FORK-118](fork_changes/FORK-118.md))
- Added tougher bosses to Relentless 2x, 5x and 10x: Jaws, Xenia, Baron Samedi and Trevelyan get that many times their health and armour. ([FORK-119](fork_changes/FORK-119.md))
- Added Health and Armor to the debrief and to record cards: what Bond finished the mission with, as percents of a full bar. ([FORK-098](fork_changes/FORK-098.md))
- Fixed the browser game running ahead of a phone or tablet that cannot keep up, which made play stutter while the frame counter read 50; a notice now suggests turning Tone Mapping off. ([FORK-120](fork_changes/FORK-120.md))
- Added Skip Intro in Iron Sights > System: the game starts at the file select after the legal screen, without the logos and gun barrel, and a press ends the legal screen. ([FORK-121](fork_changes/FORK-121.md))
- Added hat hits, gun hits and kills by explosion, melee, thrown knife, tank run-over and others to the debrief hit map's closer look; each shows only when it is not 0. ([FORK-048](fork_changes/FORK-048.md))
- Changed the Weapon Strip: in split-screen it sits lower, on the ammo counters' row, with the weapon's name above it, and in every view it shows fewer cards where it would cover the health and armor arcs. ([FORK-009](fork_changes/FORK-009.md))

## 2026-12-03

- Added Relentless 2x, 5x and 10x to Reinforcements and removed More. ([FORK-081](fork_changes/FORK-081.md))
- Fixed Glow's pale band on snow beside the gun and hand. ([FORK-082](fork_changes/FORK-082.md))

## 2026-12-01

- Added Enemy Boxes and Enemy X-Ray, which show enemies through cover. ([FORK-110](fork_changes/FORK-110.md))

## 2026-11-30

- Added ADS Aim Assist: raising the sights turns the view to an enemy. ([FORK-109](fork_changes/FORK-109.md))

## 2026-11-29

- Added Reset Settings: everything, or one page, back to its defaults. ([FORK-103](fork_changes/FORK-103.md))
- Added 1/2x to 1/8x Reload Speed choices. ([FORK-071](fork_changes/FORK-071.md))
- Added Kill Markers: the hit that kills shows a red marker. ([FORK-106](fork_changes/FORK-106.md))
- Changed aiming with two guns: the view turns and the red reticle stays centred. ([FORK-108](fork_changes/FORK-108.md))
- Changed the names of the ADS spread and kick settings and named the ends of their scales. ([FORK-045](fork_changes/FORK-045.md), [FORK-061](fork_changes/FORK-061.md))
- Fixed Runway's ending song being cut short. ([FORK-104](fork_changes/FORK-104.md))
- Fixed option values and the page counter overlapping long labels and titles. ([FORK-105](fork_changes/FORK-105.md))
- Fixed the watch's Q and commas losing the part that hangs below the line. ([FORK-107](fork_changes/FORK-107.md))
- Fixed the browser game not filling the screen after a turn in Chrome on an iPad. ([FORK-025](fork_changes/FORK-025.md), [FORK-028](fork_changes/FORK-028.md))

## 2026-11-28

- Added the in-game updater, with an Updates page and Automatic as its default. ([FORK-095](fork_changes/FORK-095.md))
- Added mission records behind each best time, shown on the dossier. ([FORK-098](fork_changes/FORK-098.md))
- Added Ammo Capacity: carry more of every weapon's ammo. ([FORK-099](fork_changes/FORK-099.md))
- Added Number Format for ammo counters, with an infinity sign for Infinite Ammo. ([FORK-100](fork_changes/FORK-100.md))
- Changed Room Seams to hide Dam's seams with dark ground, and turned it off by default. ([FORK-086](fork_changes/FORK-086.md))
- Changed HDR Output and Baked Lighting to show no notice at launch or at a mission's start. ([FORK-082](fork_changes/FORK-082.md))
- Fixed the truck being cut away in Dam's under-the-truck intro. ([FORK-101](fork_changes/FORK-101.md))

## 2026-11-27

- Added a native Windows x64 build to the releases. ([FORK-094](fork_changes/FORK-094.md))

## 2026-11-26

- Added x86_64 Linux packages: a tarball, an AppImage and a Steam Deck ZIP. ([FORK-031](fork_changes/FORK-031.md), [FORK-089](fork_changes/FORK-089.md))

## 2026-11-25

- Fixed the cursor after focus returns under XWayland. ([FORK-091](fork_changes/FORK-091.md))
- Fixed weapon icons under Mesa and the Linux save transfer dialogs. ([FORK-092](fork_changes/FORK-092.md))

## 2026-11-15

- Added Reinforcements: more clones and a reinforcement director. ([FORK-081](fork_changes/FORK-081.md))
- Added the Graphics settings Tone Mapping, Looks, HDR Output and Baked Lighting, in the browser too. ([FORK-082](fork_changes/FORK-082.md))
- Added Headshots Only, a mission modifier with its own records. ([FORK-083](fork_changes/FORK-083.md))
- Added Debug Position as an in-game setting. ([FORK-084](fork_changes/FORK-084.md))
- Changed HD textures to load with the stage instead of when first seen. ([FORK-090](fork_changes/FORK-090.md))
- Changed the renderer to answer GL state queries from memory, for faster frames. ([FORK-088](fork_changes/FORK-088.md))
- Fixed the sky showing through Dam's level seams. ([FORK-086](fork_changes/FORK-086.md))
- Fixed Clarity's halo around the gun and hands. ([FORK-082](fork_changes/FORK-082.md))

## 2026-11-14

- Added Hip-Fire Arms: the long guns' ADS arms at the hip. ([FORK-075](fork_changes/FORK-075.md))
- Added Explosive Rounds: a small blast where each bullet lands. ([FORK-078](fork_changes/FORK-078.md))
- Added controller stick-click sprint, Sprint FOV and a sprint indicator. ([FORK-006](fork_changes/FORK-006.md))
- Added a gun filter to the debrief hit map's closer look. ([FORK-048](fork_changes/FORK-048.md))
- Added Double-Tap Fire for browser touch. ([FORK-079](fork_changes/FORK-079.md))
- Added Touch Controls Opacity for browser touch. ([FORK-080](fork_changes/FORK-080.md))
- Changed the idle weapon list to fade to 10%. ([FORK-009](fork_changes/FORK-009.md))
- Changed objective alerts to replace scripted messages that repeat them. ([FORK-008](fork_changes/FORK-008.md))
- Fixed Statue's ground decals and smoothed distant HD grass. ([FORK-077](fork_changes/FORK-077.md))

## 2026-11-11

- Added Lean Left and Lean Right controls and Lean Tilt, an optional camera roll. ([FORK-073](fork_changes/FORK-073.md))
- Added a Fog setting that turns the levels' distance fog off. ([FORK-074](fork_changes/FORK-074.md))
- Changed the browser game to fill the window and follow rotation. ([FORK-025](fork_changes/FORK-025.md))

## 2026-11-10

- Added Projectile Arc: predicted paths and impact markers for thrown and launched weapons. ([FORK-069](fork_changes/FORK-069.md))
- Added Reload Speed: faster player reloads, up to instant. ([FORK-071](fork_changes/FORK-071.md))
- Added Noclip: Quake-style flight through walls. ([FORK-072](fork_changes/FORK-072.md))

## 2026-11-09

- Added ADS for the taser and the watch laser. ([FORK-064](fork_changes/FORK-064.md))
- Added Glass Reflections: the level reflected in glass and shards. ([FORK-066](fork_changes/FORK-066.md))
- Added a build stamp under SELECT FILE. ([FORK-020](fork_changes/FORK-020.md))
- Fixed player options being lost when a stage started before the saves were read. ([FORK-067](fork_changes/FORK-067.md))
- Fixed wall bullet holes not showing on the wall they hit. ([FORK-068](fork_changes/FORK-068.md))
- Fixed outlined digits clipping. ([FORK-056](fork_changes/FORK-056.md))

## 2026-11-08

- Added scene reflections and Gun Glint on weapon metal. ([FORK-058](fork_changes/FORK-058.md))
- Added an ADS Crosshair and aligned the sights to it. ([FORK-060](fork_changes/FORK-060.md))
- Added Weapon Kick: a per-shot recoil spring with Ludicrous and Cartoon modes. ([FORK-061](fork_changes/FORK-061.md))
- Added Tracer Strength: wider, longer, glowing bullet tracers. ([FORK-062](fork_changes/FORK-062.md))
- Added Shotgun Tracers and Decorative Pellets. ([FORK-063](fork_changes/FORK-063.md))
- Added a PARTS tab to the debrief hit map's closer look. ([FORK-048](fork_changes/FORK-048.md))
- Changed the application, favicon and Home Screen icons to the Iron Sights sight mark. ([FORK-059](fork_changes/FORK-059.md))

## 2026-11-07

- Added Shiny Gold Guns: tuned reflections on the gold guns. ([FORK-058](fork_changes/FORK-058.md))
- Added Close HD Matches and closed gaps in HD texture coverage. ([FORK-053](fork_changes/FORK-053.md))
- Added a Custom Texture Packs help page. ([FORK-053](fork_changes/FORK-053.md))
- Changed weapon icons to be prepared in the background, on Linux and in the browser too, and made icons the default. ([FORK-019](fork_changes/FORK-019.md))
- Changed the intro logos to draw with at least 4x MSAA. ([FORK-054](fork_changes/FORK-054.md))
- Changed the weapon strip's icons to be antialiased. ([FORK-009](fork_changes/FORK-009.md))
- Fixed outlined text's outlines at high resolution. ([FORK-056](fork_changes/FORK-056.md))

## 2026-11-06

- Added an in-game download for the Enhanced fonts, in the browser too. ([FORK-052](fork_changes/FORK-052.md))
- Added HD textures as a download the player starts, and custom texture packs. ([FORK-053](fork_changes/FORK-053.md))
- Added Text Antialiasing for small Enhanced text. ([FORK-052](fork_changes/FORK-052.md))
- Fixed browser audio after the page was hidden. ([FORK-041](fork_changes/FORK-041.md))

## 2026-11-05

- Added the debrief hit map of where each bullet struck. ([FORK-048](fork_changes/FORK-048.md))
- Added a Fonts choice between Original and Enhanced, with Enhanced read from files the player installs. ([FORK-052](fork_changes/FORK-052.md))
- Changed scaled text to sit at sub-pixel positions. ([FORK-049](fork_changes/FORK-049.md))
- Removed the bundled HD texture packs and HD HUD ammo icons. ([FORK-033](fork_changes/FORK-033.md), [FORK-047](fork_changes/FORK-047.md))
- Removed the bundled community Enhanced fonts. ([FORK-021](fork_changes/FORK-021.md))

## 2026-11-04

- Added touch controls for the Options folder's sliders and the remaining menus. ([FORK-028](fork_changes/FORK-028.md))
- Added Ludicrous Sprint and stick-overdrag sprint for touch. ([FORK-006](fork_changes/FORK-006.md))
- Added two-gun pairs as their own weapon strip cards. ([FORK-009](fork_changes/FORK-009.md))
- Changed browser startup to prepare shaders in parallel and show each stage's progress. ([FORK-025](fork_changes/FORK-025.md))

## 2026-11-03

- Added distance-independent Hit Sounds. ([FORK-043](fork_changes/FORK-043.md))
- Added the Iron Sights settings page. ([FORK-044](fork_changes/FORK-044.md))
- Added ADS Spread and ADS Recoil settings. ([FORK-045](fork_changes/FORK-045.md))
- Added Steam library artwork to the Steam Deck ZIP. ([FORK-046](fork_changes/FORK-046.md))
- Fixed depth testing after the pistol hand layer in split screen. ([FORK-004](fork_changes/FORK-004.md))

## 2026-11-02

- Added a tank card to the weapon strip. ([FORK-009](fork_changes/FORK-009.md))
- Changed objective alerts to last 3.5 seconds and fade out. ([FORK-008](fork_changes/FORK-008.md))
- Fixed the rocket launcher, shotgun, plated PP7 and detonator ADS poses. ([FORK-003](fork_changes/FORK-003.md))
- Fixed browser audio glitches during transitions. ([FORK-041](fork_changes/FORK-041.md))
- Fixed stray polygons from shell casings in the browser. ([FORK-042](fork_changes/FORK-042.md))

## 2026-11-01

- Added a cue when the main mission objectives are complete. ([FORK-008](fork_changes/FORK-008.md))
- Added a Steam Deck ZIP to the Linux releases. ([FORK-031](fork_changes/FORK-031.md))
- Added offline mission music WAV export. ([FORK-040](fork_changes/FORK-040.md))

## 2026-10-31

- Added a notice when the browser game hitches. ([FORK-038](fork_changes/FORK-038.md))
- Fixed flicker in Dam scenes in the browser. ([FORK-024](fork_changes/FORK-024.md))

## 2026-10-30

- Added HD environment textures across the campaign, on by default. ([FORK-033](fork_changes/FORK-033.md))
- Added portable save import and export on desktop. ([FORK-034](fork_changes/FORK-034.md))
- Added mission-start control hints. ([FORK-035](fork_changes/FORK-035.md))

## 2026-10-29

- Added swipe-look on touch buttons and an independent left trigger. ([FORK-028](fork_changes/FORK-028.md))
- Changed build timestamps to show in the player's local time zone. ([FORK-020](fork_changes/FORK-020.md))

## 2026-10-28

- Added Linux releases: an i686 tarball and an AppImage. ([FORK-031](fork_changes/FORK-031.md))
- Added best times beside the mission difficulties. ([FORK-032](fork_changes/FORK-032.md))
- Changed the rocket launcher's ADS to line up with its iron sights. ([FORK-003](fork_changes/FORK-003.md))

## 2026-10-27

- Added an N64-style touch layout, the default on mobile. ([FORK-028](fork_changes/FORK-028.md))
- Added save import and export to the browser room. ([FORK-025](fork_changes/FORK-025.md))
- Added Windows crash reporting. ([FORK-030](fork_changes/FORK-030.md))
- Added the names of earned cheats to mission selection banners. ([FORK-016](fork_changes/FORK-016.md))
- Changed the health and armor gauges to Automatic by default. ([FORK-013](fork_changes/FORK-013.md))
- Fixed objective alerts covering subtitles and the mission timer. ([FORK-008](fork_changes/FORK-008.md))

## 2026-10-26

- Added a size slider for the always-on crosshair, with live previews. ([FORK-010](fork_changes/FORK-010.md))
- Changed the fork's name to Iron Sights; the Windows game is IronSights.exe. ([FORK-002](fork_changes/FORK-002.md))
- Changed the shared video defaults and the Video options' paging. ([FORK-029](fork_changes/FORK-029.md))
- Fixed mobile touch zoom, menu gestures and stuck controls. ([FORK-028](fork_changes/FORK-028.md))

## 2026-10-25

- Added browser touch controls for phones and tablets. ([FORK-028](fork_changes/FORK-028.md))
- Added throwing-knife ADS grips and throw transitions. ([FORK-004](fork_changes/FORK-004.md))
- Changed the inherited base to Project Midas 1.0.2b. ([FORK-026](fork_changes/FORK-026.md))
- Changed the browser's Exit Game to return to the room, and a remembered ROM to start by itself. ([FORK-025](fork_changes/FORK-025.md))

## 2026-10-24

- Added the browser version, with saves kept in the browser. ([FORK-024](fork_changes/FORK-024.md))
- Added the immersive browser room: a CRT, a console and a cartridge to start the game. ([FORK-025](fork_changes/FORK-025.md))
- Changed rifle forearms to be thicker and completed the watch bracelets in ADS. ([FORK-004](fork_changes/FORK-004.md))

## 2026-10-23

- Added solo suspend points with save and load notices. ([FORK-014](fork_changes/FORK-014.md))
- Added cheat target times beside the HUD mission timer. ([FORK-015](fork_changes/FORK-015.md))
- Added cheat unlock status and target difficulty to mission selection. ([FORK-016](fork_changes/FORK-016.md))
- Added mission wardrobes on the first-person arms and weapon icons. ([FORK-017](fork_changes/FORK-017.md))
- Added Windows player releases built by CI, and an About page. ([FORK-018](fork_changes/FORK-018.md), [FORK-020](fork_changes/FORK-020.md))
- Added Enhanced community fonts. ([FORK-021](fork_changes/FORK-021.md))

## 2026-10-22

- Added hands and forearms in ADS for 13 firearms. ([FORK-004](fork_changes/FORK-004.md))
- Added a sniper scope view with mouse wheel zoom. ([FORK-005](fork_changes/FORK-005.md))
- Added Shift sprint, on by default. ([FORK-006](fork_changes/FORK-006.md))
- Added optional combat feedback. ([FORK-007](fork_changes/FORK-007.md))
- Added named objective notifications. ([FORK-008](fork_changes/FORK-008.md))
- Added the weapon inventory HUD strip with rendered weapon icons. ([FORK-009](fork_changes/FORK-009.md), [FORK-011](fork_changes/FORK-011.md))
- Added smooth aiming reticles and cursors. ([FORK-010](fork_changes/FORK-010.md))
- Added adaptive health and armor gauges. ([FORK-013](fork_changes/FORK-013.md))

## 2026-10-21

- Added aim down sights (ADS) with per-weapon alignment. ([FORK-003](fork_changes/FORK-003.md))
