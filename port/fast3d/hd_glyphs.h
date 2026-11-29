#ifndef PORT_HD_GLYPHS_H
#define PORT_HD_GLYPHS_H
/* HD glyphs (FORK-100): 8x masks the fork draws for characters no font has,
 * drawn in place of their ROM-sized bitmaps when Fonts is Enhanced or Iron
 * Sights, so they are as smooth as the glyphs beside them. Today the one is
 * the HUD font's infinity sign (port_text_extra.h), whose mask
 * scripts/port/make_infinity_glyph.py draws from scratch. The renderer draws
 * a mask through the Enhanced masks' path (enhanced_fonts::Drawn): the same
 * upload, quad growth and half-texel border. A glyph is found by the address
 * of its ROM-sized pixels, which textRenderGlyph loads. */
#include <cstdint>

#include "enhanced_fonts.h"

namespace hd_glyphs {

/* The registered glyph whose ROM-sized pixels start at addr. */
bool find(const uint8_t *addr, enhanced_fonts::Drawn &out);
/* Forget every registered glyph; for tests. */
void clear();

}  // namespace hd_glyphs

extern "C" {
/* port_text_extra.c, while the fonts load: the glyph whose ROM-sized I8
 * bitmap is `pixels` (`width` by `height` texels, rows padded to a multiple
 * of 8) has the 8x mask `hd` over that padded bitmap. The mask is copied. */
void portHdGlyphRegister(const unsigned char *pixels, int width, int height, const unsigned char *hd);
}
#endif
