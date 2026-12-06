# FORK-011 — Weapon icon mode and model-image generation

**Status:** Implemented.

Added **Gameplay > Iron Sights > HUD Additions > Weapon Strip Style: Text /
Icons** (`weapon_hud_icons`; Icons by default since 2026-11-07, FORK-019),
with Text as the default. Icon mode now uses 35 full-color, transparent
512 x 160 renders of actual weapon models, retaining original materials and
separate silenced/gold/silver appearances. Unarmed uses the hand/forearm
model: six extra wardrobe variants match the
current mission cuff, resolving Folder's Bond and changing immediately with
player/stage changes or restores. While Bond owns the sniper rifle, the unarmed
card shows the rifle butt image instead (slot 39, FORK-009). The native cache has
40 indexed slots, including the tank and the rifle butt (FORK-009/FORK-019);
runtime preparation supersedes the older embedded/bootstrap packs (FORK-019).
These images replace the initial hand-drawn vector silhouettes. Cached textures
and a subtle edge keep the icons readable without extra model rendering in
normal gameplay; the selection highlight and strip scrolling remain intact.
The selected icon also shows its weapon name centered underneath, with a
shadow for contrast and viewport-edge clamping. That shadow now shifts one
framebuffer pixel right/down after projection, aspect and HUD scaling, replacing
the original one-HUD-unit offset that expanded several pixels on large displays.
Shadow/foreground share the same centered/clamped layout. The scoped font-only
`G_NOOP` tag is decoded by the PC/WebGL renderer, reset before foreground text
and at frame start, and does not shift other glyph runs or non-font rectangles.
Browser CSS scaling still scales the complete framebuffer. The caption stays opaque for
three seconds after selection, then fades to zero over one second; the icon
strip retains its separate idle opacity, 10% since 2026-11-14 (20% before; the
owner wanted the idle list quieter). Icon mode reserves a small label
row above the ammo counters, including after the name disappears, and pickup
messages account for that row. In split-screen the row is above the cards
since 2026-12-05 (FORK-009). Text fallback builds keep the text-only layout.
HUD timing tests cover complete caption disappearance and restoration on
weapon changes at 30/60/120/240 Hz. Solo wide/4:3 and four-player captures
checked placement, idle disappearance and selection refresh; Windows/Linux
builds and ADS/settings regression tests passed. The tighter shadow's shared
[offset encoding/projection helper](../port/fast3d/hud_text_offset.h),
[HUD emission](../port/src/port_hud.c) and small
[renderer hook](../port/fast3d/gfx_pc.cpp) keep layout/font sizing intact. HUD
regressions check signed tag/reset decoding and a one-framebuffer-pixel shift
across 320–3840 output extents, including zero-size handling. Native Windows/
optimized Wasm builds, HUD/ADS checks, TypeScript, 146 browser unit tests and site
allowlist/logo checks pass. A matched 1600x900 before/after crop and verified
1920x1080/3840x2160 drawable captures show the tighter shadow. The isolated
capture resizes the actual SDL game window after its display-size clamp, with
BMP dimensions verified. Edge's actual-ROM caption check uses a validated local
icon cache; no cache/ROM/captures enter Git. Both gallery passes reproduce all
72 views and 35 icons unchanged; integrity/eight workflow tests pass. Evidence
is private under `build/text-shadow`, with publication tracked in WEB-010.

The generation script runs an isolated exporter with fixed camera, part poses
and metallic reflection vectors. Repeated black/white captures must match
exactly before transparency recovery, downsampling, preview/manifest generation
and bounded RGBA packet packing. Exporter slots 32..37 explicitly render each
wardrobe without changing the mission's actual outfit; the native arm treatment
is shared with gameplay. The Python exporter's PNGs, preview/manifest and legacy
packet/header outputs remain developer inspection tools. Player builds now use
native runtime preparation and a per-user cache rather than embedding the pack;
no generation/rebuild cycle is needed. Native preparation shares the exporter
poses and uses premultiplied area downsampling instead of Python's Lanczos.
Icon mode falls back to names when its native cache is unavailable.
ROM-derived output packs remain ignored. FORK-022 later adds a narrow exception
for final rendered review PNGs, not caches or extracted assets.

**Icon antialiasing (2026-11-07).** The strip draws each 512x160 icon about
3.4 times smaller at 1080p (151 x 44 px; a pair's icons about 110 x 35 px).
Plain bilinear sampling without mips read only 4 of the ~11 texels under each
pixel, so edges stair-stepped and thin parts (Klobb stock, KF7 magazine) broke
up. The sampler latch now treats a native HUD image (`tex_flags & 0x80000000`,
used only by these icons) like an Enhanced glyph under Text Antialiasing:
`ge_mip_active` 3 generates the GL mip chain and minifies with
`GL_LINEAR_MIPMAP_LINEAR`, with a `GL_TEXTURE_LOD_BIAS` of -0.5 so the chosen
level is half a step sharper than plain trilinear (desktop GL only; GLES has no
bias, and icons are prepared only on Windows today). The bias is tracked per
texture object and written back to 0 when a recycled name serves another
texture; deleting a texture clears its record, since a new object under that
name starts at GL's default bias (the first version kept the record, so a
later icon reusing the name could draw unbiased). The mip chain lives only in
GPU memory: `glGenerateMipmap` builds it on first antialiased use and again
after a new upload; the cache file holds only the full-size images. When the
cache loads, transparent texels take their nearest visible
neighbours' colour for 32 rings (`bleedEdges`), so filtering and mip averaging no
longer pull black into silver and gold edges; alpha, visible texels and the cache
file format are unchanged, so no regeneration is needed. Always on, with no
setting. The level was chosen by the user from review sheets of five draw-side
levels (none, mip bias -1, -0.5, full trilinear, exact area average) at 1080p,
paired-icon and 1440p sizes. Capture settings were compared too: 2048 and 4096 px
captures with no, 4x and 8x MSAA changed the stored icons' edges by about 2/255
on average, and the old HUD draw discarded most of even that (56-60% of edge
pixels partial in every variant, against ~100% with mips), so capture settings
stay as they were. Review sheets and captures are ROM-derived and stayed local
(`build_win/icon-aa`, removed in the 2026-11-14 build-folder cleanup, FORK-001).

**Sources:** [generator](../scripts/port/generate_weapon_icons.py),
[export harness](../port/src/port_weapon_export.c), [model drawing](../src/game/gunfire.c),
[capture backend](../port/fast3d/gfx_sdl2.cpp), [image renderer](../port/fast3d/gfx_pc.cpp),
[icon sampler](../port/fast3d/gfx_opengl.cpp), [icon cache](../port/fast3d/weapon_cache.cpp),
[packet decoder](../port/include/port_icon_decode.h),
[embedded pack](../port/src/port_weapon_images.c), [build wiring](../CMakeLists.txt).
**Regeneration guide:** [weapon_icons.md](../scripts/port/weapon_icons.md).
**Checks:** [generator tests](../scripts/port/test_weapon_icons.py), HUD pack decoding
and coverage tests, solo/split-screen captures, Windows/Linux builds. Two full
generation runs of the earlier 29-image pack matched all 33 output files
byte-for-byte on the tested machine;
cross-GPU byte identity is not assumed. Icon antialiasing: Windows build; matched
1920x1080 in-game strip captures before and after (HUD audit with icons) show
smooth edges and no dark fringe; HUD, ADS, wardrobe, Enhanced font and
generator tests pass. Not checked: split-screen sizes in-game, and Linux.
