/* PERF(FORK-130): HD images uploaded as a stage's load ends: the list of the
 * textures made. See hd_texture_ahead.h. */
#include "hd_texture_ahead.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

namespace hd_textures {
namespace ahead {
namespace {
struct Made {
    uint32_t texture = 0;
    unsigned width = 0, height = 0;
    uint64_t digest = 0;
};
std::multimap<std::string, Made> g_made; /* an image the stage makes two textures of is here twice */
uint64_t g_bytes = 0;
unsigned g_uploaded = 0, g_adopted = 0, g_cut = 0, g_unsuited = 0, g_dropped = 0, g_checked = 0, g_differed = 0;

uint64_t digest_of(const Image &image) {
    uint64_t hash = 1469598103934665603ull;
    for (const unsigned char byte : image.rgba) hash = (hash ^ byte) * 1099511628211ull;
    return hash ^ (uint64_t(image.width) << 32) ^ image.height;
}

void report(const char *when) {
    if (!g_uploaded) return;
    std::fprintf(stderr, "hd: ahead: %s: %u uploaded with the load, %u adopted at first draw, %u asked for cut down, "
                 "%u unsuited, %u dropped for the budget, %zu never drawn", when, g_uploaded, g_adopted, g_cut,
                 g_unsuited, g_dropped, g_made.size());
    if (mode() == kCheck) std::fprintf(stderr, "; %u read again, %u differed", g_checked, g_differed);
    std::fprintf(stderr, "\n");
    std::fflush(stderr);
}
}  // namespace

int mode() {
    static int mode = -1;
    if (mode < 0) {
        const char *e = std::getenv("GE_HD_AHEAD");
        mode = !e ? kOn : !std::strcmp(e, "0") ? kOff : !std::strcmp(e, "check") ? kCheck : kOn;
    }
    return mode;
}

uint64_t gl_bytes(unsigned width, unsigned height) { return uint64_t(width) * height * 16 / 3 + 16; }
uint64_t bytes() { return g_bytes; }

void put(const std::string &name, const Image &image, uint32_t texture) {
    Made made;
    made.texture = texture;
    made.width = image.width;
    made.height = image.height;
    if (mode() == kCheck) made.digest = digest_of(image);
    g_made.emplace(name, made);
    g_bytes += gl_bytes(image.width, image.height);
    ++g_uploaded;
}

bool listed(const std::string &name) { return g_made.count(name) != 0; }

void note_cut(const std::string &name) {
    static std::string last;
    if (name != last) ++g_cut;
    last = name;
}

int take(const std::string &name, const Entry &entry, unsigned tile_width, unsigned tile_height,
         uint32_t &texture, unsigned &width, unsigned &height) {
    const auto it = g_made.find(name);
    if (it == g_made.end()) return 0;
    const Made made = it->second;
    /* As hd_textures.cpp's fits(): the tile's shape, at least its size. */
    if (uint64_t(made.width) * tile_height != uint64_t(made.height) * tile_width || made.width < tile_width) {
        ++g_unsuited;
        return -1;
    }
    if (mode() == kCheck) {
        Image again;
        ++g_checked;
        if (!Pack::read(entry, again) || again.width != made.width || again.height != made.height
            || digest_of(again) != made.digest) {
            ++g_differed;
        }
    }
    texture = made.texture;
    width = made.width;
    height = made.height;
    g_bytes -= gl_bytes(made.width, made.height);
    g_made.erase(it);
    if (++g_adopted % 25 == 0 && mode() == kCheck) report("so far");
    return 1;
}

std::vector<uint32_t> drop(uint64_t need) {
    std::vector<uint32_t> textures;
    uint64_t freed = 0;
    while (freed < need && !g_made.empty()) {
        const auto it = g_made.begin();
        const uint64_t size = gl_bytes(it->second.width, it->second.height);
        textures.push_back(it->second.texture);
        freed += size;
        g_bytes -= size;
        g_made.erase(it);
        ++g_dropped;
    }
    return textures;
}

std::vector<uint32_t> clear() {
    std::vector<uint32_t> textures;
    report("at the stage's end");
    for (const auto &item : g_made) textures.push_back(item.second.texture);
    g_made.clear();
    g_bytes = 0;
    g_uploaded = g_adopted = g_cut = g_unsuited = g_dropped = 0;
    return textures;
}

void report_load(int stage, unsigned images, unsigned long long microseconds) {
    std::fprintf(stderr, "hd: ahead: stage %d, %u images uploaded with the load (%llu MB of textures) in %llu ms\n",
                 stage, images, (unsigned long long) (g_bytes >> 20), microseconds / 1000);
    std::fflush(stderr);
}
}  // namespace ahead
}  // namespace hd_textures
