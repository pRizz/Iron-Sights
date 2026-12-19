/* ROM-free test of the list of HD textures uploaded with a stage's load
 * (FORK-130, port/fast3d/hd_texture_ahead.cpp). Run by test_hd_textures.sh. */
#include <cstdio>
#include <cstdlib>

#include "hd_texture_ahead.h"

namespace {
int g_failed = 0;

void expect(bool ok, const char *what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        g_failed++;
    }
}

hd_textures::Image image_of(unsigned width, unsigned height) {
    hd_textures::Image image;
    image.width = width;
    image.height = height;
    image.rgba.assign(size_t(width) * height * 4, 0x7f);
    return image;
}
}  // namespace

int main() {
    using namespace hd_textures;
    const Entry entry;
    uint32_t texture = 0;
    unsigned width = 0, height = 0;

    expect(ahead::bytes() == 0, "an empty list holds no bytes");
    expect(ahead::take("wall", entry, 32, 32, texture, width, height) == 0, "an unlisted name is not found");

    ahead::put("wall", image_of(256, 256), 11);
    ahead::put("sign", image_of(512, 256), 12);
    ahead::put("door", image_of(128, 256), 13);
    const uint64_t all = ahead::gl_bytes(256, 256) + ahead::gl_bytes(512, 256) + ahead::gl_bytes(128, 256);
    expect(ahead::bytes() == all, "the list counts each texture with its mips");
    expect(ahead::gl_bytes(256, 256) > 256u * 256 * 4, "a texture's bytes include its mip levels");
    expect(ahead::listed("sign") && !ahead::listed("roof"), "listed says what was put");

    /* A tile of another shape, or larger than the image, is not given it. */
    expect(ahead::take("wall", entry, 64, 32, texture, width, height) == -1, "another shape does not suit");
    expect(ahead::take("door", entry, 256, 512, texture, width, height) == -1, "a smaller image does not suit");
    expect(ahead::listed("wall") && ahead::listed("door"), "an unsuited texture stays listed");
    expect(ahead::bytes() == all, "an unsuited texture stays counted");

    /* The tile's shape, at least its size: handed over once. */
    expect(ahead::take("sign", entry, 64, 32, texture, width, height) == 1, "the tile's shape suits");
    expect(texture == 12 && width == 512 && height == 256, "the texture and the image's size come back");
    expect(!ahead::listed("sign"), "an adopted texture leaves the list");
    expect(ahead::bytes() == all - ahead::gl_bytes(512, 256), "an adopted texture leaves the count");
    expect(ahead::take("sign", entry, 64, 32, texture, width, height) == 0, "it is handed over once");

    /* Over the budget: listed textures go, until enough bytes are freed. */
    ahead::put("lamp", image_of(64, 64), 14);
    ahead::put("rail", image_of(64, 64), 15);
    const uint64_t waiting = ahead::bytes();
    expect(ahead::drop(0).empty() && ahead::bytes() == waiting, "nothing is dropped when nothing is needed");
    const std::vector<uint32_t> dropped = ahead::drop(1);
    expect(dropped.size() == 1 && dropped[0] == 13, "one texture is enough for one byte");
    expect(!ahead::listed("door") && ahead::bytes() == waiting - ahead::gl_bytes(128, 256),
           "a dropped texture leaves the list and the count");
    expect(ahead::take("door", entry, 64, 128, texture, width, height) == 0, "a dropped texture is not found");

    /* The stage's end: what was never drawn goes back to the renderer. */
    const std::vector<uint32_t> left = ahead::clear();
    expect(left.size() == 3 && left[0] + left[1] + left[2] == 14 + 15 + 11, "clear returns the textures never adopted");
    expect(ahead::bytes() == 0 && !ahead::listed("wall"), "the list is empty after clear");
    expect(ahead::clear().empty(), "a second clear returns nothing");

    /* Asked for more than there is: the list empties. */
    ahead::put("wall", image_of(256, 256), 11);
    ahead::put("sign", image_of(512, 256), 12);
    expect(ahead::drop(~uint64_t(0)).size() == 2 && ahead::bytes() == 0, "drop can empty the list");
    expect(ahead::clear().empty(), "nothing is left for the stage's end");

    if (g_failed) return 1;
    std::printf("hd ahead: the list of textures uploaded with the load passes\n");
    return 0;
}
