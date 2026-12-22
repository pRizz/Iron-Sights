/* RetroAchievements badges: a PNG as the game's texels (port_ra_badges.h,
 * FORK-136, RA-004). The decoder is the fonts' and the HD textures' own
 * (port/fast3d/png_decode.h), asked for the wider set of PNG forms, since a
 * badge is a picture this build did not make. Built without the game's
 * headers, as that decoder is. */
#include <cstddef>
#include <cstdint>
#include <vector>

#include "png_decode.h"
#include "port_ra_badges.h"

extern "C" int portRaBadgePng(const unsigned char *png, size_t size, unsigned short *texels) {
    std::vector<uint8_t> pixels;
    int width = 0, height = 0;

    /* A badge is a small picture. One whose header claims more than 1024 a
     * side is refused before the decoder makes room for it: the header is
     * a PNG's first chunk, its width and height at bytes 16 and 20. */
    if (png == nullptr || size < 24 || png[16] != 0 || png[17] != 0 || png[18] > 4 || png[20] != 0 || png[21] != 0 ||
        png[22] > 4) {
        return 0;
    }
    if (!png_decode::rgba_any(png, size, pixels, width, height) || width <= 0 || height <= 0 || width > 1024 ||
        height > 1024) {
        return 0;
    }
    portRaBadgeTexels(pixels.data(), width, height, texels);
    return 1;
}
