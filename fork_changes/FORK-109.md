# FORK-109 — ADS Aim Assist: raising the sights turns the view to an enemy

**Status:** implemented on 2026-11-29 at the owner's request, after a design
discussion in which the owner accepted the levels and rules below. The owner
played it on 2026-11-30, reported the floor-plan sight line (fixed, see Line
of sight), asked for the debug overlay's lit rings and labels, and approved
it for `main`. Windows build played; the browser build compiles; Linux and
macOS were not built. See Validation.

**Inherited behaviour:** Rare's Auto-Aim (`chrpropUpdateAutoaimTarget`,
`chrprop.c`) picks an armed, living character near the screen's centre column
and swings the gun and its crosshair towards them; the camera stays where it
is. Since FORK-003, ADS pins the sights to the view centre, so
`bondview2.c` sets `canAutoAim = 0` while aiming down sights, and a mouse
player gets no Auto-Aim at all unless `mouse_auto_aim` is on. Aiming down
sights therefore had no assist of any kind.

**Now:** **Iron Sights > Aiming and Movement > ADS Aim Assist**
(`[display] ads_aim_assist`, 0 to 4, default 0 = Off), in the Options folder
and on the watch, with a help line and a place in that page's reset list
(FORK-103). It turns the camera, not the gun: each tick it adds degrees of
yaw and pitch beside the mouse's and the Look stick's.

| Level | A new target must be within | On the raise | While the sights stay up |
|---|---|---|---|
| Off (0) | none | none | none |
| Light (1) | 4 degrees of the centre | closes half the angle | nothing |
| Medium (2) | 7 degrees | closes all of it | closes 4 times the remaining angle a second, at most 15 degrees a second |
| Heavy (3) | 12 degrees | closes all of it | 12 times a second, at most 60 degrees a second |
| Aimbot (4) | anyone on screen | puts the centre on the target every tick | the same |

- **The snap.** The target is picked once, by the first frame drawn after the
  sights start to rise: the armed enemy nearest the centre inside the level's
  cone. The view then closes the level's share of that angle in step with the
  ADS blend (`portAimAssistSnapStep`), so it settles as the sights do, 150 ms,
  at any tick rate. With nobody in the cone there is no snap for that raise.
- **The pull.** Medium and Heavy keep a target while the sights are up: a
  share of the remaining angle a second, capped at the level's top speed, so a
  player's own mouse or stick wins easily at Medium. The pull does nothing
  while the centre is on the target's body (its width each side of the aim
  point, up to the top of the head, the same width below), so a player can
  still choose the head. A kept target stays the target out to 1.5 times the
  cone; when it dies, leaves or is hidden, the nearest in the cone is picked.
  Light never pulls and never picks again until the next raise.
- **Targets** are Auto-Aim's: a character or another player on screen,
  holding a weapon, not dying, not flagged `CHRFLAG_NO_AUTOAIM`, so never an
  unarmed civilian or scientist.
- **Line of sight** is a straight line from the eye, not Auto-Aim's. Auto-Aim
  walks the floor plan (`stanTestLineUnobstructed` at the player's eye
  height, ending on the target's tile), which the assist used at first; the
  owner found on 2026-11-30 that it then did nothing at Dam's start with a
  guard in plain view past the low blocks. The floor plan stops at a kerb, a
  block or a gap whatever its height, and the walk fails there. The scan now
  tries four parts of the body in turn: the chest, the head, then a point at
  the chest's height half way to the figure's left edge and one half way to
  its right (`portAimAssistPartPoint`). It aims at the first that the level's
  triangles, an object or a door does not cover (FORK-069's
  `arcSightBlocked`, as `portProjectileArcSightBlocked`; other characters do
  not hide anyone, as with Auto-Aim). So a guard behind low cover or half
  behind a corner is a target and the view goes to the part that shows; one
  with all four points covered is not, and is dropped when he becomes so. A
  Headshots Only stage tries the head alone. A target's cone and its distance
  from the centre are still judged by the chest (the head in Headshots Only)
  before any line is tried.
- **Aim point.** Auto-Aim's own point (`chrGetOnscreenRenderBounds`) is
  mid-torso; a run in Archives showed the sights on the stomach, so the point
  is lifted 30% of the way to the top of the character
  (`PORT_AIM_ASSIST_CHEST_LIFT`), which put them on the upper chest. In a
  Headshots Only stage (FORK-083) the point is 92% of the way up the
  character's height on screen, which put them on the face, and the free zone
  shrinks to 40% of the body's half width around it. Both heights come from
  the model's drawn bounds, not from a head joint: an unusual pose (a raised
  arm above the head) can move them. When the chest is covered and the head
  is taken instead, it has that same head point and zone; a side point's zone
  is the half of the body on its side (`portAimAssistSightFor`).
- **Weapons** are the ones the game flags for Auto-Aim
  (`WEAPONSTATBITFLAG_HAS_AUTO_AIM`): the pistols, submachine guns, rifles,
  both shotguns and the Moonraker laser. The sniper rifle, both launchers,
  throwing knives, the taser and the watch laser have no flag and get no
  assist. With a gun in each hand and Dual Wield ADS on (FORK-108), the assist
  works as for one gun, by the right-hand weapon's flag: a pair keeps
  `portAdsBlend` at 0, so the snap follows `portAdsBlend() +
  portAdsDualBlend()`, of which at most one is above 0. With Dual Wield ADS
  off a pair has no ADS and gets no assist.
- **Inputs.** It applies to the mouse, a controller and browser touch alike,
  and does not read `auto_aim` or `mouse_auto_aim`: those govern Auto-Aim at
  the hip, this governs ADS, and it is off until chosen.
- **Multiplayer.** Every player gets the same level through their own ADS,
  and other players are targets. **No Auto Aim** (`mp_no_auto_aim`) turns it
  off for the match.
- **Demos** get none (`get_is_ramrom_flag`), so recorded input replays as
  recorded. The comparison profile `all` (`lp64_equiv_profile.py`) sets
  Aimbot; none of its routes aims down sights, so it turns nothing there.

**How it runs.** `portAimAssistScan` (`lv.c`, beside
`chrpropUpdateAutoaimTarget`, once a player's props have drawn) measures the
target's angles off the view centre from its view-space position, with
`atanf`, and reports them. On the next tick `portAimAssistTick`
(`bondview2.c`, after `portAdsTick`) works out the turn, and
`bondviewProcessInput` adds `portAimAssistPitchDeg` to `vv_verta` and
`MoveBond` adds `portAimAssistYawDeg` to the yaw, each beside the Look
stick's add. Right and up are positive in both the measurement and the
camera angles. Each read hands the turn over once, and the tick takes what it
turned off the stored angle, so a tick without a new frame turns nothing
twice. State is per player. `GE_AIMASSIST_DBG=1` logs a line a tick while a
target is held (`ge: aim-assist:` with the angle seen and the turn), and
every 30 scans that tried a sight line, their mean and worst cost. The body's
points are the frame's own view-space ones, put in the world with the frame's
view matrix; the scan runs right after `portProjectileArcTick`, where
FORK-069 says its object test is safe to call.

**Debug Aim Assist Cone** (added 2026-11-30 at the owner's request, to tune
the levels by eye): the row under ADS Aim Assist in both menus
(`[display] show_aim_assist_cone`, default 0, in that page's reset list)
draws what the assist looks at. It shows at the hip as well as in ADS, so the
reach can be read before the raise, and draws nothing while ADS Aim Assist is
Off or cannot act (a demo, a weapon without the Auto-Aim flag, No Auto Aim),
in the multiplayer menu or when dead.

- A cyan ring at the level's cone (4, 7 or 12 degrees): an enemy whose aim
  point is inside it is picked. A fainter ring at the hold cone (1.5 times,
  Medium and Heavy only): a kept target stays the target out to there.
  Aimbot has no ring, since it takes anyone on screen.
- The rings turn green for a target (owner's request, 2026-11-30). With the
  sights down, the cone's ring is green, with a green dot on the aim point,
  while raising them now would take someone; the hold cone's ring stays
  cyan, since nothing is kept yet. While a target is held both rings are
  green. Aimbot shows the dot alone. For this the scan also runs with the
  sights down, only while the overlay is on and the assist could act:
  `portAimAssistWanted` asks it for a new target in the level's cone and
  `portAimAssistReport` keeps the find apart from the raise's own state
  (`hasPreview`), which each scan clears and each raise starts without. The
  hip's find is the scan's nearest to the centre at that frame; the raise
  picks again on its own first scan, so the two can differ when enemies move
  between them.
- Each ring carries a faint label centred over its top, in the ring's colour
  (owner's request, 2026-11-30): "new target" on the cone's and "kept
  target" on the hold cone's, through `portHudLabel` at 0.45 scale and 56%
  opacity, measured with `textMeasure` to centre it
  (`portAimAssistDebugLabelAt`). The cone's label sits between the two
  rings. The labels are English only, as the debug rows beside them are.
- While a target is held, a dot on its aim point and, for Medium and Heavy,
  a box for the free zone: the body's half width each side, up to the top of
  the target above the dot and the half width below it. The dot and box are
  green while the centre is inside the zone (or the raise's snap is still
  running) and amber while the pull is turning the view. Light shows its dot
  during the snap only, as it stops looking after it.
- The rings are sized by the view's zoom (`c_recipscalex`, `c_recipscaley`,
  and `g_bondviewSceneWideFactor` for the 2D band of a wide window), so they
  grow as the sights come up and stay round at 16:9. A ring is drawn as a
  circle of `tan(cone)`; the scan's cone is round in the two angles, which
  at 18 degrees is under 2% smaller on the diagonals. The dot is where the
  target was in the last frame drawn, less this tick's turn, so it trails a
  fast turn of the view by a frame.
- `portAimAssistDebugView` (`port_ads_aim_assist.c`) gives the overlay its
  rings and target; the layout rules are in
  [port_ads_aim_assist_debug.h](../port/include/port_ads_aim_assist_debug.h) and
  the drawing, with the shared `portHudEllipse` and `portHudPanel`, in
  [port_ads_aim_assist_debug.c](../port/src/port_ads_aim_assist_debug.c), called
  from `bondview2.c` after `portHudDraw`. Since FORK-110 the labels are
  measured by the shared `portHudLabelSize` (`port_hud_label.c`). The setting goes through
  `portAimAssistOptionGet` and `portAimAssistOptionSet`, so `joy_port.c`
  needs no further lines. It is a toggle row like its neighbours for every
  input. The comparison profile `all` sets it; with Aimbot there it has no
  ring to draw.

**Sources:** rules and tuning in
[port_ads_aim_assist.h](../port/include/port_ads_aim_assist.h); the setting and
each player's state in [port_ads_aim_assist.c](../port/src/port_ads_aim_assist.c);
the target scan and the game's gates in
[port_ads_aim_assist_scan.c](../port/src/port_ads_aim_assist_scan.c). The sight
line is FORK-069's: `portProjectileArcSightBlocked` in
`port/src/port_projectile_arc_world.c` wraps that file's `arcSightBlocked`
with its save and restore of the collision scratch state. Upstream
files carry only hooks: five lines in `src/game/bondview2.c` (include, tick,
pitch, yaw, the debug overlay's draw), one in `src/game/lv.c`. Option bridge
in `port/src/joy_port.c`,
rows in `port/src/port_options.c`, `src/game/front.c` and
`port/src/port_watchpages.c`, help in `port/src/port_option_help.c`, reset
list in `port/src/port_settings_reset.c`, default ini in `port/src/video.c`,
`tools/midas_ini_help.txt` and the README.

**Input idioms:** one enum row like its neighbours; it steps, confirms and
backs out with every input as they do. Nothing is unsupported.

**Performance and late loads:** the assist is gameplay only: it draws
nothing, and nothing is loaded or asked of the GL driver. With the setting
Off, or the sights down, the tick and the scan test that and return; with
them up the scan walks the on-screen prop list once a frame, as Auto-Aim does
at the hip, and tries sight lines only for a character inside the cone and
nearer the centre than the best so far: one line when the chest shows, four
when nothing does. Measured with `GE_AIMASSIST_DBG=1` on 2026-11-30 (Windows,
60 Hz, 30 scans each): at Dam, Medium holding one guard, 0.046 ms a scan
(worst 0.705 ms, the first); at Dam, Aimbot with three guards on screen and
all hidden, twelve lines a scan, 0.252 ms (worst 0.418 ms); in Archives,
Aimbot, 0.035 ms (worst 0.056 ms). That is the assist's price while the
sights are up, at most 1.5% of a 16.7 ms frame in those runs; Off, the
default, costs nothing. Debug Aim Assist Cone is HUD drawing: off, the default, its hook
tests one setting and returns; on, a frame adds at most two ellipse outlines,
two short text labels in the HUD's own font, one filled dot and four fill
rectangles through the existing HUD primitives, with no texture, shader or GL
object of its own, so there is nothing to load late. On, it also runs the
scan with the sights down, which Off never does: at Dam at Medium and Light
with one guard in the cone, 0.02 to 0.05 ms a scan over each 30 (worst single
scan 0.76 ms), from the `GE_AIMASSIST_DBG` lines of the 2026-11-30 ring runs.

The overlay's price, measured on 2026-11-30 (Windows, i7-10870H, RTX 3070
Laptop, 1920x1080 visible, three repeats): one executable against itself, as
the benchmark guide allows for a change behind a switch, the `default` preset
against the same with `ads_aim_assist=2` and `show_aim_assist_cone=1` (a
temporary preset in `scenarios.json`, not committed). Median, with the runs'
range:

| Scenario | Average fps, off | on | Render ms, off | on | Draws, off | on |
|---|---:|---:|---:|---:|---:|---:|
| cradle-fight | 522 (506 to 523) | 512 (507 to 514) | 1.302 | 1.532 | 245 | 268 |
| dam-walk | 889 (856 to 896) | 810 (796 to 810) | 0.655 | 0.880 | 122 | 141 |
| temple-4p | 623 (599 to 635) | 614 (606 to 618) | 1.289 | 1.292 | 187 | 187 |

The overlay is about 0.23 ms of render time a frame where it draws, beyond
the runs' range at Dam; in the four-player Temple run its draws did not
change, so it drew nothing there. One profiled run of dam-walk each way
(`GE_PROFILE`, `bench_profile.py`): the render thread 1.234 to 1.350 ms a
frame, of which `gfx_ge_vector_overlay` 0.012 to 0.182 ms, and the text's
`gfx_dp_texture_rectangle` 0.077 to 0.083 ms; the game thread 0.42 to
0.46 ms. So the price is the two ring outlines through the shared vector
overlay, about 0.085 ms each, and the labels are 0.006 ms. It is this debug
overlay's price while it is on; `show_aim_assist_cone=0`, the default, draws
nothing. The build was not compared with one of the commit before: with both
settings at their defaults the hooks test a setting and return.

FORK-111 (2026-11-30) looked into the rings' price. It is the generic
triangle path's work for 576 triangles a ring, not the GL driver, and a
seventh of it was draw state derived again for every triangle, which
FORK-111 removed: the overlay 14% cheaper (0.204 to 0.175 ms a frame in
profiled runs sampled four times as often as those above) and Render ms with
the overlay on 7 to 9% lower in the three scenarios. The rest stays this
overlay's price while it is on.

Late loads: the profiled runs with the overlay on logged one more shader
compile than those without (`320d020d818a818a 00000f12` at Dam,
`010d010d0a080a08 10000c11` at Cradle). Both are in `tools/shaders_base.txt`,
which a benchmark run folder does not have, so an install compiles them
while loading. `late_load_audit.py` was not run: it plays the default
settings, where the overlay is off.

**Validation (2026-11-29, Windows 11, the `goldeneye` container):**

- `scripts/port/test_ads.sh` passes at 32 and 64 bits with the new
  [test_ads_aim_assist.c](../scripts/port/test_ads_aim_assist.c), included
  through `test_reload_speed.c`: the default, ini clamp and menu reach; the
  five tunings; the Off, demo, No Auto Aim and weapon gates; angles and the
  round cone; the snap adding up to the whole angle at 30, 60, 120 and
  240 Hz, and Light to half; the pull's share, cap and free zone; Aimbot's
  one-tick lock; one pick a raise; a tick without a new frame turning
  nothing twice; per-player state and the drop on lowering the sights.
- In the game, hidden and silent, on Archives with the PP7 at 60 Hz, the ADS
  audit (`GE_ADS_AUDIT=4`, `GE_ADS_AUDIT_TRANSITIONS=1`) raising the sights
  on the two guards at the spawn, `GE_CHEATS=invuln,invis,guns`,
  `GE_AIMASSIST_DBG=1`:
  - Aimbot: the nearer guard was 15.4 degrees right and 1.2 below; one tick
    turned exactly that, the next frame saw it 0.06 degrees off, and it then
    held at 0.003.
  - Medium, with `GE_SPAWNLOOK=31` putting that guard 5.6 degrees off: 0.70
    degrees a tick over the raise's eight ticks, 0.005 degrees off as the
    blend reached 1, then no turn (the free zone) while the guard's idle sway
    moved him 0.003 degrees a tick.
  - Light, with `GE_SPAWNLOOK=33` (3.84 degrees off): 0.24 degrees a tick,
    ending 1.92 off, half, and nothing after.
  - Medium with `GE_SPAWNLOOK=-31` (the guard far outside the cone) and Off:
    no target, no turn.
  - Screenshots of the settled sights: on the stomach at Auto-Aim's own
    point, on the upper chest with the lift, on the face with
    `headshots_only=1`.
- `settings_placement.py`, `settings_reset.py`, `test_lp64_equiv_cases.py`
  (11 tests), `test_harness_widths.sh` and `bun
  scripts/bright-builds-check.ts all` (0 findings) pass.
- The 64-bit static checks in the x86_64 container: `lp64_diagnostics.py
  gate` compiled all 373 files of `build/lp64/gate` and all 416 of
  `gate-video`; `narrowing --check` (0), `unprototyped --check` (3, all
  allowed) and `lp64_pointer_types.py check` (121, as pinned) pass on those
  two trees; `lp64_casts.py check` (24, all allowed) and `lp64_overlays.py
  check --no-defects` (1634 sites, 0 defects) pass. The MinGW x64 tree was
  not checked here: 12 of its files that include `SDL.h` did not compile for
  want of that header in this container run (the other 414 did, the three
  new files among them), so CI's run of that tree is the check.
- The worktree's Windows build links (`worktree_build.py`). `joy_port.c` and
  `bondview2.c` are strict-tier gallery inputs: before the sync below the
  gallery was regenerated with that executable, and both passes verified 108
  of 108 cases with 0 changed image cells.
- Synced with `main` at `47f22390` on 2026-11-30 (this entry was FORK-104
  until `main` took that number). The sync showed that a pair of guns, new in
  FORK-108, picked a target and never turned at Light, Medium and Heavy,
  because the snap read only `portAdsBlend`; the two-gun blend fixed it and
  `testAimAssistTwoGuns` covers it. Rerun after the sync: `test_ads.sh` at
  both widths, `settings_placement.py`, `settings_reset.py`, the standards
  check, `lp64_casts.py check`, `lp64_overlays.py check --no-defects` and the
  Windows build. Not rerun after it: the game runs above, the 64-bit gate
  trees and the gallery, which is to be regenerated before this is committed.
- Debug Aim Assist Cone (2026-11-30): the harness's three new checks pass at
  both widths (which rings each level shows; an angle drawn where the scan's
  rule reads it back; the centre inside the drawn box exactly when the pull's
  rule says it is on the body; the default, the gates, and the target, zone
  and pull colour through a raise at Medium, Light and Aimbot). In the game,
  a silent hidden 960x540 run of Archives at Medium with `GE_SPAWNLOOK=31`
  and `GE_SHOT` screenshots, read by eye: at the hip both rings are round and
  centred, with the guard, 5.6 degrees off, inside the inner one; during the
  raise the rings are larger, the dot sits on his upper chest and the box
  runs from his hat to below his chest and spans his body; settled, the dot
  is at the centre. Not looked at: Heavy, the amber pull colour, a 4:3
  window, split screen, two guns, the watch row.
- The straight sight line (2026-11-30): `testAimAssistParts` passes at both
  widths (the order of the parts, the head alone in Headshots Only, where
  each part is on a body and its free zone); the standards check,
  `lp64_casts.py check` and `lp64_overlays.py check --no-defects` pass. In
  the game, silent hidden 960x540 runs at Dam with `GE_SPAWNXYZ` and a
  temporary log line giving the old floor-plan verdict beside the new one:
  - From `19850,60,16909` facing the first guard, 1,190 units away past the
    kerb and the low blocks and in plain view: the floor plan refused him
    (no object in the way; the walk failed), the line reached his chest,
    Aimbot locked on and Medium closed its 3.2 degrees over the raise. The
    same from `19950` and `20019`, and from `18895,60,17850` on the second
    guard at 2,559 units, read in an enlarged screenshot with the debug dot
    on his chest.
  - From `19731,60,16922` and two spots with nothing between, both agreed.
  - From the spawn, where the rock and the truck hide that guard, and from
    the spawn turned to face him: both refused him, all four parts covered.
  - Archives at Aimbot locked on in one tick as before.
  Not seen in the game: a guard whose chest is covered and whose head or
  side is taken; the rules for that are the harness's.
- The owner played the straight sight line on 2026-11-30 and found the
  assist working past Dam's low blocks.
- The lit rings and their labels (2026-11-30): the debug checks moved to
  [test_ads_aim_assist_debug.c](../scripts/port/test_ads_aim_assist_debug.c),
  included by `test_ads_aim_assist.c`, which had passed the 628-line limit;
  `testAimAssistDebugPreview` (the hip scan asked for only with the overlay
  on and the assist able to act, the cone's ring lit for its find and not
  the hold cone's, each scan starting over, a raise starting without it,
  both rings lit while a target is held) and the label's placement pass at
  both widths, and the standards check passes with the new files counted.
  In the game, silent hidden 960x540 runs at Dam from `19850,60,16909` with
  `GE_SHOT` screenshots, read by eye: at Medium facing the first guard, the
  cone's ring and the dot on his chest are green at the hip and the hold
  cone's ring cyan, and both are green through the raise and while held;
  turned 23 degrees from him both rings are cyan; Light shows its one ring
  green with the dot; both labels read above their rings. Aimbot was run
  only turned away, with nobody on screen, and drew nothing; its dot at the
  hip was not seen. Not looked at: Heavy, a 4:3 window, split screen, the
  labels under the Enhanced and Original text styles.
- Before the push (2026-11-30), on the final sources: `test_ads.sh` at both
  widths, `settings_placement.py`, `settings_reset.py`, the standards check
  (0 findings), `lp64_casts.py check` (24, all allowed) and
  `lp64_overlays.py check --no-defects` (1634 sites, 0 defects) pass. In the
  x86_64 container `lp64_diagnostics.py gate` compiled all 376 files of
  `build/lp64/gate` and all 419 of `gate-video`; `narrowing --check` (0),
  `unprototyped --check` (3, all allowed) and `lp64_pointer_types.py check`
  (121, as pinned) pass on those two trees. `unprototyped` first caught the
  label code calling `strncpy` and `strcat` without a prototype, fixed by
  including `str.h`. The MinGW x64 tree again lacked `SDL.h` in this
  container (417 of its files compiled, the 12 that include it did not), so
  CI's run of that tree is the check. The gallery was regenerated with the
  worktree's executable: both passes verified 108 of 108 cases with 0
  changed image cells, and `verify` passes. The benchmark, profile and
  late-load figures are under Performance and late loads.
- The browser build compiles and links: `web_build.py video --jobs 4
  --callback-types` compiled 371 of 371 sources in its function-pointer
  audit with 0 failed, and after the `str.h` line `web_build.py video
  --jobs 4` rebuilt `port_ads_aim_assist_debug.c` and linked. It was not
  run in a browser.
- Not run: the Linux and macOS builds; the browser build in a browser; Heavy
  in the game (its rules are covered by the harness); two guns in the game;
  a moving target; a controller, touch or multiplayer session.

**RetroAchievements (2026-12-23, [FORK-136](FORK-136.md)).** In a build with
RetroAchievements, achievements pause while this setting is at Aimbot.

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) a teammate in
Co-Op is never this assist's target (`portAimAssistPlayerAllowed`, which
`test_ads_aim_assist.c` covers). That is upstream's rule for Auto-Aim there.
In a match other players stay targets.
