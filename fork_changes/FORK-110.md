# FORK-110 — Wallhack: Enemy Boxes and Enemy X-Ray show enemies through cover

**Status:** implemented on 2026-11-30 at the owner's request, after a
discussion in which the owner chose both parts, enemies only, split screen
allowed, and asked that the box's bottom edge show health. The owner played
it in the main executable and accepted it on 2026-12-01; the benchmark,
profile, late-load audit, 64-bit gate, browser build and gallery
regeneration were run that day. See Performance and Validation.

**Inherited behaviour:** nothing shows a character the level hides. The game
draws a character only while one of their rooms is drawn, their position is
inside that room's portal box on screen and fog does not hide them
(`posIsOnScreen`, `propobj.c`); otherwise they have a position and no posed
figure.

**Now:** two toggles on **Iron Sights > Enemies**, in the folder
and the watch, both off by default, both in that page's reset list, both
drawn only (nothing a guard or a round does changes):

- **Enemy Boxes** (`[display] enemy_boxes`) draws a box in the HUD around
  every marked character in front of the camera, whether or not the game
  draws them.
- **Enemy X-Ray** (`[display] enemy_xray`) shows the marked characters the
  game is drawing as red-tinted ghosts wherever something covers them.

**Who is marked** (`portWallhackMarks`, `port_wallhack_scan.c`): a character
holding a weapon who is not dying or dead, which is how Auto-Aim picks its
targets, and in multiplayer every other living player (owner's decisions,
2026-11-30: enemies only, and split screen is allowed). An unarmed or
disarmed guard, a scientist and Natalya are not marked. A demo is not
excluded: the marks are drawn, and nothing they read is changed.

**Enemy Boxes:**

- The colour says whether you can see them: green while a straight line from
  the eye reaches Auto-Aim's point on their chest, red while the level, an
  object or a door is in the way (`portProjectileArcSightBlocked`, FORK-069's
  sight line, as ADS Aim Assist uses), and always red for a character the
  game is not drawing.
- The bottom edge is their health (the owner's idea, 2026-11-30): at full
  health it is as thick as 12% of the box's height, 6 at most, and it thins
  to a hairline as damage reaches the character's limit (`chr->damage` of
  `chr->maxdamage`; another player's `bondhealth`). It thickens downward so
  it never covers the feet.
- A number under that edge is the distance in metres, at 100 game units a
  metre: a guard's standing height is 185 units (`chr->chrheight`).
- A character the game draws gets the bounds of their drawn figure
  (`chrGetOnscreenRenderBounds`). One it does not draw has no posed figure,
  so their box is a standing figure's at their position: `chr->ground` to
  `chr->chrheight` above it, `chr->chrwidth` each side, through the frame's
  world-to-view matrix. Such a box does not follow a crouch or a roll.
- A box is at least 3 units each way, is cut to the view and is dropped when
  wholly outside it or nearer than 20 units. At most 48 are kept a player.
- The scan runs once a frame for each player in `lv.c`, after the props
  tick, where FORK-069 says the sight line is safe to call, and walks
  `g_ChrSlots`; the HUD draws its results after `portHudDraw`. The boxes use
  `portHudPanel` and the distances `portHudLabel`.
- `portHudPanel` (`port_hud.c`) now draws through the vector overlay's flat
  fill when a rectangle starts left of the 4:3 band, which a fill rectangle's
  unsigned coordinates cannot reach, so boxes show in a wide window's left
  margin. Text cannot start there either: a box across that edge keeps its
  number at the edge, and one wholly in the left margin has none.

**Enemy X-Ray:**

- The game draws a room's characters before that room's walls, and the rooms
  one after another (`bg.c`), so what covers a character may not be drawn
  when they are. Each marked character's opaque drawing is therefore
  remembered (`portWallhackXrayNote`, one hook in `chrRenderProp`), and once
  every room's opaque geometry and props are down (`portWallhackXrayPass`,
  one hook in `bg.c` before the translucent passes) the remembered figures
  are drawn twice more inside a renderer span (`G_NOOP 0x6A`):
  1. **mark:** every figure, writing no colour or depth, only a stencil mark
     where the figure passes `LEQUAL`, so where it is the surface that shows;
  2. **ghost:** every figure again where the stored depth is nearer
     (`GREATER`) and no figure has marked the pixel, blended as the figure's
     own colour times a red tint (1, 0.42, 0.36) at 80%, the stencil counting
     the pixel so overlapping parts blend once.
- The mark pass keeps a far arm from ghosting over the same guard's visible
  chest. It uses the figure's own program and positions, so its depth
  compares equal with what the first drawing stored. Neither pass writes
  depth. The first batch after the span clears the stencil, which the decal
  window (FORK-077) expects at zero.
- A figure is the model list the character's tick built (body, held weapons,
  hat, `chr->field_20`), which stays valid until the character's own
  translucent pass frees it later in the frame; `drawjointlist` allocates
  nothing from the frame's pools. The pass draws no drop shadows
  (`sub_GAME_7F073FC8(0)`; each character's next drawing sets its own), is
  not cut to a room's portal box as the first drawing is, and leaves a figure
  out when the frame pools lack room for the rest of the frame
  and those pools can grow no more (`portDynPropRoom`, FORK-146; it had
  been 1,024 free commands). At most 32
  figures a view. Translucent and fading characters (the dying) are not
  remembered.
- Only characters the game draws have a figure. One in a room that is not
  drawn, or outside their room's portal box, is not ghosted; Enemy Boxes
  marks those.
- In the renderer: `gfx_ge_xray` (`gfx_pc.cpp`) is set at the tag after a
  flush and cleared with the frame's spans; a batch built in the span is
  never taken by the sorted translucent replay; `gfx_xray.inl`, included by
  `gfx_opengl.cpp`, draws the batch with its own depth, stencil and blend
  state and puts back the depth and blend the backend last set
  (`gfx_opengl_set_use_alpha` records its arguments for this). It asks the
  driver nothing.

**Sources:** rules in [port_wallhack.h](../port/include/port_wallhack.h); the
settings, each player's marks and the boxes in
[port_wallhack.c](../port/src/port_wallhack.c); who is marked and the scan in
[port_wallhack_scan.c](../port/src/port_wallhack_scan.c); the X-ray's game side
in [port_wallhack_xray.c](../port/src/port_wallhack_xray.c) and its GL passes in
[gfx_xray.inl](../port/fast3d/gfx_xray.inl).
[port_hud_label.c](../port/src/port_hud_label.c) is new: `portHudLabelSize`
measures a HUD label, for these distances and for FORK-109's ring labels,
which now use it instead of their own copy. Upstream files carry hooks only:
one line in `src/game/lv.c` (the scan), an include and one line in
`src/game/bondview2.c` (the boxes), one block in `src/game/chr.c` (the note)
and one in `src/game/bg.c` (the pass). In `port/fast3d`: four places in
`gfx_pc.cpp` and three in `gfx_opengl.cpp`. Option bridge in
`port/src/joy_port.c`, rows in `port/src/port_options.c`,
`src/game/front.c` and `port/src/port_watchpages.c`, help in
`port/src/port_option_help.c`, reset list in
`port/src/port_settings_reset.c`, default ini in `port/src/video.c`,
`tools/midas_ini_help.txt`, the README, and the comparison profile `all`.

**Input idioms:** two toggle rows like their neighbours; they step, confirm
and back out with every input as those do. Nothing is unsupported.

**Performance:** off, the defaults, the scan clears two counters, the two
draw hooks test a setting and return, the note in `chrRenderProp` tests a
setting and each batch the backend draws tests one integer. On, Enemy Boxes
adds a walk of the character slots, one sight line for each marked character
the game draws, and four fill rectangles and a short label a box; Enemy
X-Ray sends each marked, drawn character's display list twice more and draws
those batches. Neither adds a shader or a GL object.

Measured on 2026-12-01 (Windows, i7-10870H, RTX 3070 Laptop, 1920x1080
visible, no other game running; medians of three repeats unless said).
"Before" is `32e1a1d1` built with `stock.py --ref HEAD --name before`;
"after" is the worktree's build of this change. The presets that turn the
settings on were temporary lines in `scenarios.json`, not committed.

Off, `bench.py run --smoke` with both builds:

| Scenario | Preset | Average fps, before | after | Render ms, before | after | Draws |
|---|---|---:|---:|---:|---:|---:|
| cradle-fight | default | 563 | 567 | 1.22 | 1.25 | 245 |
| dam-walk | default | 948 | 904 | 0.62 | 0.65 | 122 |
| temple-4p | default | 682 | 684 | 1.18 | 1.20 | 187 |
| cradle-fight | matched | 810 | 804 | 1.10 | 1.11 | 245 |
| dam-walk | matched | 1321 | 1279 | 0.58 | 0.60 | 122 |
| temple-4p | matched | 863 | 861 | 1.12 | 1.12 | 187 |

Cradle and Temple are inside the runs' range. Dam's 5% was outside it in
that session, so Dam was run again with six repeats of each build: 893 and
895 fps, 0.65 and 0.66 ms of render time, inside the runs' 4% range. A
profiled Dam run of each build (`bench_profile.py`) names no wallhack
function among its differences, and `gfx_opengl_draw_triangles`, where the
backend's test is, read 0.026 ms before and 0.022 ms after. Off costs
nothing that these runs can show.

On, the after build against itself:

| Scenario | Render ms, off | Enemy Boxes | Enemy X-Ray | both | Draws, off | Boxes | X-Ray | both | Average fps, off | both |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| cradle-fight | 1.28 | 1.27 | 1.76 | 1.73 | 245 | 252 | 383 | 389 | 567 | 456 |
| dam-walk | 0.67 | 0.72 | 0.88 | 0.91 | 122 | 162 | 183 | 222 | 904 | 723 |
| temple-4p | 1.23 | 1.25 | 1.25 | 1.25 | 187 | 197 | 188 | 198 | 684 | 651 |

(The single-setting columns and their "off" are one session of 27 runs; the
"both" columns and the fps are the smoke session's, whose "off" read 1.25,
0.65 and 1.20 ms.) These are the feature's price, each turned off by its own
setting:

- **Enemy Boxes** costs up to 0.05 ms of render time a frame (Dam, where
  boxes cover guards across the level) and up to 0.04 ms of game time for
  the scan. In the Dam profile, taken with both settings on,
  `portWallhackScan` is 0.027 ms a frame, 0.026 of it the sight lines, and
  the rectangle path (`gfx_draw_rectangle`) rises from 0.068 to 0.121 ms.
- **Enemy X-Ray** costs 0.2 ms a frame at Dam and 0.5 ms at Cradle, where
  many guards are drawn: 3% of a 16.7 ms frame at most. The time is the
  figures going through the renderer's triangle path twice more
  (`gfx_sp_tri1` 0.439 to 0.630 ms at Dam, 0.774 to 1.150 ms at Cradle, with
  both settings on), their texture lookups (`import_texture` 0.048 to 0.109
  and 0.103 to 0.205 ms) and the extra batches in the driver. Drawing a
  batch once for both passes would need the renderer to keep batches and
  their state until the span ends; that was not built for a cheat that is
  off by default.
- Four-player Temple shows almost nothing because no opponent is in view
  there.

**Late loads:** `late_load_audit.py` on Dam, Cradle and Temple
(2026-12-01, HD pack). Two audits with the settings off logged the same
late events (1545, 1345 and 246), and no audit compiled a shader during
play. Against them:

- Enemy Boxes adds 7, 7 and 3 uploads of 8x8 glyph textures: the digits and
  the `m` of the distance numbers at their first use, tens of microseconds
  each, as every HUD glyph is uploaded.
- Enemy X-Ray adds 13, 7 and 1 uploads of 32x32 and 32x48 indexed character
  textures, tens of microseconds each (one of 0.6 ms at Dam). Cause, read
  from a
  `GE_TEXLOGF` frame: the texture cache's palette fingerprint
  (`palette_sum`) covers the whole palette memory, and a figure's short
  palette load leaves the rest as the draw before it left it. In the X-ray
  pass a figure follows other draws than in its first drawing, so the same
  texture and palette can get a second cache entry. The same kind of
  texture uploads during play with the settings off too: the Dam tour makes
  56 such 32x32 uploads.
- Both stay on first use because the combination is known only when it is
  drawn, and none reaches the 3 ms of a `ge: late load:` line. The shaders
  the boxes' fill rectangles and the figures use are in
  `tools/shaders_base.txt` already.

**Validation (2026-11-30 and 2026-12-01, Windows 11, the `goldeneye`
container):**

- `scripts/port/test_ads.sh` passes at 32 and 64 bits with the new
  [test_wallhack.c](../scripts/port/test_wallhack.c), included through
  `test_reload_speed.c`: both settings' rows, defaults and bridge; health
  and metres; a drawn and a standing figure's extents and the near limit;
  the box's least size, its cut to the view and none outside it; the health
  edge's thickness; each player's own marks and their cap; and the boxes
  drawing only with the setting on, a mark in view and the player alive and
  out of the multiplayer menu.
- `settings_placement.py`, `settings_reset.py`, `test_lp64_equiv_cases.py`
  (11 tests), the standards check (0 findings), `lp64_casts.py check` (24,
  all allowed) and `lp64_overlays.py check --no-defects` (1634 sites, 0
  defects) pass. The worktree's Windows build links.
- 64-bit gate (2026-12-01, the same container): `lp64_diagnostics.py gate`
  compiled 380 files of `build/lp64/gate` and 423 of `gate-video` with 0
  failed; `narrowing --check` 0, `unprototyped --check` 3 calls, all
  allowed, `lp64_pointer_types.py check` 121 types as pinned. The MinGW x64
  tree was not configured here (no `SDL.h` for it on this machine); CI runs
  it.
- Browser build (2026-12-01): `web_build.py video --jobs 4
  --callback-types` builds. The settings were not played in a browser.
- Gallery (2026-12-01): `hand_gallery.py generate` with the worktree's
  executable changed 0 image cells; `verify` passes (108 cells, 38 icons).
- In the game, silent hidden 960x540 runs at Dam with `GE_SHOT`
  screenshots, read by eye:
  - From the spawn with both on: red boxes with distances on guards across
    the level (15 to 329 m), one of them in the 16:9 window's left margin;
    the guard 15 m away behind the rock shows as a red ghost inside his
    box, weapon and pose included.
  - From `19850,60,16909` facing the first guard: his box is green with a
    full health edge under his feet and `12M` under it, he has no ghost on
    him, and the two guards 41 and 49 m away behind the rock are red boxes
    with ghosts.
  - Two `GE_FIXEDTICK=1` runs with both settings off gave identical
    pictures at frame 1200. Against them, Enemy X-Ray alone changed 154
    pixels, all inside the two hidden guards' boxes: the visible guard and
    everything else were drawn bit for bit as without it.
  - `GE_GLSHADOW_CHECK=1` with both settings on (again on 2026-12-01):
    22,009 queries answered from memory, 0 mismatches; four-player Temple,
    5,396 and 0.
- Four-player Temple (`GE_MP=temple`, `GE_MPPLAYERS=4`) with both on: each
  view shows red boxes with distances on the other players in front of it.
  No opponent was drawn in a view there, so a ghost of a player was not
  seen: with `GE_FIXEDTICK=1`, Enemy X-Ray on and off gave identical
  pictures.
- Not seen in the game: a health edge thinner than full (no guard was hurt
  in these runs), a ghost of another player, a figure left out for want of
  display-list room, the watch rows, a 4:3 window. The owner's play on
  2026-12-01 ("It looks good") is the check of how both look in motion. Not
  run: the Linux and macOS builds and the browser in play.
