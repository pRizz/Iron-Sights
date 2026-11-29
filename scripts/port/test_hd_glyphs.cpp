/* ROM-free test of the fork-drawn HD glyphs (FORK-100, port/fast3d/hd_glyphs.h),
 * built by scripts/port/test_enhanced_fonts.sh: a glyph registered by its
 * ROM-sized pixels is found by that address with its 8x mask, sized over the
 * padded bitmap, and the Enhanced quad growth (draw_extent) leaves a mask
 * whose ink stays inside the glyph's width alone. */
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "hd_glyphs.h"

#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "test_hd_glyphs: %s:%d: %s\n", __FILE__, __LINE__, #cond); std::exit(1); } } while (0)

int main() {
    using enhanced_font_masks::kScale;
    /* The infinity sign's shape: 13 by 5 texels, rows padded to 16. */
    static unsigned char rom[16 * 5];
    std::vector<unsigned char> hd(16 * kScale * 5 * kScale, 0);
    for (int y = 0; y < 5 * kScale; y++) {
        for (int x = 4; x < 100; x++) hd[size_t(y) * 16 * kScale + x] = 210; /* ink to column 99 */
    }
    enhanced_fonts::Drawn glyph{};

    CHECK(!hd_glyphs::find(rom, glyph));
    portHdGlyphRegister(rom, 13, 5, hd.data());
    CHECK(hd_glyphs::find(rom, glyph));
    CHECK(glyph.width == 13 && glyph.stride == 16 && glyph.height == 5);
    CHECK(glyph.mask->width == 128 && glyph.mask->height == 40);
    CHECK(glyph.mask->ink_width == 100);
    CHECK(glyph.mask->alpha[3] == 0 && glyph.mask->alpha[4] == 210);
    CHECK(!hd_glyphs::find(rom + 1, glyph));

    /* Ink inside the glyph's 13 texels (104 mask texels): the quad keeps the
     * ROM glyph's extent, so the pen and layout stay the game's. */
    CHECK(hd_glyphs::find(rom, glyph));
    CHECK(enhanced_fonts::draw_extent(glyph, 13 * 4, 4096, 0) == 13 * 4);

    /* Null or empty input registers nothing; clear() forgets the glyphs. */
    static unsigned char other[8];
    portHdGlyphRegister(other, 0, 5, hd.data());
    portHdGlyphRegister(other, 3, 5, nullptr);
    CHECK(!hd_glyphs::find(other, glyph));
    hd_glyphs::clear();
    CHECK(!hd_glyphs::find(rom, glyph));
    std::printf("test_hd_glyphs: registry and mask sizes checked\n");
    return 0;
}
