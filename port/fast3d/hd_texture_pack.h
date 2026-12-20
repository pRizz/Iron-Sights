#ifndef MIDAS_HD_TEXTURE_PACK_H
#define MIDAS_HD_TEXTURE_PACK_H
/* Player-installed HD texture packs (FORK-053): an index of a pack exactly as
 * its makers publish it - a GLideN64 PNG pack's ZIP, or that ZIP extracted -
 * limited to a scope of textures, with each image read when first needed.
 * Iron Sights never ships, converts or downloads a pack. */
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "hd_texture_format.h"

namespace hd_textures {
struct Image {
    unsigned width = 0, height = 0;
    std::vector<uint8_t> rgba;
};

/* A native texture drawn with a pack image GLideN64 hashed past its end
 * (into the next pool record): the image's top keep_rows of of_rows, or, for
 * masked, an image covering the tile's whole wrap mask rather than its data. */
struct Remap {
    Key native;
    unsigned keep_rows = 0, of_rows = 0;
    bool masked = false;
    uint8_t group = 0;  /* from the remap's "source" path, for an image the scope's sources do not list */
};

/* Which pack textures may replace native ones, and the native palette
 * identities that stand for a pack key (reviewed aliases: native palettes
 * fingerprint differently from GLideN64's). */
/* Where a scope texture is drawn (Entry::group, hd_texture_prefetch.h): a
 * mission folder's number (1-20), the effects of every level, or the title. */
constexpr uint8_t kGroupEffects = 100, kGroupTitle = 101;
/* The group of a scope source path: "Mission NN" in it, UI/Gunbarrel, else effects. */
uint8_t group_of_path(const std::string &path);

struct Scope {
    std::set<Key> keys;                    /* pack keys; palette 0 = any palette */
    std::map<Key, uint8_t> groups;         /* pack key -> its group, from the sources */
    std::multimap<Key, uint32_t> aliases;  /* pack key -> native palette */
    std::multimap<Key, Remap> remaps;      /* pack key -> native texture (its pack key joins keys) */
    bool all = false;                      /* every key (a custom pack), not just keys */
};

/* A Rice file name in any folder ("GOLDENEYE#tttttttt#f#s_all.png", or with
 * "#pppppppp" or "#$" before "_ciByRGBA.png") as a key; "$" gives palette 0. */
bool parse_name(const std::string &name, Key &key);

/* src resized to width x height with a tent filter (as wide as the
 * reduction, at least one source texel) in premultiplied alpha, so edges do
 * not darken: the HD ammo icons' art has other proportions than the icons. */
Image resample(const Image &src, unsigned width, unsigned height);

/* The scope from the inventory (texture lists) and alias JSON documents
 * (each with "aliases", "remaps" or both). */
bool parse_scope(const std::vector<std::string> &sources, const std::vector<std::string> &aliases, Scope &scope);

struct Entry {
    std::filesystem::path file;  /* the ZIP, or the PNG itself */
    bool zipped = false;
    uint64_t header = 0;         /* the ZIP entry's local header */
    uint32_t method = 0, packed = 0, size = 0;
    bool custom = false;         /* from a custom pack, not the download */
    unsigned keep_rows = 0, of_rows = 0;  /* read() keeps the top keep_rows/of_rows */
    bool masked = false;         /* covers the tile's wrap mask (Remap) */
    uint8_t group = 0;           /* its scope group; 0 for none (a custom pack's own keys) */
};

class Pack {
public:
    /* Index every ZIP and PNG under root; returns the keys found. Files that
     * curated() accepts (the downloaded GoldenEye 007 HD pack) are limited to
     * scope's keys; any other file is a custom pack, read for every key it
     * names, and wins over the curated pack. Both get scope's aliases. */
    size_t index(const std::filesystem::path &root, const Scope &scope,
                 const std::function<bool(const std::filesystem::path &)> &curated);
    /* Keys the last index took from custom packs. */
    size_t custom() const { return custom_; }
    void clear() { entries_.clear(); }
    size_t size() const { return entries_.size(); }
    /* Every entry the download gave, by native key: what a prefetch may read. */
    std::map<Key, Entry> downloads() const;
    /* The entry for a native key: exact, then any palette. */
    const Entry *find(const Key &key) const;
    /* The entry for a native tile whose identify() key is key, then for the
     * tile in natural row order, which replaces key on a hit. GE swaps odd
     * rows only for textures it builds a set number of images for (image.c
     * texSwapAltRowBytes); GLideN64 hashed the others unswapped. */
    const Entry *find(const Tile &tile, Key &key) const;
    /* The entry's image as RGBA; false for anything unreadable. */
    static bool read(const Entry &entry, Image &image);

private:
    void add(const Key &key, const Entry &entry, const Scope &scope);
    void index_zip(const std::filesystem::path &zip, const Scope &scope);
    void index_png(const std::filesystem::path &png, const Scope &scope);
    std::map<Key, Entry> entries_;
    size_t custom_ = 0;
};
}
#endif
