# Iron Sights: fork change inventory

This is the maintained inventory of additions and modifications made by this
fork. Update it whenever repository work changes an entry or introduces a new
area, following [AGENTS.md](AGENTS.md) and [CONTRIBUTING.md](CONTRIBUTING.md).

Each entry is its own file in [fork_changes](fork_changes/), named for its
number, and the list under [Inventory](#inventory) links them, newest first.
[WHATS_NEW.md](WHATS_NEW.md) is the dated list of what changed for players,
each line linking its entries here. The list below is written by
`python scripts/port/fork_inventory.py index` from the entries' first lines;
`new "Title"` starts the next entry and the tool run bare checks the lot.

If a merge or rebase has left a conflict in this file: for two new lines in
the list, run `python scripts/port/fork_inventory.py index`. For a branch
from before 2026-12-05, when the entries were sections of this file, do not
settle it by hand: run `python scripts/port/fork_inventory.py adopt HEAD`
while merging `main` into the branch, as
[AGENTS.md](AGENTS.md#maintain-the-fork-inventory) describes.

## Comparison baseline and scope

- **Upstream project:** [murkantor/Project-Midas](https://github.com/murkantor/Project-Midas).
- **Current inherited baseline:** Project Midas 1.1.0,
  [`9930e8cc922476274940f2c0f8b5c22e29961cbc`](https://github.com/murkantor/Project-Midas/commit/9930e8cc922476274940f2c0f8b5c22e29961cbc).
- **Previous baselines:** Project Midas `main` of 2026-11-08, 1.0.2b and its
  pull request 114 (Random Blood),
  [`adfbbf817cda21fe5918a56cf3292f84ed93e9e4`](https://github.com/murkantor/Project-Midas/commit/adfbbf817cda21fe5918a56cf3292f84ed93e9e4);
  before it Project Midas 1.0.2b,
  [`9062f9f120b7f64d39e5db59500ed50e8e7a6686`](https://github.com/murkantor/Project-Midas/commit/9062f9f120b7f64d39e5db59500ed50e8e7a6686),
  and before it Project Midas 1.0.1,
  [`6be5920beed453b6a81fdf9935fb9851928b718d`](https://github.com/murkantor/Project-Midas/commit/6be5920beed453b6a81fdf9935fb9851928b718d).
- **Initial inventory:** 2026-10-22, covering the fork commits after that baseline
  and the working tree at initialization. At that point, several HUD/rendering/
  icon changes were uncommitted; inclusion here does not imply a release, commit,
  or push.

The baseline advances deliberately from 1.0.1 to 1.0.2b with FORK-026 on
2026-10-25. Earlier entries retain their implementation history; imported 1.0.2b
work belongs to upstream. FORK-026 records overlaps and fork-specific resolutions.
It advances again, from 1.0.2b to `adfbbf81`, with FORK-118 on 2026-12-05; the
Random Blood option that commit adds belongs to upstream, and FORK-118 records
what the fork changed to carry it. It advances to upstream's 1.1.0 release with
FORK-150, merged one upstream commit at a time under FORK-148's plan; what
that release adds belongs to upstream, and FORK-150 records what the fork
changed to carry it. The benchmark tools' stock build
(`scripts/port/bench/stock.py`) stays at the 1.0.2b release.
This describes our differences from the inherited baseline, rather than a live
comparison with upstream's latest branch. The original PC port, its existing
menus, multiplayer features, ROM loaders and other inherited functionality are
not claimed as additions by this fork.

Keep this as a current feature map: update an entry's file when its
implementation changes, retain useful replacement/history notes, and add
separate entries for new areas. Status describes implementation state, not Git
publication state.

## Inventory

- [FORK-151](fork_changes/FORK-151.md) — Android build
- [FORK-150](fork_changes/FORK-150.md) — Upstream 1.1.0 integration (baseline 9930e8cc)
- [FORK-149](fork_changes/FORK-149.md) — A made-up DualSense for harness runs
- [FORK-148](fork_changes/FORK-148.md) — Upstream 1.1.0 merge plan
- [FORK-147](fork_changes/FORK-147.md) — Mission Status Mark: a check when the mission can be finished, a cross when it has failed
- [FORK-146](fork_changes/FORK-146.md) — Frame pools that grow, and one report of how full every pool is
- [FORK-145](fork_changes/FORK-145.md) — Download counts: a nightly job writes down each release file's downloads and draws the README's chart
- [FORK-144](fork_changes/FORK-144.md) — Snow puffs and a smaller hole where bullets hit snow (Visual Snow Impacts)
- [FORK-143](fork_changes/FORK-143.md) — Damage Cooldown: how long a hit protects you from the next
- [FORK-142](fork_changes/FORK-142.md) — On-screen keyboard: a real keyboard types straight away, and paste
- [FORK-141](fork_changes/FORK-141.md) — Indestructible Props: crates, barrels and clutter that shots and explosions cannot break
- [FORK-140](fork_changes/FORK-140.md) — Menu rows: the cursor picks the nearest row
- [FORK-139](fork_changes/FORK-139.md) — CI: a newer push cancels the older run's jobs, and a job no runner took is retried
- [FORK-138](fork_changes/FORK-138.md) — The system's hand pointer over a row that opens the web browser
- [FORK-137](fork_changes/FORK-137.md) — Knockback: none, less or more push when Bond is hit
- [FORK-136](fork_changes/FORK-136.md) — RetroAchievements: client, memory map, play and menus, in the releases since 2026-12-26 (casual mode)
- [FORK-135](fork_changes/FORK-135.md) — Ammo Pickups: none, less or more ammo from each pickup
- [FORK-134](fork_changes/FORK-134.md) — macOS: Metal pipelines are built while loading, not at first draw
- [FORK-133](fork_changes/FORK-133.md) — Standard controller layouts: L1 no longer toggles Classic Mode
- [FORK-132](fork_changes/FORK-132.md) — Windows: the render thread is joined before exit() starts
- [FORK-131](fork_changes/FORK-131.md) — ROM setup window: drop or choose the ROM when none is found
- [FORK-130](fork_changes/FORK-130.md) — Rendering audit: GPU time by pass, slowest-frame attribution, the baseline census and five rounds of experiments
- [FORK-129](fork_changes/FORK-129.md) — Rumble Lab
- [FORK-128](fork_changes/FORK-128.md) — Reload Feel
- [FORK-127](fork_changes/FORK-127.md) — DualSense adaptive triggers
- [FORK-126](fork_changes/FORK-126.md) — Look Sensitivity and ADS Sensitivity for the controller's Look stick
- [FORK-125](fork_changes/FORK-125.md) — Hide Touch With Controller
- [FORK-124](fork_changes/FORK-124.md) — README download buttons
- [FORK-123](fork_changes/FORK-123.md) — Apple TV build
- [FORK-122](fork_changes/FORK-122.md) — Key names SDL gives per platform read as the same key on every build
- [FORK-121](fork_changes/FORK-121.md) — Skip Intro: the game starts at the file select
- [FORK-120](fork_changes/FORK-120.md) — Browser frame pacing: the game keeps to the frames the page shows, and a slow-picture notice on touch
- [FORK-119](fork_changes/FORK-119.md) — Relentless bosses: boss health and armour follow the Relentless level
- [FORK-118](fork_changes/FORK-118.md) — Upstream Random Blood integration (baseline `adfbbf81`)
- [FORK-117](fork_changes/FORK-117.md) — What's New in the game: a notice after an update and a page of changes
- [FORK-116](fork_changes/FORK-116.md) — What's New: a dated list of player-visible changes
- [FORK-115](fork_changes/FORK-115.md) — Reinforcement records: each Relentless level keeps its own best times
- [FORK-114](fork_changes/FORK-114.md) — Visual Dead Bodies Kept: dead guards stay where they fall
- [FORK-113](fork_changes/FORK-113.md) — Pose Lab: a development build for placing the gun, hands and arms
- [FORK-112](fork_changes/FORK-112.md) — The Hardware pacing estimate is worked out only for frames something reads
- [FORK-111](fork_changes/FORK-111.md) — The triangle path keeps its derived state for untextured and one-texture draws
- [FORK-110](fork_changes/FORK-110.md) — Wallhack: Enemy Boxes and Enemy X-Ray show enemies through cover
- [FORK-109](fork_changes/FORK-109.md) — ADS Aim Assist: raising the sights turns the view to an enemy
- [FORK-108](fork_changes/FORK-108.md) — Dual Wield ADS: two guns turn the view and keep the red reticle centred
- [FORK-107](fork_changes/FORK-107.md) — Watch text keeps the letters that hang below the line (Q, comma)
- [FORK-106](fork_changes/FORK-106.md) — Kill Markers: the hit that kills shows red
- [FORK-105](fork_changes/FORK-105.md) — Options sheets: values and the page counter keep clear of long labels and titles
- [FORK-104](fork_changes/FORK-104.md) — A mission's ending song is heard to its end (Runway)
- [FORK-103](fork_changes/FORK-103.md) — Reset Settings: everything, or one page, back to its defaults
- [FORK-102](fork_changes/FORK-102.md) — Worktree builds: one build tree a checkout, installed into the main one
- [FORK-101](fork_changes/FORK-101.md) — Near Depth: Dam's under-the-truck intro keeps the truck whole
- [FORK-100](fork_changes/FORK-100.md) — Number Format: grouped ammo counters, 7k+ and the Infinite Ammo sign
- [FORK-099](fork_changes/FORK-099.md) — Ammo Capacity: carry more or less of every weapon's ammo
- [FORK-098](fork_changes/FORK-098.md) — Mission records: record cards, debrief note and implied-completion times
- [FORK-097](fork_changes/FORK-097.md) — Browser CI: Playwright install during the SDK build
- [FORK-096](fork_changes/FORK-096.md) — CI tests in three parallel legs
- [FORK-095](fork_changes/FORK-095.md) — In-game updater
- [FORK-094](fork_changes/FORK-094.md) — Native Windows x64 build
- [FORK-093](fork_changes/FORK-093.md) — Native macOS build plan
- [FORK-092](fork_changes/FORK-092.md) — Linux weapon icons, icon cache and save transfer dialogs
- [FORK-091](fork_changes/FORK-091.md) — XWayland pointer reset on focus
- [FORK-090](fork_changes/FORK-090.md) — Load before play: late-load audit, HD prefetch, warm-up frames
- [FORK-089](fork_changes/FORK-089.md) — Native 64-bit port: accepted plan; LP64-001 scaffolding, LP64-002 type hygiene, LP64-003 addresses and memory, LP64-004 asset converters, LP64-005 first playable, LP64-006 equivalence and LP64-007 shipping done
- [FORK-088](fork_changes/FORK-088.md) — Faster frames: GL state answered from memory, arm switches read once
- [FORK-087](fork_changes/FORK-087.md) — Profilers for the benchmark runs, and where the time goes
- [FORK-086](fork_changes/FORK-086.md) — Room Seams: Dam's level seams show dark ground, not sky
- [FORK-085](fork_changes/FORK-085.md) — Benchmark suite: fixed-work frame timing against stock
- [FORK-084](fork_changes/FORK-084.md) — Debug Position: the position readout as an in-game setting
- [FORK-083](fork_changes/FORK-083.md) — Headshots Only: a mission modifier with its own records
- [FORK-082](fork_changes/FORK-082.md) — Graphics: Tone Mapping, HDR Output and ray-traced Baked Lighting
- [FORK-081](fork_changes/FORK-081.md) — Reinforcements: more clones and a reinforcement director
- [FORK-080](fork_changes/FORK-080.md) — Touch Controls Opacity for browser touch
- [FORK-079](fork_changes/FORK-079.md) — Double-Tap Fire for browser touch
- [FORK-078](fork_changes/FORK-078.md) — Explosive Rounds: a small blast where each bullet lands
- [FORK-077](fork_changes/FORK-077.md) — Level decals keep the one-sided depth test
- [FORK-076](fork_changes/FORK-076.md) — Silent audit runs
- [FORK-075](fork_changes/FORK-075.md) — Hip-Fire Arms: the long guns' ADS arms at the hip
- [FORK-074](fork_changes/FORK-074.md) — Fog: turn the levels' distance fog off
- [FORK-073](fork_changes/FORK-073.md) — Leaning: Lean Left / Lean Right controls for the stock lean
- [FORK-072](fork_changes/FORK-072.md) — Noclip: Quake-style flight through walls
- [FORK-071](fork_changes/FORK-071.md) — Reload Speed: slower or faster player reloads, up to instant
- [FORK-070](fork_changes/FORK-070.md) — Thrown grenades slide the same at any tick rate
- [FORK-069](fork_changes/FORK-069.md) — Projectile Arc: predicted grenade, rocket, tank shell, hand grenade, knife and mine paths
- [FORK-068](fork_changes/FORK-068.md) — Wall bullet holes draw on the wall they hit
- [FORK-067](fork_changes/FORK-067.md) — Player options survive a stage started before the saves are read
- [FORK-066](fork_changes/FORK-066.md) — Glass Reflections: the level reflected in glass and shards
- [FORK-065](fork_changes/FORK-065.md) — CI retries for transient network failures
- [FORK-064](fork_changes/FORK-064.md) — Taser and watch laser ADS
- [FORK-063](fork_changes/FORK-063.md) — Shotgun Tracers: a tracer per pellet, and Decorative Pellets
- [FORK-062](fork_changes/FORK-062.md) — Tracer Strength: wider, longer, glowing bullet tracers
- [FORK-061](fork_changes/FORK-061.md) — Visual Weapon Kick: a per-shot recoil spring
- [FORK-060](fork_changes/FORK-060.md) — ADS Crosshair: the always-on crosshair while aiming
- [FORK-059](fork_changes/FORK-059.md) — Iron Sights application icons from one generator
- [FORK-058](fork_changes/FORK-058.md) — Richer Reflections and Gun Glint: shinier weapon metal
- [FORK-057](fork_changes/FORK-057.md) — Shader prewarm list recorded over the fork's screens
- [FORK-056](fork_changes/FORK-056.md) — Outlined text keeps clean outlines at high resolution
- [FORK-055](fork_changes/FORK-055.md) — Growth soak audit and a bounded texture-name pool
- [FORK-054](fork_changes/FORK-054.md) — Intro logos always draw with at least 4x MSAA
- [FORK-053](fork_changes/FORK-053.md) — HD texture packs: downloaded or copied in by the player
- [FORK-052](fork_changes/FORK-052.md) — Font styles plan
- [FORK-051](fork_changes/FORK-051.md) — Iron Sights font: open-font MSDF text
- [FORK-050](fork_changes/FORK-050.md) — Open assets and sharp text plan
- [FORK-049](fork_changes/FORK-049.md) — Sub-pixel scaled text
- [FORK-048](fork_changes/FORK-048.md) — Debrief hit map
- [FORK-047](fork_changes/FORK-047.md) — HD HUD ammo icons (removed)
- [FORK-046](fork_changes/FORK-046.md) — Steam library artwork for the Steam Deck ZIP
- [FORK-045](fork_changes/FORK-045.md) — ADS Bullet Spread and Visual ADS Kick
- [FORK-044](fork_changes/FORK-044.md) — Iron Sights settings page and placement rule
- [FORK-043](fork_changes/FORK-043.md) — Distance-independent hit sounds
- [FORK-042](fork_changes/FORK-042.md) — Stray casing polygons in the browser
- [FORK-041](fork_changes/FORK-041.md) — Browser audio output on the render thread
- [FORK-040](fork_changes/FORK-040.md) — Local mission music WAV export
- [FORK-039](fork_changes/FORK-039.md) — Archived upstream PR #104 gameplay capture harness
- [FORK-038](fork_changes/FORK-038.md) — In-game browser hitch notice
- [FORK-037](fork_changes/FORK-037.md) — Private browser hitch diagnostics
- [FORK-036](fork_changes/FORK-036.md) — Buffer and memory-safety audit
- [FORK-035](fork_changes/FORK-035.md) — Desktop mission-start control hints
- [FORK-034](fork_changes/FORK-034.md) — Portable desktop save import and export
- [FORK-033](fork_changes/FORK-033.md) — Native campaign HD texture packs (removed)
- [FORK-032](fork_changes/FORK-032.md) — Best-time column on mission difficulty pages
- [FORK-031](fork_changes/FORK-031.md) — Linux i686 and x86_64 portable releases and AppImage
- [FORK-030](fork_changes/FORK-030.md) — Native Sentry crash reporting and symbol uploads
- [FORK-029](fork_changes/FORK-029.md) — Shared presentation defaults and usable Video pagination
- [FORK-028](fork_changes/FORK-028.md) — Browser touch controls
- [FORK-027](fork_changes/FORK-027.md) — Small upstream hooks and focused fork modules
- [FORK-026](fork_changes/FORK-026.md) — Upstream 1.0.2b integration
- [FORK-025](fork_changes/FORK-025.md) — Immersive browser room
- [FORK-024](fork_changes/FORK-024.md) — Browser target plan and portability groundwork
- [FORK-023](fork_changes/FORK-023.md) — Bright Builds standards adoption and Bun checks
- [FORK-022](fork_changes/FORK-022.md) — Hand and weapon review gallery
- [FORK-021](fork_changes/FORK-021.md) — Enhanced community font textures (removed)
- [FORK-020](fork_changes/FORK-020.md) — Embedded build identity and About links
- [FORK-019](fork_changes/FORK-019.md) — Native first-launch weapon image cache
- [FORK-018](fork_changes/FORK-018.md) — Windows player releases and recorded provenance
- [FORK-017](fork_changes/FORK-017.md) — Mission wardrobe on native arms and unarmed icons
- [FORK-016](fork_changes/FORK-016.md) — Mission-selection cheat status and difficulty hints
- [FORK-015](fork_changes/FORK-015.md) — Mission timer cheat-target comparison
- [FORK-014](fork_changes/FORK-014.md) — Solo suspend points and restore/undo controls
- [FORK-013](fork_changes/FORK-013.md) — Persistent adaptive health and armor gauges
- [FORK-012](fork_changes/FORK-012.md) — Fork inventory maintenance rule
- [FORK-011](fork_changes/FORK-011.md) — Weapon icon mode and model-image generation
- [FORK-010](fork_changes/FORK-010.md) — Smooth aiming reticles and cursors
- [FORK-009](fork_changes/FORK-009.md) — Weapon inventory HUD strip
- [FORK-008](fork_changes/FORK-008.md) — Named objective notifications
- [FORK-007](fork_changes/FORK-007.md) — Optional combat feedback
- [FORK-006](fork_changes/FORK-006.md) — Configurable sprint (Shift hold, stick-click toggle, indicator and FOV)
- [FORK-005](fork_changes/FORK-005.md) — Sniper scope presentation and contextual wheel zoom
- [FORK-004](fork_changes/FORK-004.md) — ADS hands, forearms and transition occlusion
- [FORK-003](fork_changes/FORK-003.md) — ADS controls, movement and weapon alignment
- [FORK-002](fork_changes/FORK-002.md) — Fork identity and gameplay documentation
- [FORK-001](fork_changes/FORK-001.md) — Repository binary hygiene
