/* Extra text characters (FORK-100): two bytes the ROM fonts have no glyph
 * for, which the text renderer (src/game/textrelated.c) draws through these
 * hooks instead of as a space.
 *
 * - PORT_TEXT_INFINITY (0x7F, DEL, which no game string uses) draws an
 *   infinity sign in the HUD font (Bank Gothic): the Infinite Ammo cheat's
 *   reserve. Its bitmap is drawn from scratch by
 *   scripts/port/make_infinity_glyph.py at the font's small-capital size, and
 *   it kerns like the digits. The Original fonts draw that bitmap; under the
 *   Enhanced and Iron Sights styles the renderer draws the generator's 8x
 *   mask of the same sign instead (port/fast3d/hd_glyphs.h), since those
 *   styles' registries hold only 0x21..0x7E. In the body font (Zurich Bold)
 *   it stays a space.
 * - PORT_TEXT_THIN_SPACE (0x1F) is a gap of PORT_TEXT_THIN_SPACE_WIDTH
 *   texels in any font: the digit-group separator of regions that group with
 *   a space (French 20 000), where the game's 5-texel space would split the
 *   number in two.
 *
 * The N64 build has neither. */
#ifndef PORT_TEXT_EXTRA_H
#define PORT_TEXT_EXTRA_H

#include <ultra64.h>
#include <bondtypes.h>

#define PORT_TEXT_INFINITY 0x7F
#define PORT_TEXT_THIN_SPACE 0x1F
#define PORT_TEXT_THIN_SPACE_WIDTH 2
/* What the next glyph kerns against after an infinity sign: a digit's class. */
#define PORT_TEXT_INFINITY_KERNS_AS '0'

/* The glyph textRender draws for byte `ch` in the font whose glyph table is
 * `chars`, when the ROM font has none and this file does: the infinity sign
 * in the HUD font. NULL otherwise. */
struct fontchar *portTextExtraGlyph(const struct fontchar *chars, s32 ch);
/* textrelated.c load_font_tables: hands the infinity sign's 8x mask to the
 * renderer (port/fast3d/hd_glyphs.h), which draws it in place of the bitmap
 * when Fonts is Enhanced or Iron Sights. */
void portTextExtraLoad(void);

#endif
