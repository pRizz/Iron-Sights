/* Player-installed HD texture packs (FORK-053, restored from FORK-033): the
 * renderer adapter. Included after the native tile/cache helpers. */
#include "port_hd_textures.h"
#include "hd_texture_ahead.h"
#include "hd_texture_prefetch.h"
extern "C" int portLateLoadWarming(void); /* port_late_loads.c */
/* A custom pack's image being read for a cache node (hd_request): what the
 * upload needs from the tile it was asked for. */
struct GeHdPending {
    unsigned width, height, cropWidth, cropHeight;
};
static std::unordered_map<uint32_t, GeHdPending> ge_hd_pending;

/* Upload an HD image for the selected texture, cropped like ge_upload_masked
 * at the authored scale, and record its size and scale on the node. */
static void ge_hd_upload(TextureCacheValue *value, hd_textures::Image &replacement, const GeHdPending &tile)
{
    const unsigned uploadWidth = tile.cropWidth*replacement.width/tile.width;
    const unsigned uploadHeight = tile.cropHeight*replacement.height/tile.height;
    for (unsigned y=0; y<uploadHeight; ++y)
        std::memmove(replacement.rgba.data()+size_t(y)*uploadWidth*4,
            replacement.rgba.data()+size_t(y)*replacement.width*4, size_t(uploadWidth)*4);
    gfx_rapi->upload_texture(replacement.rgba.data(), uploadWidth, uploadHeight);
    if (value) {
        value->hd_bytes = uint32_t(size_t(uploadWidth)*uploadHeight*16/3+16);
        value->hd_scale_s = float(replacement.width) / float(tile.width);
        value->hd_scale_t = float(replacement.height) / float(tile.height);
        value->hd_request = 0;
    }
}

/* The bytes of HD textures kept, 128 MB. GE_HD_BUDGET_MB sets another for a
 * test of what happens over it. */
static uint64_t ge_hd_budget()
{
    static uint64_t budget = 0;
    if (!budget) {
        const char *e = getenv("GE_HD_BUDGET_MB");
        const long megabytes = e ? atol(e) : 0;
        budget = uint64_t(megabytes > 0 ? megabytes : 128) * 1024 * 1024;
    }
    return budget;
}

static bool ge_hd_stage_whole; /* a stage's load has ended in this run */

/* PERF(FORK-130), hd_texture_ahead.h: every image the prefetch has read is
 * uploaded, with the mips an HD image minifies through, in the stage's
 * first hidden frame; it was uploaded in the frame that first drew it.
 * GE_HD_AHEAD=0 restores that. The list is kept inside the HD budget. */
static void ge_hd_upload_ahead()
{
    if (!portLateLoadWarming()) return;
    /* The stage's textures are whole from here: what play reads from now on
     * is what the load missed (hd_texture_prefetch.h, learn). */
    ge_hd_node_lost = false;
    ge_hd_stage_whole = true;
    if (hd_textures::ahead::mode() == hd_textures::ahead::kOff) return;
    const unsigned long long t0 = portProfNow();
    const int mip = ge_mip_active;
    unsigned images = 0;
    std::string name;
    hd_textures::Image image;
    unsigned copies = 1;
    while (hd_textures::ahead::bytes() < hd_textures::ahead::kBudget
           && hd_textures::prefetch::take_ready(name, image, copies)) {
        /* one texture for each native texture the stage draws the image under */
        for (unsigned copy = 0; copy < copies; copy++) {
            const uint32_t texture = gfx_rapi->new_texture();
            gfx_rapi->select_texture(0, texture, false);
            gfx_rapi->upload_texture(image.rgba.data(), image.width, image.height);
            ge_mip_active = 4; /* an HD image's sampler: builds the mip chain now */
            gfx_rapi->set_sampler_parameters(0, false, 0, 0, false);
            hd_textures::ahead::put(name, image, texture);
            ++images;
        }
    }
    ge_mip_active = mip;
    if (!images) return;
    /* GL's unit 0 binding moved, as in ge_hd_swap_finished. */
    rendering_state.textures[0] = NULL;
    rdp.textures_changed[0] = true;
    ++ge_state_serial;
    hd_textures::ahead::report_load(hd_textures::prefetch::stage(), images, portProfNow() - t0);
}

/* The cache was cleared (a stage's load, a changed pack): the textures no
 * draw adopted go with it. */
static void ge_hd_ahead_drop()
{
    ge_hd_node_lost = true;
    for (const uint32_t texture : hd_textures::ahead::clear()) gfx_rapi->delete_texture(texture);
}

/* PERF(FORK-130): the node the lookup just made takes a texture uploaded
 * with the load in place of its own new one, set up as the lookup set that
 * one up, so the draw goes on as after an upload. */
static bool ge_hd_adopt(int i, const hd_textures::Image &size, const GeHdPending &tile, uint32_t texture)
{
    TextureCacheNode *node = rendering_state.textures[i];
    if (!node) {
        gfx_rapi->delete_texture(texture);
        return false;
    }
    const int mip = ge_mip_active;
    gfx_texture_cache.free_texture_ids.push_back(node->second.texture_id);
    node->second.texture_id = texture;
    gfx_rapi->select_texture(i, texture, false);
    ge_mip_active = 0;
    gfx_rapi->set_sampler_parameters(i, false, 0, 0, false);
    ge_mip_active = mip;
    node->second.hd_bytes = uint32_t(hd_textures::ahead::gl_bytes(size.width, size.height));
    node->second.hd_scale_s = float(size.width) / float(tile.width);
    node->second.hd_scale_t = float(size.height) / float(tile.height);
    node->second.hd_request = 0;
    g_GfxUpW = size.width;
    g_GfxUpH = size.height;
    return true;
}

static bool ge_hd_try_import(int i, int tile, bool firstPerson)
{
    const auto& loaded_texture = rdp.loaded_texture[rdp.texture_tile[tile].tmem];
    const auto fmt = rdp.texture_tile[tile].fmt;
    const auto siz = rdp.texture_tile[tile].siz;
    const auto palette_index = rdp.texture_tile[tile].palette;
    /* Preserve native UVs, wrap masks and shader; only the uploaded image grows. */
    if (!s_GeTextGlyphs && fmt != G_IM_FMT_YUV && (fmt != G_IM_FMT_CI || rdp.palette_fmt != G_TT_NONE)) {
        const unsigned line = rdp.texture_tile[tile].line_size_bytes;
        const unsigned stride = siz == G_IM_SIZ_32b ? line*2 : line;
        const unsigned width = (stride << 1) >> siz;
        const unsigned height = stride ? loaded_texture.size_bytes / stride : 0;
        const unsigned palette = siz == G_IM_SIZ_4b ? unsigned(palette_index & 15u)*16 : 0;
        hd_textures::Tile source{loaded_texture.addr, loaded_texture.size_bytes, width, height,
            stride, fmt, siz, rdp.palette+palette, siz == G_IM_SIZ_4b ? 16u : 256u};
        const bool maskWrapped = ge_maskwrap_tile(tile, width);
        const bool waterWrap = fmt == G_IM_FMT_RGBA && siz == G_IM_SIZ_16b && rdp.texture_tile[tile].masks &&
            rdp.texture_tile[tile].maskt && (2u << rdp.texture_tile[tile].masks) != line;
        if (firstPerson) { /* the weapon and hands keep the game's textures (gunfire.c tag) */
            hd_textures::kept(source);
            return false;
        }
        if (waterWrap) return false;
        /* Mirror ge_upload_masked's logical crop at the authored scale; a
         * mask-wrapped tile draws at its mask size, which a masked image covers. */
        const auto& parameters = rdp.texture_tile[tile];
        const unsigned maskWidth = 1u << parameters.masks, maskHeight = 1u << parameters.maskt;
        GeHdPending crop = maskWrapped ? GeHdPending{maskWidth, maskHeight, maskWidth, maskHeight}
                                       : GeHdPending{width, height, width, height};
        if (!maskWrapped && ge_maskcrop_enabled()) {
            if (parameters.masks) crop.cropWidth = std::min(crop.cropWidth, 1u << parameters.masks);
            if (parameters.maskt) crop.cropHeight = std::min(crop.cropHeight, 1u << parameters.maskt);
        }
        hd_textures::Image replacement;
        uint32_t request = 0;
        const unsigned long long hd_t0 = portProfNow();
        const bool whole = crop.cropWidth == crop.width && crop.cropHeight == crop.height;
        const hd_textures::Found found = hd_textures::lookup(source, replacement, request, maskWrapped, whole);
        snprintf(ge_upload_note, sizeof(ge_upload_note), " | hd %ux%u lookup %llu us", replacement.width,
                 replacement.height, portProfNow() - hd_t0);
        switch (found) {
            case hd_textures::Found::now:
                ge_hd_upload(rendering_state.textures[i] ? &rendering_state.textures[i]->second : nullptr,
                             replacement, crop);
                return true;
            case hd_textures::Found::ahead:
                return ge_hd_adopt(i, replacement, crop, request);
            case hd_textures::Found::later:
                /* The original uploads now; ge_hd_start_frame swaps the image in. */
                if (rendering_state.textures[i]) {
                    rendering_state.textures[i]->second.hd_request = request;
                    ge_hd_pending[request] = crop;
                }
                return false;
            case hd_textures::Found::none:
                return false;
        }
    }
    return false;
}

/* Put finished custom-pack images into the nodes that asked for them, in
 * place of their originals; a node evicted meanwhile is skipped. */
static void ge_hd_swap_finished()
{
    hd_textures::Image image;
    uint32_t request = 0;
    bool swapped = false;
    while (hd_textures::finished(request, image)) {
        const auto pending = ge_hd_pending.find(request);
        if (pending == ge_hd_pending.end()) continue;
        const GeHdPending tile = pending->second;
        ge_hd_pending.erase(pending);
        for (auto& entry : gfx_texture_cache.map) {
            if (entry.second.hd_request != request) continue;
            gfx_rapi->select_texture(0, entry.second.texture_id, entry.second.linear_filter);
            ge_hd_upload(&entry.second, image, tile);
            swapped = true;
            break;
        }
    }
    if (swapped) {
        /* GL's unit 0 binding moved: re-select on the next draw, and have
         * retained lists revalidate (their clamps used the native scale). */
        rendering_state.textures[0] = NULL;
        rdp.textures_changed[0] = true;
        ++ge_state_serial;
        ++ge_texcache_gen;
    }
}

static void ge_hd_start_frame()
{
    if (hd_textures::beginFrame()) {
        gfx_texture_cache_clear();
        ge_hd_pending.clear();
        ++ge_state_serial;
    }
    if (!portTexturePackGet()) return;
    ge_hd_upload_ahead(); /* PERF(FORK-130) */
    ge_hd_swap_finished();
    /* HD images are budgeted in bytes, independent of the inherited count cap.
     * Evict at frame boundaries; retained lists validate the cache generation. */
    {
        uint64_t bytes = hd_textures::ahead::bytes(); /* PERF(FORK-130): the textures waiting count too */
        for (const auto& entry : gfx_texture_cache.map) bytes += entry.second.hd_bytes;
        ge_stat_hd_kb = (uint32_t) (bytes / 1024);  /* GE_MEMSTATS */
        if (bytes > ge_hd_budget() && hd_textures::ahead::bytes()) { /* what no draw has asked for goes first */
            const uint64_t waiting = hd_textures::ahead::bytes();
            for (const uint32_t texture : hd_textures::ahead::drop(bytes - ge_hd_budget())) {
                gfx_rapi->delete_texture(texture);
                ge_hd_node_lost = true;
            }
            bytes -= waiting - hd_textures::ahead::bytes();
        }
        for (auto it = gfx_texture_cache.lru.begin(); bytes > ge_hd_budget() && it != gfx_texture_cache.lru.end();) {
            const auto victim = it++->it;
            if (!victim->second.hd_bytes) continue;
            bool bound = false;
            for (const auto *node : rendering_state.textures) if (node == &*victim) bound = true;
            if (bound) continue;
            bytes -= victim->second.hd_bytes;
            ge_hd_node_lost = true;
            gfx_rapi->delete_texture(victim->second.texture_id);
            gfx_texture_cache.lru.erase(victim->second.lru_location);
            gfx_texture_cache.map.erase(victim);
            ++ge_texcache_gen;
        }
    }
    {
        static bool told = false;
        const bool whole = ge_hd_stage_whole && !ge_hd_node_lost;
        if (whole != told) {
            hd_textures::prefetch::trust(whole);
            told = whole;
        }
    }
}
