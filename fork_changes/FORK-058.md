# FORK-058 — Richer Reflections and Gun Glint: shinier weapon metal

**Status:** Implemented in all builds (2026-11-07, extended twice 2026-11-08:
scene reflection and Gun Glint, then the level reflection and the glint fix);
Windows built and tested, Linux and browser not built locally. The owner
play-tested each part: a gentle contrast curve suits the speckled gold guns
and the silver guns look best without it (2026-11-07); the scene reflection
no longer flickered after smoothing, and the glint "looks nice" and went to
the other ordinary guns (2026-11-08). The setting was named Shiny Gold Guns
until 2026-11-08, when it took the scene reflection and became Richer
Reflections ("Better Reflective Guns" overran the Options folder's value
column).

Upstream draws the Cougar Magnum (`ITEM_RUGER`), Golden Gun, Silver PP7 and
Gold PP7 with N64 sphere mapping: `gunfire.c` sets `g_WeaponEnvmapLight`
(ambient 150, one white directional light) and a camera reflection lookat, and
fast3d computes reflection texture coordinates per vertex (`G_TEXTURE_GEN`).
The draw multiplies an I4 64x64 (Magnum, Silver PP7) or CI8 32x32 (Golden Gun,
Gold PP7) reflection by the lighting, through a two-mip trilinear blend.

**Gameplay > Iron Sights > System > Richer Reflections** (`[display]
shiny_weapons`: 0 Off, 1 On; default 1) and **Gun Glint** (`[display]
gun_glint`, default 1), after Text Antialiasing in the Options folder and the
watch. With Richer Reflections on, the Golden Gun's and Gold PP7's reflection
texture gets a luminance S-curve (contrast 0.5) and a highlight lift (gain
0.4), scaling colour by a luminance ratio so gold stays gold and fading towards
white past white, and all four shiny guns take the scene reflection below
(the silver guns without the curve, unless `silver = 1`). Gun Glint adds the
moving highlight below to the ordinary guns. Off, those guns draw exactly as
upstream. Both are ordinary toggle rows, so keyboard, mouse, gamepad and touch
adjust them like any other.

- **Scene reflection** (shiny reflections candidate 3a,
  `port/fast3d/gfx_screen_env.inl`). The shiny gun draws after the world and
  before the HUD, so when its span opens the backend copies the target (the
  scene so far, resolving MSAA) into a mipmapped texture. At the span's first
  shiny batch a warp pass builds a 64x64 sphere map in the game's own
  `G_TEXTURE_GEN` layout: each texel's reflection of the view ray, mirrored
  forward when it points behind the camera (shade faded across the seam to
  `screen_back` 0.85), samples the copy at a blurred mip (`screen_blur` 8);
  the authored texture times that scene relative to the screen's average
  brightness (its 1x1 mip) is mixed in by `screen` (0.5), so the metal keeps
  its colour and level-to-level brightness. Each new map is blended into the
  last (`screen_smooth` 0.2, reset on a weapon change). Shiny batches sample
  it on both texture units; the game's lookup, lighting and floor shading are
  unchanged. First tries rejected: the raw scene replaced the gold and went
  dark; unsmoothed and less blurred, it flickered as the player moved
  (frame-to-frame change of the reflection while walking in Facility:
  median 19.5 / 255 before, about 6-9 after). It can only show what is on
  screen, so walking straight changes it little; the level reflection below
  replaces it by default.
- **Level reflection** (candidate 4, `port/fast3d/gfx_envcube.inl`; owner
  play-tested 2026-11-08: "decently better"). At each shiny span the backend
  renders the level around the camera into a cube (six camera-aligned 128x128
  faces in a 3x2 atlas, cleared to the level's fog/sky colour sent with G_NOOP
  `0x60`), and the warp pass samples it instead of the screen copy, so the
  guns reflect walls passing by and what is behind the player. The cube draws
  the room cache's retained GPU buffers (`gfx_roomcache.inl`), skipping
  translucent and lit draws; props, characters and rooms not yet seen are
  missing. GoldenEye loads the camera's rotation and position with the
  perspective into the projection matrix (`bondview2.c`) and gives each room
  only its offset as modelview, so `roc_env_note` splits the camera out of the
  projection (which also yields the game's near and far planes) and keeps each
  room's placement in one reference space, rebuilt with the current camera.
  With `room_cache = 0` (the PC default), Richer Reflections puts the cache in
  an internal capture-only mode 3 (`roc_hooks.c` `portRoomCacheSetMode`, also
  called at boot and when the setting changes in `video.c`; a
  `headless_stubs.c` answer for builds without a renderer): rooms are recorded
  once and never replayed, model parts do not register, and the frame draws as
  before (outside the gun, the hip view matched the screen-copy run pixel for
  pixel; replay mode 2 changed hundreds of thousands of level pixels). The
  render-side switch is `roc_env_only` in `gfx_pc.cpp`'s cache dispatch.
  Debug build cost: CPU 0.27-0.35 ms per cube on Facility and 0.58-0.90 ms on
  Dam, GPU 0.06-0.18 ms (`GE_ENVCUBE_TIME=1`, which is off in a run with
  FORK-130's `GE_GPUPROF`, whose `envcube` pass is the same figure;
  `GE_ENVCUBE_DUMP=n` writes the
  n-th atlas). Nothing limits the room count yet, so the cost grows as a
  level is explored. `map = 0` returns to the screen copy. Since FORK-066
  (2026-11-09) the cube is built at most once per frame and shared with Glass
  Reflections, whose setting also asks for the capture-only mode.
- **Reflection colour** (both sources). The first play-test found the blue
  sky on the gold guns uncanny: the scene multiplied the metal per channel.
  The scene now contributes only brightness (`screen_hue` 0; 1 restores its
  colours), and half of it (`screen_mirror` 0.5) shows as the scene itself in
  the metal's average colour (a 4x4-tap mean of the authored image) rather
  than as light and dark on the pattern, which near-white silver images had
  clipped and their stripes hid. On Dam, turning the scene on changes the
  Silver PP7 about as much as the Golden Gun (mean 31-32 vs 33-44 per changed
  pixel).
- **Gun Glint** (`port/fast3d/gfx_glint.inl`). The ordinary guns, PP7 to
  sniper rifle (`ITEM_WPPK`..`ITEM_SNIPERRIFLE`, less `glint_skip`), are
  prelit (no vertex normals) and their metal is nearly black, and the game
  draws texture x shade, so a highlight in the shade could not show (first
  try: 0-208 pixels changed). Instead, `port_shiny.c` loads the camera's
  reflection axes (`gSPLookAt`) at the span, vertices record their camera-space
  positions, and after each metal batch its triangles are drawn again
  additively (ONE, ONE; depth tested, not written) with a per-pixel
  Blinn-Phong highlight from the face normal and a world-fixed overhead light
  rotated into camera space, dimmed by the floor shade (strength `glint`
  0.25, `glint_power` 64). Metal means an image whose mean saturation is at
  most `glint_sat` 12 (the PP7's metal measured 0; skin and wood 28-119), and
  draws bracketed by G_NOOP `0x61` never take it: the generated sleeve
  (`port_native_arms.c`) and the native hand pass (`model.c`, two calls in the
  existing `#ifndef TARGET_N64` code beside `portPartCacheEmit`). A value per
  face washed whole faces grey and was replaced by the per-pixel pass.
  Fixed 2026-11-08 after the owner saw a layer over the AR33's sight: the pass
  drew whole triangles, so the rear sight's transparent hole brightened by
  about 14/255, and in ADS a sloped face towards the eye nearly doubled in
  brightness over the sight picture. Images with any see-through texel
  (alpha below 128) no longer count as metal, blended and cutout draws
  (`use_alpha`) take no glint. An audit of every gun (Facility, hip, mid-raise
  and ADS, glint on vs off, before and after) found the AR33 sight the only
  see-through overlap; the hip glint is unchanged on every other gun except the
  DD44, whose 71-pixel glint went with its image's transparent texels. The fix
  first also faded the glint out in ADS; the owner asked to keep it there, so
  `glint_ads` (shiny_weapons.ini, default 1) sets the share kept at full ADS,
  scaled linearly with the ADS blend (G_NOOP `0x62` carries `portAdsBlend()`
  from `port_shiny.c`); 0 restores the fade. With the default, every gun's ADS
  glint matches its pre-fix pixel count, except the AR33's excluded rear sight
  (11,897 → 10,397 changed pixels, the sight post and hole untouched). The
  owner play-tested it. The regenerated hand gallery's images are again
  identical to those before the fade.

- **Span.** `portShinyWeaponTag` (`port/src/port_shiny.c`) brackets the
  first-person weapon draw with G_NOOP `0x5E` (item in the low byte, 0 =
  closed; `0x5D` is FORK-056's outline tag) for the four shiny items and the
  ordinary guns; knives keep the stock look. A gun taking neither the tuned
  look nor the scene reflection drops the span; the ordinary guns take only
  the glint. Inside it, only reflection-mapped triangles change: the
  native hands and other triangles without texture generation keep the stock
  lighting, UVs and textures (`scripts/port/arm_rendering.md`).
- **Advanced tuning.** An optional `shiny_weapons.ini` beside midas.ini (the
  game never writes it; re-read twice a second, so edits apply in play)
  overrides the shipped values: `gold` and `silver` (which guns), `contrast`,
  `gain`, `levels` (stretch the image's range), `ambient` (lighting floor, -1
  keeps 150), `diffuse` (directional light multiplier), `room` (share of the
  floor-tile darkening kept, below), `coverage` (reflection coordinate scale),
  `sweep` (shift with camera yaw and pitch), `drift` (constant shift, like the
  intro logo's spin), `sharp` (no mip chain on the reflection), `bloom` (0 off,
  1 subtle, 2 ludicrous, with `bloom_threshold` and `bloom_strength`), the
  scene reflection's `screen*` keys, `map`, `screen_hue`, `screen_mirror`, the
  glint's `glint*` keys and `log`
  (or `GE_SHINY_LOG`: draw state on stderr). Coverage, sweep and drift fold
  coordinates with a triangle wave instead of clamping. Documented in
  `tools/midas_ini_help.txt`. These keys are not midas.ini options, so they
  need no `settings_placement.py` entry; being file-only, they need no input
  handling.
- **Bloom** (off by default). Upstream has none. The backend mirrors every
  draw in the span into its own buffer (target size, own depth buffer, cleared
  at the span's start) with the same program and depth state: batches whose
  bound texture is the shiny reflection in colour, the rest (hands, matte
  parts) as black through a ZERO/ZERO blend, so it holds only the reflective
  pixels left visible, in either draw order. At the span's end a
  soft-threshold bright pass (smoothstep over 0.25 of luma) downsamples it to
  half size, a 9-tap separable Gaussian runs `passes` times with a growing
  step, and the result is added onto the target before the HUD draws; every GL
  state touched is saved and restored. Subtle: threshold 0.55, strength 0.6,
  radius 1.5, 2 passes. Ludicrous: threshold 0.25, strength 5, radius 2, 4
  passes. Retained (room cache) draws are not mirrored, and a batch drawn
  untextured right after a shiny one would count as shiny (the bound texture
  is the test); neither occurs in the four guns as far as the captures show.
  OpenGL only (the only backend); WebGL2 not tested.
- **Renderer hooks.** `port/fast3d/gfx_shiny.cpp` owns the tuning and tone
  curve; `gfx_shiny_weapons` (`gfx_api.h`, set by `video.c`) switches it.
  `gfx_pc.cpp`: the `0x5E` tag and its frame-start reset, the tuned
  ambient/diffuse, coordinate remap and scaled fog alpha in `gfx_sp_vertex`
  for texgen vertices, the draw-state log, the `shiny` texture-cache key field
  (`gfx_pc.h`; a variant id changes with texture-affecting settings), an upload
  wrapper that tone-curves every decoder's output for that key, `sharp` in the
  sampler latch, and the bloom span (open and close at the tag, a frame-start
  safety close, `bloom_mark` in `gfx_flush`). The backend gains three optional
  `GfxRenderingAPI` entries (`bloom_begin`, `bloom_mark`, `bloom_end`,
  `gfx_rendering_api.h`), implemented in `gfx_bloom.inl`, which
  `gfx_opengl.cpp` includes before its API table; its draw path calls
  `gl_bloom_mirror` after the stream draw. `gunfire.c` gains the two tag calls
  inside the existing `#ifndef TARGET_N64` blocks around the hand draw.
- **Prototype removed before shipping.** An F4 hotkey cycled nine presets
  (Original, Custom, Contrast, Punchy, Punchy + Lit, Punchy + Bloom, Ludicrous
  Bloom, Punchy + Motion, Logo Texture) with a HUD message; it was keyboard
  only, so it went with the presets. A `logo` knob put the intro Rare logo's
  reflection images on the guns; read as the renderer reads the intro's draw
  they decoded dark blue-grey (luma 4-20), byte-swapped green and orange, not
  the gold the intro shows, so it was dropped unverified. The game no longer
  writes a commented `shiny_weapons.ini` template on first run.

Measurements (ADS audit on Runway, 960x540, pixels that differ from Off;
luminance 0-255): Off, deviation 24-36. The shipped look changes 4,192-5,213
Golden Gun/Gold PP7 pixels with a deviation of 35-52, and none on the silver
guns. Stronger tuning ("Punchy": contrast 0.8, gain 0.8, ambient 90, diffuse
1.4, sharp) reached 39-56, with shadows at 7-26.

**The 192 ceiling is Rare's floor shading, not a port clamp.** Every
first-person weapon (PropType 4) draws with `G_RM_FOG_PRIM_A` in cycle 1
(`model.c` render modes), blending towards the fog colour register by its
alpha. `gunfire.c` fills that register from `tileColor`, which
`set_color_shading_from_tile` (`propobj.c`) derives from the floor tile under
the player: alpha = (255 - tile luminance) x 0.75, RGB = the tile's tint with
its grey removed, eased each tick by `update_color_shading`. On Runway the
register is (0, 0, 0, 63), so the gun is mixed 25% towards black and peaks at
192 (189 for the CI8 guns); a blown-out test (ambient 255, diffuse 2, contrast
1, gain 6) still stopped at exactly 192. The RDP applies the same blend, so
this matches the console, and it darkens the hands too. `room` scales that
alpha on the reflective vertices only (`d->fog` for texgen vertices in the
span): with `room = 0` the blown-out test reaches 255; Punchy with `room =
0.4` gives a deviation of 47-67 with highlights at 188-230. Low values also
brighten the metal in dark rooms, where the game darkens it up to 75%.
Bloom over that: subtle changes about twice the gun's pixels and lifts the
99th percentile to 215-255; ludicrous changes 34,000-53,000 pixels and
saturates the silver guns into white glare (an earlier ludicrous setting,
threshold 0.3, strength 2.2, radius 2.5, 5 passes, was a faint haze).
`levels` changes little (the reflection images already span 0-241 and 0-255);
`sharp` changed no pixel with mipmaps off. The game builds the reflection
lookat from the camera's look direction (`bondview2.c` `guLookAtReflect`), so
turning should move the reflection; the audit never turns the camera.

**Candidate work.** Upstream's sphere mapping ignores the player's position, so
the reflection stays still while walking. Strategies for reflections that
follow the player (position sway, sky and floor-light tint, screen-space
reflections from the last frame, live environment capture, baked probes) are
recorded with their trade-offs in the
[shiny reflections candidates](../scripts/port/shiny_reflections_plan.md)
(2026-11-07). The position sway and the sky/floor-light tint were built and
play-tested on 2026-11-08; the owner rejected the sway as unrealistic at every
speed tried, and both were archived unmerged on the `archive/shiny-walk-sway`
branch (`d973a2c`). The scene reflection (candidate 3a) shipped instead, then
candidate 4, the level reflection above, after a feasibility spike and a
play-tested prototype (findings in the candidates plan).

**Sources:** [tag](../port/src/port_shiny.c) with its
[header](../port/include/port_shiny.h), [draw hook](../src/game/gunfire.c),
[tuning](../port/fast3d/gfx_shiny.cpp) and its [header](../port/fast3d/gfx_shiny.h),
[renderer](../port/fast3d/gfx_pc.cpp) and [API globals](../port/fast3d/gfx_api.h),
[cache key](../port/fast3d/gfx_pc.h), [bloom](../port/fast3d/gfx_bloom.inl),
[scene reflection](../port/fast3d/gfx_screen_env.inl), [glint pass](../port/fast3d/gfx_glint.inl),
[level cube](../port/fast3d/gfx_envcube.inl) with its [room cache
hook](../port/fast3d/gfx_roomcache.inl),
[capture mode](../port/src/roc_hooks.c) and [headless stub](../port/src/headless_stubs.c),
[backend](../port/fast3d/gfx_opengl.cpp), [backend API](../port/fast3d/gfx_rendering_api.h),
[sleeve bracket](../port/src/port_native_arms.c), [hand bracket](../src/game/model.c),
the [wardrobe test stub](../scripts/port/test_wardrobe.c),
[setting](../port/src/video.c), [options](../port/src/port_options.c),
[frontend row](../src/game/front.c), [watch row](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [ini reference](../tools/midas_ini_help.txt),
the [review gallery](../scripts/port/hand_gallery.md) (its pictures are made
locally since 2026-12-20, FORK-022) and the [build](../CMakeLists.txt).
**Checks:** The Windows build compiles and links with no new warnings. A local
capture script (not in the repository) ran the ADS audit (`GE_ADS_AUDIT=18`
to `21`, with transitions) for each gun in isolated folders and measured the
changed pixels; captures were reviewed side by side, and the shipped build
with no tuning file matches the play-tested look pixel for pixel. The owner
play-tested the prototype presets in the Windows build. `test_wardrobe.sh`,
`test_ads.sh`, `test_hud.sh` and `test_upstream_merge.sh` pass;
`settings_placement.py` and `bright-builds-check.ts all` pass; the hand
gallery regenerated with zero changed image cells and verifies (2026-11-07).
2026-11-08: scene reflection captured on Runway, Facility and Bunker (gold
guns' brightness within about 10% of before) and its flicker measured walking
through Facility (deterministic runs, frame-to-frame change of the reflection's
contribution). Gun Glint: classification logged per image; changed-pixel masks
for both PP7s on Dam and Facility and for the DD44, Klobb, KF7, RC-P90,
Shotgun and Sniper Rifle on Dam showed every changed pixel on gun metal; the
regenerated hand gallery changed 60 of 72 cells (PP7, AK47 aimed, Klobb), all
168,072 changed pixels previously grey or black, with identical counts across
all six wardrobes per gun and pose (so none on a sleeve) and no icon changes.
The Options folder's System sheet was captured with both rows and Gun Glint's
help line. The regressions above, settings placement and the standards check
pass again. Not run: the watch page captured (the level fly-in needs input),
the Linux and browser builds, every level, and a long play session.
Level reflection and glint fix (2026-11-08): cube atlases dumped and reviewed
on Facility and Dam; hip and ADS captures of the Golden Gun, Silver PP7 and
Cougar Magnum compared against the screen copy and the earlier colour mix; the
all-guns glint audit above; the owner play-tested the level reflection and
colour mix in the Windows build (the glint fix was not play-tested before
shipping). `test_wardrobe.sh`, `test_ads.sh`, `test_hud.sh`,
`test_upstream_merge.sh`, `settings_placement.py` and `bright-builds-check.ts
all` pass; the regenerated gallery changed only the ADS images of the PP7,
AK47 and Klobb (36 images), every changed pixel darker and the counts equal to
the earlier ADS glint (1,956, 6,432 and 3,286) in all six wardrobes, and it
verifies.
Linux build fix (2026-11-08): from `2516632` the Linux CI job failed compiling
`gfx_opengl.cpp`, because `gfx_screen_env.inl` included `<cmath>` partway
through the file. On Linux, `<string>` reaches `pthread.h`, which finds the
game's `src/sched.h` on the include path, then `ultra64.h` and `PR/gu.h`. Its
`sinf`/`sqrtf` declarations, without a linkage specification, then preceded the
C library's `extern "C"` ones, which C++ rejects. MinGW and Emscripten were
unaffected. `gfx_opengl.cpp` now includes `<cmath>` before `<string>` (the
order `gfx_pc.cpp` already uses), and the `.inl` relies on it. The CI Linux
build, in the `midas-linux-release` container with `linux_build.py`, compiles
and links again. The Windows build and an unchanged hand gallery confirm the
other compilers.
