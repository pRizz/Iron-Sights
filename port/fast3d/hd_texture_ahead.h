#ifndef MIDAS_HD_TEXTURE_AHEAD_H
#define MIDAS_HD_TEXTURE_AHEAD_H
/* PERF(FORK-130): HD images uploaded as a stage's load ends.
 *
 * A prefetched image was uploaded to GL in the frame that first drew it: 1 to
 * 13 ms of that frame for the pack's larger images, and its mip chain after
 * (scripts/port/late_loads.md, FORK-130's census section 6). The renderer now
 * uploads every image the prefetch has read, with its mips, in the stage's
 * first hidden frame, and the first draw adopts the finished texture.
 *
 * This is the list of those textures, by the prefetch's name for the image,
 * on the render thread only. It knows no GL: the renderer makes and deletes
 * the textures (hd_texture_import.inl).
 *
 * GE_HD_AHEAD=0 uploads at first draw as before. GE_HD_AHEAD=check reads
 * each adopted image again from the pack and counts those whose bytes are
 * not the ones uploaded ("hd: ahead:" lines). */
#include <cstdint>
#include <string>
#include <vector>

#include "hd_texture_pack.h"

namespace hd_textures {
namespace ahead {
enum { kOff, kOn, kCheck };
int mode();
/* GL bytes the list may hold (level 0 and its mips); the HD budget is 128 MB. */
constexpr uint64_t kBudget = 96u * 1024 * 1024;
uint64_t gl_bytes(unsigned width, unsigned height);
uint64_t bytes();
/* The renderer uploaded image under name as texture. */
void put(const std::string &name, const Image &image, uint32_t texture);
/* The texture for name when it suits a native tile of this size, handed over:
 * its id and the image's size. 0 when name is not listed; -1 when it is
 * listed and does not suit (it stays listed), as an image read then would
 * not. Under GE_HD_AHEAD=check the entry is read again and compared. */
int take(const std::string &name, const Entry &entry, unsigned tile_width, unsigned tile_height,
         uint32_t &texture, unsigned &width, unsigned &height);
/* A tile that needs the image cut down asked for a listed one: counted. */
void note_cut(const std::string &name);
bool listed(const std::string &name);
/* The HD budget is over by need bytes: listed textures, which no draw has
 * asked for, go before one that is drawn. The textures taken off the list,
 * for the renderer to delete, until need is met or the list is empty. An
 * image dropped and drawn later is read in the background, as one evicted. */
std::vector<uint32_t> drop(uint64_t need);
/* Every texture still listed, for the renderer to delete; the list is empty
 * after. Prints the stage's counts when any image was uploaded. */
std::vector<uint32_t> clear();
/* The load's line: how many images, how many bytes, how long. */
void report_load(int stage, unsigned images, unsigned long long microseconds);
}  // namespace ahead
}  // namespace hd_textures
#endif
