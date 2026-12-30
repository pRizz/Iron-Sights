# FORK-056 — Outlined text keeps clean outlines at high resolution

**Status:** Implemented in the Windows build (2026-11-07) after the owner
reported jagged gray outlines on HUD ammo digits such as 6 and 7. The owner
play-tested it and approved it the same day.

Outlined text is the white text with a gray ring around it: the ammo counters,
the bottom-left HUD messages and the countdown timers (`textRenderOutlined`).
Upstream draws the ring as eight copies of each glyph, one native pixel away
in each direction, under the glyph itself. At 320x240 that is the glyph grown
by a one-pixel square. Upscaled, the copies sit several screen pixels apart (4.5
at 1080p), so where a diagonal stroke ends, a copy's flat end shows as a step
in the ring. The 7's stem showed it most. The Original font's blur mostly hid
it, but the sharp Enhanced and Iron Sights fonts showed it clearly.

The PC build now draws the outline glyph once, tagged, and the renderer
repeats it around the square one native pixel out, with copies at most one
framebuffer pixel apart (40 at 1080p, 8 at native resolution, where they are
upstream's offsets). The ring is therefore the glyph grown by that square at
screen resolution: straight bands along diagonals and square corners as
before. Copies are offset from the clipped glyph quad, rather than each being
clipped again like upstream's. The half-size HUD halves the square with the
text. All font styles change. With Original, the ring is also a more even gray
band instead of the soft overlap of eight blurred copies. The N64 build keeps
upstream's loop. There is no setting, and input is unchanged.

Outlined strings also draw in two passes on PC (2026-11-09, after the owner
reported neighbouring HUD digits obscuring each other at three-digit ammo and
FPS counts). Upstream draws each glyph's ring and then its fill before moving
on, so with the tight inherited kerning (often under one native pixel of ink
gap) the next glyph's ring painted over the previous glyph's right edge, most
visibly the 1 in numbers such as 147, 157 and 11. The PC build now walks the
string once drawing every ring, then again drawing every fill over them, so no
fill is ever covered. Spacing, kerning, ring width, measurement and the final
pen position are unchanged. Adding a native pixel of spacing between outlined
glyphs separated the digits further in a test, but the owner chose to keep
upstream spacing.

**Upstream hooks:** `textRenderGlyphOutlined` in `textrelated.c` replaces its
eight-copy loop on PC with one quad between `PORT_TEXT_OUTLINE` tags (`G_NOOP`
`0x5D`), drawing only the ring or only the fill as `port_outline_pass` asks;
`textRenderOutlined` wraps its glyph loop in the ring and fill passes. In
`gfx_pc.cpp`, the display-list parser sets `s_GeTextOutline`,
frame start clears it, and `gfx_draw_rectangle` emits the ring of copies for
a tagged glyph.

**Sources:** [glyph outline](../src/game/textrelated.c), [renderer](../port/fast3d/gfx_pc.cpp).

**Checks:** the Windows build compiles and links. With all three font styles,
1920x1080 HUD audits (`audit_hud.ps1 -Resolution 1920x1080 -FontStyle ...`)
before and after the change show the step in the 7's outline is gone with
Enhanced and Iron Sights. Square digits such as 8 and 0 keep their outline
shape. A 3840x2160 request was clamped to a 1600x900 window on this display,
so 4K was not captured. `test_hud.sh`, `test_open_fonts.sh` and
`test_enhanced_fonts.sh` pass. The hand gallery regenerated with zero changed
image cells (source fingerprint only).
The two-pass refinement compiles in the Docker MinGW Windows build, and
`test_hud.sh`, `test_open_fonts.sh` and `test_enhanced_fonts.sh` pass. One
1920x1080 build rendered the same string (`11 17 71 77 147 474 800 ...`) one-
and two-pass with each font style through temporary, since-removed
environment switches. A per-pixel diff showed fills restored only where a
neighbour's ring had covered them: the 1's right edge in `147` with Original and
Enhanced, plus a speck at the 4/7 join. Iron Sights' wider gaps left it unchanged.
White pixel counts rose about 3% (Original) and under 1% (others). Captures of
ammo 800 and live FPS counts matched, and the owner play-tested and approved
it. Private captures were kept in ignored `build_win/digits-*` until the
2026-11-14 build-folder cleanup (FORK-001) removed them.

**The ring's cost (FORK-130, 2026-12-19).** The copies were 42 to 68% of
the triangles drawn in a frame of play (32 a glyph at 1280x960, 72 at
2160p), each through `gfx_sp_tri1` twice. `gfx_draw_rectangle` now sends
the first copy that way and writes the rest from its two triangles with
their positions put in: the same floats to the vertex buffer, so the
same picture (5,600,000 copies compared both ways, 0 different).
`GE_TEXT_RING=0` restores the path as it was and `GE_TEXT_RING=check`
compares the two; the figures are in
[FORK-130](FORK-130.md).

**On the `upstream-1.1.0` branch (FORK-148, UPS-005 Task 2, 2026-12-30):**
upstream's HD Font draws the outline of a letter from the player's own font
file as a picture of its own. `textRenderGlyphOutlined` draws that picture in
the pass that draws outlines, so it covers no letter before it, and leaves
the renderer's traced outline out for that letter. Every other letter's
outline is traced as before. Seen in Task 3 (2026-12-30): the ammo counter,
mission messages, control hints and player numbers, FORK-052.
