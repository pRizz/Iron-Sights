#ifndef MIDAS_HD_TEXTURE_PREFETCH_H
#define MIDAS_HD_TEXTURE_PREFETCH_H
/* HD texture prefetch (FORK-053, scripts/port/late_loads.md): while a stage
 * loads, the download's images for that stage are read on worker threads, so
 * a texture first seen in play (Runway's shutter opening) only needs its GL
 * upload. The stage's images are its mission folder's in the scope (Surface
 * II and Bunker II share Surface's and Bunker's) plus the in-game effects,
 * plus the other folders' textures the stage was seen to draw
 * (texture_packs/hd_stage_prefetch.json, written by late_load_audit.py
 * --learn-prefetch); the title gets the gunbarrel. Custom packs keep their
 * own background reads. */
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "hd_texture_pack.h"

namespace hd_textures {
namespace prefetch {
/* The scope groups a stage (a LEVELID) draws from, the effects included. */
std::vector<uint8_t> groups_for_stage(int stage);
/* Render thread, after every (re)index, with nothing when the pack is off:
 * the download's entries by native key, and the index's generation. */
void index_ready(std::map<Key, Entry> downloads, uint32_t generation);
/* Game thread, as a stage starts loading: read its images, drop others. */
void request_stage(int stage);
/* Game thread, at the end of the stage load: wait until every requested
 * image is read; false if timeout_ms passed first. */
bool wait(unsigned timeout_ms);
/* The stage last requested (GE_HD_USED's records), and whether an entry is
 * in that stage's own groups rather than another folder's. */
int stage();
bool own(int stage, const Entry &entry);
enum class State { none, ready, pending };
/* Render thread: the entry's image, moved into image when ready (once). */
State find(const Entry &entry, Image &image);
/* PERF(FORK-130): the install's own list. A download image a stage reads in
 * play is written to path as "<stage> TTTTTTTT#F#S#PPPPPPPP", and that
 * stage's next load reads it with the rest, as Data/shaders.txt does for
 * shaders. Two kinds are read in play: an image the stage's groups and the
 * shipped list do not name (a guard's or a prop's from another mission's
 * folder), and a second texture of an image the load did read (the renderer
 * keeps one for each place and tile setup a native texture is loaded with,
 * and the first took the image). A line asks for one texture: a key on the
 * shipped list, or written before, is written again for a second. The line
 * is written by a worker thread, never the render thread. learned_path:
 * where the list is kept, read at the next stage request; empty for none.
 * GE_HD_LEARN=0 neither reads nor writes it, and GE_HD_LEARN=<file> keeps it
 * there. */
void learned_path(const std::string &path);
/* Render thread: the image for key was read in play, whole, and was neither
 * waiting nor being read. True when a line was written: once for a key in a
 * visit to a stage, at most 4 of a key, and only while trusted. */
bool learn(const Key &key);
/* Render thread: whether every HD texture the stage was given at its load is
 * still held. Once one has been lost (the HD budget, the cache's cap, a
 * cleared cache) a texture that asks again is not one the load missed, and
 * nothing more is learned until the next load. */
void trust(bool whole);
/* "<stage> <key>" lines as text, and one line as its stage and key. */
std::string learned_line(int stage, const Key &key);
bool parse_learned_line(const std::string &line, int &stage, Key &key);
/* PERF(FORK-130), hd_texture_ahead.h: the name of an entry's image, one for
 * each image file and cut of it, whichever native keys share it. */
std::string name_of(const Entry &entry);
/* Render thread, as a stage's load ends: one read image, handed over with
 * its name; false when none is left. copies: how many textures the stage is
 * known to make of it (one, and one more for each line of the install's
 * list after the one that made it wanted), at least 1 and at most 4: that
 * many are made, where the second used to read the image again in play.
 * find() hands the image over that many times. */
bool take_ready(std::string &name, Image &image, unsigned &copies);
}  // namespace prefetch
}  // namespace hd_textures
#endif
