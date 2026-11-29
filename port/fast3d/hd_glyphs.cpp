/* HD glyphs (FORK-100): the registry of fork-drawn 8x glyph masks. See
 * hd_glyphs.h. */
#include "hd_glyphs.h"

#include <cstddef>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace hd_glyphs {
namespace {

using enhanced_font_masks::kScale;
using enhanced_font_masks::Mask;

struct Entry {
    int width = 0, stride = 0, height = 0;
    Mask mask;
};

std::mutex g_lock;
std::unordered_map<const uint8_t *, Entry> g_glyphs;

}  // namespace

bool find(const uint8_t *addr, enhanced_fonts::Drawn &out) {
    std::lock_guard<std::mutex> guard(g_lock);
    auto it = g_glyphs.find(addr);
    if (it == g_glyphs.end()) return false;
    const Entry &e = it->second;
    out = enhanced_fonts::Drawn{&e.mask, e.width, e.stride, e.height};
    return true;
}

void clear() {
    std::lock_guard<std::mutex> guard(g_lock);
    g_glyphs.clear();
}

}  // namespace hd_glyphs

extern "C" void portHdGlyphRegister(const unsigned char *pixels, int width, int height, const unsigned char *hd) {
    using namespace hd_glyphs;
    if (pixels == nullptr || hd == nullptr || width <= 0 || height <= 0) return;
    Entry e;
    e.width = width;
    e.stride = (width + 7) & ~7;
    e.height = height;
    e.mask.width = e.stride * kScale;
    e.mask.height = height * kScale;
    e.mask.alpha.assign(hd, hd + size_t(e.mask.width) * e.mask.height);
    /* One past the rightmost inked column, as enhanced_font_masks::prepare
     * records it (draw_extent grows the quad only past the glyph's width). */
    for (int x = e.mask.width - 1; x >= 0 && e.mask.ink_width == 0; x--) {
        for (int y = 0; y < e.mask.height; y++) {
            if (e.mask.alpha[size_t(y) * e.mask.width + x] != 0) {
                e.mask.ink_width = x + 1;
                break;
            }
        }
    }
    std::lock_guard<std::mutex> guard(g_lock);
    g_glyphs[pixels] = std::move(e);
}
