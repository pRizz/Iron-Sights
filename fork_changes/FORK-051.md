# FORK-051 — Iron Sights font: open-font MSDF text

**Status:** Implemented in the Windows and browser builds, but **hidden from
players since 2026-11-06**: the owner chose not to offer it for now because the
font still has deficiencies. The browser build was run at 1440p and 4K, and
the owner signed off on the play-test on 2026-11-06. Part of the open assets
plan (OPEN-4 and OPEN-5, Done; FORK-050). Since OPEN-5 (2026-11-06) the open
body font draws Zurich Bold text too.

**Hidden (2026-11-06).** Fonts offers only Original and Enhanced in the
Options folder and the watch (`port_options.c`). A saved `font_style=2`, or
the older `sharp_fonts=1`, loads as Original (`videoFontStyle` in `video.c`),
unless `GE_IRONSIGHTS_FONTS=1` allows it for development; the font, HUD,
sight and hit map capture scripts set it, so their Iron Sights switches keep
working (the Fonts row then shows the raw value `2`). The help line, ini
reference, README, release notes, notices and both plans say why. The
renderer, vendored fonts and tests are unchanged. Checks: the Windows build;
a 1600x900 System page with `font_style=2` reads Original, and with the
override draws the open fonts.

With **Iron Sights > System > Fonts** set to **Iron Sights**
(`[display] font_style=2`; Original by default) in the Options folder or the
watch, every Bank Gothic glyph (the HUD, watch, mission hints, timers, weapon strip,
titles) is drawn from the open title font and every Zurich Bold glyph
(briefings, folder menus, help lines) from the open body font
(pRizz/iron-sights-assets, MIT, vendored at v0.4.0), each as a multi-channel
signed distance field, sharp at any resolution. Fonts defaults to Original
(font styles plan decision 1). Open assets plan decision 4 foresaw Iron
Sights as the default once both fonts were play-tested; with both done, the
owner kept Original as the default (2026-11-06).

The game keeps its own text layout: advances, kerning, line spacing,
clipping, colours and outlines are unchanged. Each glyph's ROM texture is
replaced:

- **Embedding and decoding.** `port/fast3d/open_fonts_embed.cmake` turns the
  vendored `atlas.png` and `metrics.json` into a generated C file at
  configure time in plain CMake (re-run when they change). `open_fonts.cpp`
  decodes the PNG with vendored, unmodified puff 2.3 (zlib license, from
  zlib v1.3.1) plus PNG unfiltering (in `png_decode.cpp` since FONT-2,
  FORK-052), and parses the metrics with picojson.
- **Registry.** `textrelated.c`'s font loader registers each glyph's pixel
  pointer, width, height and baseline (a weak no-op covers builds without the
  renderer). Bank Gothic maps to the title font and Zurich Bold to the body
  font; each font's atlas loads from its own embedded files
  (`open_fonts_embed.cmake` embeds both), and each places from its own ROM
  `H`.
- **Placement.** Our capitals match the ROM `H` as it reads on screen: its
  ink edges are where its rows' peak intensity, interpolated between row
  centres, crosses a quarter of its peak (6.7 of its 8 rows). Our glyph sits
  on that ink's foot, with its ink centred in the ROM glyph's width; a glyph
  that would still be wider than that width plus 0.4 texel is squeezed
  horizontally to fit, so letters never overlap. The first build scaled to all
  8 rows; in play the letters came out too tall, too wide and overlapping, and
  the owner asked for them shorter and less wide (2026-11-05). Captures at
  720p measured the mission-hint line at 9 px for the ROM, 11 px for that
  build, 8 px when scaled to the rows' summed ink, and 9 px with the
  quarter-peak edges. Those hints are drawn in small capitals, so the 9 px
  match came partly from our small capitals being too short (76% of our
  capital against the ROM's 84%); title font v0.3.0, vendored at the owner's
  request after play-testing the draft, raises them to 85%, and
  the hint line's ink-mass height is then 9.3 and 8.2 px against the ROM's
  9.3 and 9.0 (v0.2.0: 8.6 and 7.6). Rows are then counted 2 px taller than
  the ROM's, because sharp edges cross the count's half-intensity threshold
  where the ROM's blurred ones do not.
- **Textures.** Importing a registered glyph uploads an RGBA field image
  resampled from the atlas over the union of the ROM glyph box and our padded
  glyph box, at the atlas's own density. A `msdf_glyph` cache-key flag keeps
  it apart from the ROM bitmap, and turning the setting on or off rebinds.
- **Quads.** `gfx_dp_texture_rectangle` grows the glyph's quad to that box
  (sides always; top and bottom only where a clipped list did not cut the
  glyph) with sub-pixel corners, maps its UVs onto the box, skips the
  half-texel glyph border, and draws without the tile UV clamp. Rotated text
  and copy-mode rects keep the ROM path.
- **Shader.** `SHADER_OPT_MSDF` (bit 31) samples the field directly (no
  3-point filter), takes the median of RGB and turns it into coverage over one
  screen pixel with `fwidth`; the combiner uses that as the glyph's intensity.

With Fonts on Original, rendering is unchanged. The setting began as a
Sharp Fonts toggle (`[display] sharp_fonts`); FONT-1 of the font styles plan
(FORK-052) replaced it with Fonts, and `sharp_fonts=1` still loads as Iron
Sights.

The C++ registry builds as its own CMake object library (`ge_open_fonts`)
with none of the game's include directories. Built with them, the first
pushed version failed the Linux CI build: under GCC 11, `<algorithm>` reaches
`<pthread.h>`, whose `<sched.h>` resolved to the game's `src/sched.h`, and the
game's declarations then clashed with the C library's. Windows (GCC 13 MinGW)
and the browser were unaffected. The CI Linux image reproduced the errors on
the old include path, and its `linux_build.py` build compiles and links with
the object library.

**Upstream hooks:** a fork block in `textrelated.c`'s font loader; in
`gfx_pc.cpp` the I8 import, cache key, 2D sampler choice, UV-clamp decision,
shader option, texture-rectangle path and frame-start rebind; the shader
generator in `gfx_opengl.cpp`; `gfx_cc.*` and `gfx_pc.h`.

**Sources:** [open fonts](../port/fast3d/open_fonts.cpp) and [header](../port/fast3d/open_fonts.h),
[embedding](../port/fast3d/open_fonts_embed.cmake),
[puff](../port/fast3d/third_party/puff/README.md),
[renderer](../port/fast3d/gfx_pc.cpp), [shader](../port/fast3d/gfx_opengl.cpp),
[shader options](../port/fast3d/gfx_cc.h), [cache key](../port/fast3d/gfx_pc.h),
[font registry hook](../src/game/textrelated.c), [weak fallback](../port/src/libultra_shim.c),
[setting](../port/src/video.c), [options](../port/src/port_options.c),
[frontend row](../src/game/front.c), [watch row](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [ini reference](../tools/midas_ini_help.txt),
[build](../CMakeLists.txt), [notices](../tools/THIRD_PARTY_NOTICES.txt),
[tests](../scripts/port/test_open_fonts.sh), [fit
check](../scripts/port/check_open_fonts.py), [README](../README.md), and
`-SharpFonts` switches (now `font_style=2`) on the [HUD](../scripts/port/audit_hud.ps1),
[sight/watch](../scripts/port/audit_sights.ps1) and [text](../scripts/port/audit_fonts.ps1) audits.
**Checks:** the Windows build compiles and links; the browser video build
(`web_build.py video`) compiles and links and its wasm audit passes, but was
not run. `test_open_fonts.sh` (added to the release workflow) decodes the
vendored atlas, registers a ROM-like font and checks a glyph's box, field
inside its stem, outside its corner and on the ROM baseline. `test_hud.sh`,
`test_hitmap.sh`, the open-asset verification, settings placement and the
standards check pass; the regenerated gallery has zero changed image cells.
With the setting off (now Original), 1280x960 video-menu captures are
pixel-identical to the build before this change, with point-sampled and
smoothed glyphs. With it on,
1280x720 HUD captures show the outlined timer and ammo digits, the mission
hints and the weapon strip crisp where the ROM font is blurry, at the ROM's
capital height with no overlapping letters, and a 1600x900 watch page shows
every Bank Gothic row replaced with capitals and small capitals in their ROM
places. The 1440p, 4K, debrief and browser captures followed (below); a
glyph cut by a clipped scrolling list is still not captured.

**Body font (OPEN-5, 2026-11-06).** `open_fonts.cpp` keeps one atlas per
ROM font and registers Zurich Bold as well as Bank Gothic; the placement is
unchanged. `test_open_fonts.cpp` registers a ROM-like Zurich Bold and checks a
body glyph's field image. `update_open_assets.py` vendors both fonts from
v0.4.0 and `test_open_assets.py` checks each. The new local
`scripts/port/check_open_fonts.py` fits an open font into the game font's
glyph widths as the renderer does and lists any glyph squeezed below a
threshold (it reads the extracted font sources and prints numbers only);
`compare_open_font.py` now also reads Zurich Bold, whose kerning table is
declared with an explicit size. The first in-game draft showed specks and
nicks: the assets' MSDF generator now stores the true distance more than
1.5 px from an edge (a false near-edge median in, for example, the foot of
the n's counter showed as a dot in small text, where the shader spreads
coverage over few pixels), the body atlas uses 96 px/em, curves are
simplified more finely, and several glyphs were redrawn. Checks:
`test_open_fonts.sh` (Docker), `test_open_assets.py`, the Windows build, the
standards and settings placement checks, the regenerated gallery (zero
changed image cells; it renders the Original fonts), the fit check (no glyph
squeezed) and 1600x900 captures of the Video, Iron
Sights, Files and mission pages in both styles, with no stray specks found by
a scan of the Video page. The owner reviewed the result in play and approved
the release. Not run: the browser build with the body font, and native
captures above 1600x900.

**Captures (2026-11-06).** The browser build drew the Iron Sights font at run
time at a true 2560x1440 and 3840x2160 (headless browser canvas). Native
Windows captures on this machine stop at 1600x900, since SDL shrinks larger
windows to fit the 1920x1080 desktop; at that size the HUD, Credits,
Difficulty, the scrolled watch Video page, the watch inventory list and the
debrief render cleanly in both fonts. A glyph actually cut by a clipped list
(a watch inventory item's scrolling description) was not captured; it was
part of the owner's play-test, which passed.

Since upstream 1.1.0 (FORK-148, UPS-002 Task 9) the build takes this
entry's `puff.c` again and leaves upstream 1.1.0's `port/src/port_puff.c` out
of a video build. Upstream's is the extractor's copy, with the lengths by
value and a fifth argument for the output length, and has no caller in
upstream's 1.1.0; two functions named `puff` cannot be linked, and with only
upstream's built `png_decode.cpp`, `hd_texture_pack.cpp` and
`port_update_archive.c` passed it four arguments, so the ROM setup window
crashed reading its font atlas (`rom_setup_audit.py` found it). A later
upstream caller of its `puff` must be given a name of its own first. The text
above describes the game before it.
