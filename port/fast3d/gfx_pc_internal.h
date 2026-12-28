/* gfx_pc_internal.h - the interpreter's shared state: the RSP / RDP register
 * blocks, the render-state shadow, the room-cache hooks' forward state and the
 * triangle stream (buf_vbo, gfx_flush).
 *
 * Not a public header: it is included once, by gfx_pc.cpp, ahead of the .inl
 * parts that make up that translation unit (gfx_dxlu.inl, gfx_combiner.inl,
 * gfx_texture.inl, gfx_geometry.inl, gfx_roomcache.inl, gfx_tri.inl,
 * gfx_rdp_state.inl, gfx_rect.inl, gfx_sky.inl, gfx_interp.inl). Everything
 * here has static linkage unless it says extern "C". */

uintptr_t gfxFramebuffer;

#define ALIGN(x, a) (((x) + (a - 1)) & ~(a - 1))

#define SUPPORT_CHECK(x) assert(x)
#include "gfx_memory.h"

// SCALE_M_N: upscale/downscale M-bit integer to N-bit
#define SCALE_5_8(VAL_) (((VAL_)*0xFF) / 0x1F)
#define SCALE_8_5(VAL_) ((((VAL_) + 4) * 0x1F) / 0xFF)
#define SCALE_4_8(VAL_) ((VAL_)*0x11)
#define SCALE_8_4(VAL_) ((VAL_) / 0x11)
#define SCALE_3_8(VAL_) ((VAL_)*0x24)
#define SCALE_8_3(VAL_) ((VAL_) / 0x24)

// SCREEN_WIDTH and SCREEN_HEIGHT are defined in the headerfile
#define HALF_SCREEN_WIDTH (SCREEN_WIDTH / 2.f)
#define HALF_SCREEN_HEIGHT (SCREEN_HEIGHT / 2.f)

#define RATIO_X (gfx_current_dimensions.width / (float)SCREEN_WIDTH)
#define RATIO_Y (gfx_current_dimensions.height / (float)SCREEN_HEIGHT)

#define MAX_LIGHTS 4
#define MAX_VERTICES 128
/* GE port: static room geometry cache (gfx_roomcache.inl, included before
 * gfx_sp_tri1). These live here because gfx_sp_vertex / gfx_sp_matrix /
 * gfx_texture_cache_clear_c come first in the file. */
struct RocRoom;
/* Per-triangle state hoist: gfx_sp_tri1 used to re-derive the full draw state
 * (depth mode, blend/fog/cycle options, combiner and shader lookups, texture
 * sizes, clamp modes, sampler latch, decal bias) for every triangle, which was
 * a large share of a heavy frame on slow CPUs. Every display-list command that
 * can change that state bumps ge_state_serial (gfx_run_dl, plus the out-of-band
 * writers of rendering_state), and gfx_sp_tri1 recomputes only when the serial,
 * the texture-changed flags or a fingerprint of the few non-display-list inputs
 * moved.
 * gfx_tri_hoist = 0 ([display] tri_hoist) restores the per-triangle path. */
static unsigned ge_state_serial = 1;
extern "C" uint32_t gfx_tri_hoist = 1; /* on by default; set [display] tri_hoist=0 to A/B */
static uint32_t roc_dbg_ops[256]; /* DL commands per opcode (twenty-second build: gfx_run_dl's self time did not move with the rooms cached) */
static RocRoom* roc_capturing = nullptr;
static int roc_next_kind = 0, roc_next_arg = 0; /* G_PORTCACHE_EXT: what the next G_DL is (0 = nothing named) */
static bool roc_capture_bad = false;
static float roc_model_pos[MAX_VERTICES + 4][3];
static float roc_model_nrm[MAX_VERTICES + 4][3]; /* n/127, lit parts */
static const Gfx* roc_cur_cmd = nullptr;         /* the command being dispatched (draw boundaries) */
static int roc_capturing_kind = 0;                /* kind of the list being captured (RocRoom is opaque here) */
static uint8_t roc_slot_loaded[MAX_VERTICES + 4];  /* set by G_VTX during a capture: a triangle on a slot this list did not load is foreign */
/* A vertex uses the matrix that was current at its G_VTX, not at its triangle,
 * because a part list may load several limbs' vertices under different matrices
 * before drawing any. Each vertex slot records a relative matrix generation,
 * and walk-replay snapshots MP / modelview per generation at each (skipped)
 * G_VTX. */
static uint32_t roc_capture_gen0 = 0, roc_walk_gen0 = 0;
static uint8_t roc_slot_gen[MAX_VERTICES + 4];
#define ROC_WALK_GENS 16 /* = the program's mats[] slots, c[14..77] */
static float roc_walk_mp[ROC_WALK_GENS][4][4];
static float roc_walk_mv[ROC_WALK_GENS][4][4];
static uint8_t roc_walk_gen_valid[ROC_WALK_GENS];
static uint32_t ge_texnode_serial = 0;           /* TextureCacheValue::serial source */
static uint32_t ge_texcache_delete_gen = 0;      /* bumped by the GAME's deletes only (gfx_texture_cache_delete: a pool slot reused = new content at the old address); LRU evictions leave it alone */
static uint32_t ge_texcache_gen = 0;             /* bumped whenever a texture cache node is erased: a room / part whose nodes were validated at this generation still holds live pointers */
extern "C" uint32_t gfx_xbox_part_skiptex = 1;   /* [display] xbox_part_skiptex: a walked part list skips its texture-load chain (the captured state carries the textures); 0 = bisect */
/* forty-fourth build diagnostics: which context the interpreter's triangles
 * come from (per 300 frames), and the deferred-XLU sorter's work */
static uint32_t ge_tri_origin = 0;               /* 0 other, 2 uncacheable room list, 3 uncacheable part list, 4 part entry-state miss, 5 capture */
static uint32_t roc_stat_tri_origin[16];         /* [1] = rects, [6] = passthrough walks, [7] = unregistered lists on DYNAMIC-arena vertices */
static uint32_t roc_stat_draw_origin[16];        /* gfx_flush draws by the origin of their last triangle; [8] = the XLU sorter's replay */
static uint32_t ge_flush_origin = 0;
static uint32_t roc_stat_tri_dxlu;               /* triangles deferred to the XLU sorter */
static uint32_t dxlu_stat_units, dxlu_stat_tests, dxlu_stat_moves, dxlu_stat_passes, dxlu_stat_visits, dxlu_stat_cut, dxlu_stat_merged;
extern "C" uint32_t gfx_xbox_xlu_batch = 1; /* [display] xbox_xlu_batch: 0 = no state-run merging of the sorted XLU list (bisect) */
extern "C" uint32_t gfx_xbox_xlu_visits_max = 8000; /* [display] xbox_xlu_visits_max: the XLU plane pass's pair visits per frame before it settles for the key order (0 = unlimited) */
static const char* roc_capture_bad_why = "matrix load / rect / deferred-XLU inside its list";
static uint32_t roc_mtx_gen = 0;                  /* bumped by every MTX / POPMTX: part draws split on it */
extern "C" void portRoomCacheClear(void);

#ifdef GE_XBOX
#define TEXTURE_CACHE_MAX_SIZE 640 /* console: 256 thrashed in Cradle (16 uploads/frame at ~230 us each, fourteenth run); 512 thrashed under the pause screen (fifty-third run: 10 uploads a frame, every retained list recaptured); gfx_nv2a.cpp's table is sized to this + 1 */
#else
#define TEXTURE_CACHE_MAX_SIZE 1024
#endif

#define C0(pos, width) ((GFX_W0(cmd) >> (pos)) & ((1U << width) - 1))
#define C1(pos, width) ((GFX_W1_DATA(cmd) >> (pos)) & ((1U << width) - 1))

struct RGBA {
    uint8_t r, g, b, a;
};

struct LoadedVertex {
    float x, y, z, w;
    float u, v;
    struct RGBA color;
    uint8_t fog;
    uint8_t clip_rej;
    float eye[3]; /* FORK-058: camera-space position in a Gun Glint span */
    float seam_eye[3]; /* FORK-086: camera-relative position in a room's opaque list */
    int16_t seam_ob[3]; /* FORK-086: its model position, for the room's edge table */
};

/* 8-bit -> float, bit-identical to `x / 255.0f` (twenty-seventh build: the
 * emission loop did that divide ~10 times per vertex; divss is 18 cycles
 * and unpipelined on the Xbox CPU) */
static float ge_b2f[256];
static struct GeB2fInit {
    GeB2fInit() {
        for (int i = 0; i < 256; i++) {
            ge_b2f[i] = (float)i / 255.0f;
        }
    }
} ge_b2f_init;

/* Freed GL texture ids, stamped with the frame (num_dls) they were freed on.
 * Redefining an id an in-flight frame still samples can make the driver wait
 * for the GPU: after the per-upload glGetError went (2026-10-16), a tester's
 * remaining hitches were swap stalls on frames that uploaded 17-160 textures,
 * and every slow upload in murkantor's log had reused a just-freed id. So an
 * id is handed out again only GE_TEXIDAGE frames (default 3, 0 = at once,
 * newest first, as before) after it was freed; until then a new id is made. */
extern uint32_t num_dls;
struct GeFreeTextureIds {
    std::deque<std::pair<uint32_t, uint32_t>> q; /* id, frame freed */
    void push_back(uint32_t id) {
        q.push_back(std::make_pair(id, num_dls));
    }
    bool take(uint32_t* id) {
        static int age = -1;
        if (age < 0) {
            const char* e = getenv("GE_TEXIDAGE");
            age = (e != NULL && *e != '\0') ? atoi(e) : 3;
            if (age < 0) {
                age = 0;
            }
        }
        if (q.empty()) {
            return false;
        }
        if (age == 0) {
            *id = q.back().first;
            q.pop_back();
            return true;
        }
        if (num_dls - q.front().second < (uint32_t)age) {
            return false;
        }
        *id = q.front().first;
        q.pop_front();
        return true;
    }
};

static struct {
    TextureCacheMap map;
    std::list<TextureCacheMapIter> lru;
    GeFreeTextureIds free_texture_ids;
} gfx_texture_cache;

/* GE_SOAK / GE_MEMSTATS: the texture cache's size, published at each frame's
 * start (render thread) for port_soak.c's log on the game thread. */
static std::atomic<uint32_t> ge_stat_cache_entries, ge_stat_free_ids, ge_stat_hd_kb;
extern "C" void gfx_opengl_memstats(uint32_t* textures, uint32_t* fbs, uint32_t* programs);
extern "C" void gfx_memstats(unsigned out[6]) {
    uint32_t textures = 0, fbs = 0, programs = 0;
    gfx_opengl_memstats(&textures, &fbs, &programs);
    out[0] = ge_stat_cache_entries.load();
    out[1] = ge_stat_free_ids.load();
    out[2] = ge_stat_hd_kb.load();
    out[3] = textures;
    out[4] = fbs;
    out[5] = programs;
}

static bool ge_churn_reset; /* gfx_texture_cache_clear -> the texchurn history starts again */

struct ColorCombiner {
    uint64_t shader_id0;
    uint32_t shader_id1;
    bool used_textures[2];
#ifdef GE_BORDER_PROGRAMS
    struct ShaderProgram* prg[32]; /* [16 + tm]: its grown-glyph programs (SHADER_OPT_TEX_BORDER) */
#else
    struct ShaderProgram* prg[16];
#endif
    uint8_t shader_input_mapping[2][7];
};

static std::map<ColorCombinerKey, struct ColorCombiner> color_combiner_pool;
static std::map<ColorCombinerKey, struct ColorCombiner>::iterator prev_combiner = color_combiner_pool.end();
static unsigned ge_comb_pool_gen = 0; /* bumped when color_combiner_pool is cleared (a new node may reuse an address) */
/* gfx_sp_tri1's combiner-input emission plan (see there) */
struct GeCinSlot { uint8_t kind, k; float c[3]; };
static struct {
    const struct ColorCombiner* comb;
    unsigned pool_gen;
    uint64_t colors;
    uint32_t misc;
    uint32_t n;
    struct GeCinSlot slot[14];
} ge_cin_plan;

static uint8_t* tex_upload_buffer = nullptr;

/* Grows tex_upload_buffer to hold `texels` RGBA8 texels; false = out of memory and
 * the import is skipped. A fixed 8192x8192 buffer was a 256 MB malloc that a 32-bit
 * process can be refused at boot, and the NULL crashed the first upload. */
static bool ge_tex_upload_reserve(uint64_t texels) {
    static size_t cap;
    const uint64_t need = (texels != 0 ? texels : 1) * 4;

    if (need > cap) {
        uint8_t* nb = need <= 0x7fffffffu ? (uint8_t*)realloc(tex_upload_buffer, (size_t)need) : nullptr;
        if (nb == nullptr) {
            static int said;
            if (said < 8) {
                said++;
                fprintf(stderr, "ge: gfx: no memory for a %llu-texel texture upload - skipped\n",
                        (unsigned long long)texels);
            }
            return false;
        }
        tex_upload_buffer = nb;
        cap = (size_t)need;
    }
    return true;
}

static struct RSP {
    float modelview_matrix_stack[11][4][4];
    uint8_t modelview_matrix_stack_size;

    float MP_matrix[4][4];
    float P_matrix[4][4];

    Light_t lookat[2];
    bool lookat_enabled;

    Light_t current_lights[MAX_LIGHTS + 1];
    float current_lights_coeffs[MAX_LIGHTS][3];
    float current_lookat_coeffs[2][3]; // lookat_x, lookat_y
    uint8_t current_num_lights;        // includes ambient light
    bool lights_changed;

    uint32_t geometry_mode;
    int16_t fog_mul, fog_offset;

    uint32_t extra_geometry_mode;

    uint32_t aspect_mode;
    float aspect_ofs;
    float aspect_scale;

    struct {
        // U0.16
        uint16_t s, t;
    } texture_scaling_factor;

    struct LoadedVertex loaded_vertices[MAX_VERTICES + 4];

} rsp;

/* UPS-002 (FORK-148): upstream 1.1.0 removed RawTexMetadata with the code that read it. The fork's
 * generated HUD images (tex_flags bit 31: gfx_rect.inl sets it, import_texture uploads by it) still
 * carry their size in it, so the two members they use stay. */
struct RawTexMetadata {
    uint16_t width, height;
};

struct LoadedTexture {
    const uint8_t* addr;
    uint32_t orig_size_bytes;
    uint32_t full_size_bytes; // full_image_line_size_bytes * height
    uint32_t size_bytes; // line_size_bytes * height
    uint32_t full_image_line_size_bytes;
    uint32_t line_size_bytes;
    uint32_t tex_flags;
    struct RawTexMetadata raw_tex_metadata;
};

static struct RDP {
    uint16_t palette[256];
    /* Content fingerprint of the loaded TLUT: the texture
     * cache keys CI textures on the palette ADDRESS, but GE reloads
     * different palettes into the same buffer - a cached CI texture then
     * kept the colours it was first imported with (the Control mainframe's
     * green/purple garbage, and only on the racks that lost the race).
     * Stamped at LOADTLUT (cheap - once per palette load, not per bind)
     * and folded into the cache key. */
    uint32_t palette_sum;
    /* the same fingerprint per 16-entry block, content only (no block
     * number): a CI4 texture reads one block, so it is keyed on that block
     * alone (import_texture) */
    uint32_t palette_block_hash[16];
    uint32_t palette_count256; /* entries the last TLUT load at TMEM 256 wrote */
    uint32_t palette_ci8_hash; /* entries [0, palette_count256), made on first use after a load */
    bool palette_ci8_hash_ok;
    const uint8_t* palette_addrs[2];
    uint32_t palette_fmt;
    struct {
        const uint8_t* addr;
        uint8_t siz;
        uint32_t width;
        uint32_t tex_flags;
        uint16_t tmem; // TMEM word the load tile deposited this data at
    } texture_to_load;
    struct {
        uint8_t fmt;
        uint8_t siz;
        uint8_t cms, cmt;
        uint8_t masks, maskt;        // wrap masks (0 = none)
        uint8_t shifts, shiftt;
        uint16_t uls, ult, lrs, lrt; // U10.2
        uint16_t width, height;      // in texels
        uint16_t tmem;               // 0-511, in 64-bit word units
        uint32_t line_size_bytes;
        uint8_t palette;
    } texture_tile[8];
    LoadedTexture loaded_texture[512]; // for each tmem location
    bool textures_changed[2];

    uint8_t first_tile_index;
    uint8_t tex_min_lod;
    uint8_t tex_max_lod;

    uint32_t other_mode_l, other_mode_h;
    uint64_t combine_mode;
    bool grayscale;
    bool tex_lod;
    bool tex_detail;

    uint8_t prim_lod_fraction;
    uint8_t prim_min_level;   /* SETPRIMCOLOR m: the detail fraction's floor (gfx_ge_detail_frac) */
    struct RGBA env_color, prim_color, fog_color, fill_color, grayscale_color;
    struct XYWidthHeight viewport, scissor;
    bool viewport_or_scissor_changed;
    void* z_buf_address;
    void* color_image_address;

    int16_t subpixel_ofs_x;
    int16_t subpixel_ofs_y;
} rdp;

static struct RenderingState {
    uint8_t depth_mode;
    bool alpha_blend;
    bool modulate;
    struct XYWidthHeight viewport, scissor;
    struct ShaderProgram* shader_program;
    TextureCacheNode* textures[SHADER_MAX_TEXTURES];
} rendering_state;

struct GfxDimensions gfx_current_window_dimensions;
int32_t gfx_current_window_position_x;
int32_t gfx_current_window_position_y;
struct GfxDimensions gfx_current_dimensions;
static struct GfxDimensions gfx_prev_dimensions;
struct XYWidthHeight gfx_current_game_window_viewport;
struct XYWidthHeight gfx_current_native_viewport;
float gfx_current_native_aspect = 4.f / 3.f;
bool gfx_framebuffers_enabled = true;
bool gfx_detail_textures_enabled = true;

static bool game_renders_to_framebuffer;
static int game_framebuffer;
static int game_framebuffer_msaa_resolved;

uint32_t gfx_msaa_level = 1;
uint32_t gfx_n64_aa = 0; /* GE N64 AA: VI-style resolve of the MSAA level frame (video.c [display] n64_aa) */
/* Line mode cheat: the two values above are what the frame uses, these are what
 * the player set. While the cheat is on the frame uses at least 4x MSAA and the
 * N64 AA resolve, and turning it off restores the set values (recomputed every
 * gfx_start_frame). */
static uint32_t gfx_msaa_user = 1, gfx_n64_aa_user = 0;
static std::atomic<int> gfx_line_mode_req{0}; /* boss.c, every frame, sim thread */
extern "C" { uint32_t gfx_line_mode = 0; }    /* this frame's, render thread (gfx_opengl.cpp reads it) */
/* FORK-054: the 3D Nintendo and Rareware intro logos draw with at least 4x MSAA
 * whatever the player set (front.c, every tick, sim thread); N64 AA stays theirs */
static std::atomic<int> gfx_intro_logo_req{0};
uint32_t gfx_anisotropy = 1;
uint32_t gfx_filter_2d = 1;
/* [display] font_style=2 (FORK-050, FORK-051): draw Bank Gothic and Zurich
 * Bold glyphs from the open title and body fonts' distance fields. */
uint32_t gfx_sharp_fonts = 0;
/* [display] font_style=1 (FORK-052): draw both fonts' glyphs from the
 * player-installed Enhanced masks, smooth whatever 2D Filtering says. */
uint32_t gfx_enhanced_fonts = 0;
uint32_t gfx_text_aa = 1;
uint32_t gfx_shiny_weapons = 1; /* FORK-058: [display] shiny_weapons (video.c) - Richer Reflections */
uint32_t gfx_gun_glint = 1;     /* FORK-058: [display] gun_glint (video.c) - Gun Glint */
uint32_t gfx_glass_reflections = 1; /* FORK-066: [display] glass_reflections (video.c) - Glass Reflections */
/* set by G_MIRRORPILLAR_EXT around an overlay wanting mirrored side bands -
 * blood_animation.c's death / gunbarrel blood, and title.c's untextured fade.
 * The sampler latch reads it as well: see the filter_2d rule there. */
static bool gfx_ge_mirror_pillars = false;
/* G_SUBSCREEN_EXT (GE Co-Op, docs/port/coop.md): each player's pass is laid
 * out as ONE full screen - 1P viewport, 1P HUD and text - and the renderer
 * treats that player's part of the window AS the window while the pass runs:
 * 2P the full-width top / bottom half (Murk: "the 2p split should show the
 * full wide aspect ... not pillarboxed"), 3P/4P the quadrants.
 * gfx_current_dimensions becomes the part's size and shape for the pass, so
 * the native-to-pixel ratios and the widescreen pins work inside it (the game
 * widens its 3D to match - video.c portWideFactor), and
 * gfx_adjust_viewport_or_scissor, which every viewport, scissor and rect goes
 * through, adds the part's offset. 0 players = the whole window. */
static int gfx_ge_sub_players = 0;
static int gfx_ge_sub_slot = 0;
static float gfx_ge_sub_ox, gfx_ge_sub_oy;          /* the part's corner, framebuffer px from the bottom */
static struct GfxDimensions gfx_ge_sub_full_dims;   /* the frame's own, while a part is in force */

/* w1: players << 8 | slot (2P halves, 3P/4P quadrants), or with w0 bit 0 a
 * rectangle on the 2x2 grid - x << 24 | y << 16 | w << 8 | h in 1/120ths, from
 * the top left (the game's SPLIT LAYOUT, player.c portSplitRect, sliding
 * between cells) - or 0x4000: the pass is drawn nowhere (a Co-Op player out of
 * lives; gfx_flush drops its triangles). */
static bool gfx_ge_sub_hidden = false;

static void gfx_ge_sub_set(uint32_t code, uint32_t rect) {
    const int players = (int) ((code >> 8) & 0xffu);
    const int slot = (int) (code & 0xffu);

    if (gfx_ge_sub_players >= 2) {
        gfx_current_dimensions = gfx_ge_sub_full_dims;
    }
    gfx_ge_sub_hidden = !rect && (code & 0x4000u) != 0;
    gfx_ge_sub_players = rect ? 2 : (!gfx_ge_sub_hidden && players >= 2) ? players : 0;
    gfx_ge_sub_slot = slot;
    if (gfx_ge_sub_players >= 2) {
        const float w = (float) gfx_current_dimensions.width;
        const float h = (float) gfx_current_dimensions.height;
        float pw, ph;

        gfx_ge_sub_full_dims = gfx_current_dimensions;
        if (rect) {
            const float cx = (float) ((code >> 24) & 0xffu) / 120.f, cy = (float) ((code >> 16) & 0xffu) / 120.f;
            const float cw = (float) ((code >> 8) & 0xffu) / 120.f, ch = (float) (code & 0xffu) / 120.f;

            pw = std::max(w * cw * 0.5f, 1.f);
            ph = std::max(h * ch * 0.5f, 1.f);
            gfx_ge_sub_ox = w * cx * 0.5f;
            gfx_ge_sub_oy = h - h * (cy + ch) * 0.5f;   /* from the bottom */
        } else if (gfx_ge_sub_players == 2) {
            pw = w;
            ph = h * 0.5f;
            gfx_ge_sub_ox = 0.f;
            gfx_ge_sub_oy = (slot == 0) ? h * 0.5f : 0.f;
        } else {
            pw = w * 0.5f;
            ph = h * 0.5f;
            gfx_ge_sub_ox = (slot & 1) ? w * 0.5f : 0.f;
            gfx_ge_sub_oy = (slot < 2) ? h * 0.5f : 0.f;
        }
        gfx_current_dimensions.width = (uint32_t) std::lround(pw);
        gfx_current_dimensions.height = (uint32_t) std::lround(ph);
        gfx_current_dimensions.aspect_ratio = pw / ph;
    }
}
/* G_HUDSCALE_EXT (GE Co-Op 2P, options.h PORT_HUD_SCALE): the texture and
 * fill rects that follow are scaled about a pivot in native rect units, so a
 * HUD element (the ammo counter, the pickup messages) is drawn larger where it
 * stands; the texel step shrinks to match, so the art magnifies. 1.0 = off. */
static float s_GeHudScale = 1.f;
static int32_t s_GeHudPivotX = 0, s_GeHudPivotY = 0;

static inline int32_t gfx_ge_hud_scaled(int32_t v, int32_t pivot) {
    return pivot + (int32_t) std::lround((float) (v - pivot) * s_GeHudScale);
}

/* G_CONSOLE2D_EXT brackets the console, the last thing drawn in a frame
 * (boss.c). Inside it the native space is the console's own (480 lines, as wide
 * as the window), the 4:3 pin is off, and if the frame was rendered at a lower
 * resolution it is presented first so the console is drawn straight onto the
 * window instead of being squashed into 240 lines. */
static bool gfx_ge_con2d = false;
static uint32_t gfx_ge_con2d_saved_w, gfx_ge_con2d_saved_h;
static float gfx_ge_con2d_saved_aspect;
static void gfx_ge_con2d_set(uint32_t w, uint32_t h);
static void gfx_present_game_fb(void);
static void gfx_icon_stage_capture(void); /* FORK-019 */
static void gfx_present_or_blank(void);   /* FORK-019 */
/* GE per-player windows (gfx_api.h): while 2..4 windows exist the frame is
 * drawn into game_framebuffer at a size that gives every player's part at
 * least its window's density, and gfx_present_player_windows blits each
 * player's native rect (gfx_player_view_rects_set, carried per frame through a
 * small FIFO because the render thread runs behind the sim) to its window. */
static bool s_PwFrame = false;          /* this frame draws for the player windows */
static int s_PwFrameCount = 0;          /* windows at frame start (0 or 2..4) */
static bool s_PwPillar = false;         /* portPillarboxFrame() at frame start: each window shows a centred 4:3 */
static uint32_t s_PwWinW[4], s_PwWinH[4]; /* each window's presented size this frame (a pillarbox narrows it) */
static float s_PwWinAspect[4];
struct GfxPlayerRects { int count; int32_t r[4][4]; };
#define PW_RECT_RING 8
static std::mutex s_PwRectMtx;
static GfxPlayerRects s_PwRectQ[PW_RECT_RING];
static std::atomic<unsigned> s_PwRectHead{0}; /* render thread pops (the sim thread only moves it on overflow, under the mutex) */
static std::atomic<unsigned> s_PwRectTail{0}; /* sim thread pushes */
static GfxPlayerRects s_PwRectCur = { 0, {{0}} }; /* the rects of the frame being drawn */
static void gfx_present_player_windows(void);
/* The aspect the CURRENT viewport is presented at: the window's (the frame's
 * logical aspect, gfx_current_dimensions.aspect_ratio) - or, with player
 * windows, the aspect of the window that shows this viewport. The 2D pin and
 * its band scissor compress by it. Equal to gfx_current_dimensions.aspect_ratio
 * whenever player windows are off. */
static float s_GePresentAspect = 0.f;
uint32_t gfx_low_res = 0; /* GE "Low Res": render the whole game at 240 lines
                           * and scale to the window at present; video.c
                           * [display] low_res drives it, gfx_start_frame
                           * applies it. */
uint32_t gfx_mipmaps = 1; /* GE N64 mipmaps: GE draws mipmapped textures with
                           * G_TL_LOD + G_CC_TRILERP and the RDP picks the level
                           * per pixel, but this interpreter only binds level 0,
                           * which shimmers badly when minified. 1 (default)
                           * enables mipmapped minification on those draws, 0 =
                           * off; video.c [display] hw_mipmaps / GE_HWMIPMAPS
                           * drive it. */
#ifdef GE_XBOX
extern "C" void portXboxTrace(const char *fmt, ...);
extern "C" void portXboxWhere(const char *where, unsigned n);
static unsigned ge_xbox_cmds;      /* commands interpreted this frame (first-frame trace) */
static unsigned ge_xbox_trace_dl;  /* trace the first frames' DLs (set in gfx_run) */
#endif
/* UPS-002: upstream gave set_sampler_parameters a mip argument and dropped
 * this; the fork's sampler kinds 2 to 4 still go by it (gfx_opengl.cpp) */
extern "C" int ge_mip_active; /* GL backend side channel: the sampler being set
                               * serves a G_TL_LOD draw - minify through mips */
int ge_mip_active;
/* FORK-053: the side-channel mode for a node's 3D sampler. An HD pack image
 * (4) minifies through trilinear mips whatever the filter; a native one (1)
 * follows the filter. Retained lists record this, so a replay keeps it. */
static uint8_t ge_mip_mode(const TextureCacheValue& value, bool mip) {
    return !mip ? 0 : (value.hd_bytes && !value.hd_ammo) ? 4 : 1;
}

/* GE widescreen presentation (video.c decides per submitted frame):
 *   0 = off - everything maps game space -> window like always (4:3 window,
 *       or the classic stretch when widescreen=0)
 *   1 = wide gameplay frame - 3D fills the window (the game's projection
 *       aspect was widened), textured rectangles (HUD/menus/text) pin to a
 *       centered 4:3 band; color fills still span (fades, letterbox bars)
 *   2 = pin the whole frame to centered 4:3 (frontend, watch menu - their
 *       3D is authored 4:3 and must stay proportional with their 2D) */
extern "C" uint32_t gfx_ge_aspect_pin = 0; /* C linkage: video.c reads it (MSVC-ABI clang mangles C++ globals) */
extern "C" unsigned int g_PortFramesPumped;  /* pcsched.c; file scope so the block-scope externs below keep C linkage */

/* Inside gfx_draw_rectangle (texture rectangles = HUD/menus/text). With
 * gfx_filter_2d=0 the sampler latch below forces point sampling for these
 * draws so upscaled 2D stays crisp while 3D keeps its filter. */
static bool s_DrawingRect = false;
/* G_RECTDEPTH_EXT: 2D rects drawn at a world depth, depth-tested (names above
 * players: the part a wall hides fails the test) */
static bool s_RectDepthOn = false;
static float s_RectDepthZ = -1.0f;
static int32_t s_RectShiftX = 0;   /* G_RECTSHIFT_EXT, 10.2 */
static int32_t s_RectShiftY = 0;
/* G_XRAY_EXT (spectator X-ray, src/game/specvis.c): a player's body run again
 * after the world (G_RUNRANGE_EXT) draws flat in the tint, blended, depth
 * func GREATER, no depth write - so it shows only where a wall hides it.
 * The override sits on the triangle (GeXrayTri in gfx_sp_tri1): the body's
 * own mode / combine / colour commands still run and are put back after each
 * triangle, so nothing after the X-ray inherits the tint. */
static bool s_XrayOn = false;
static struct RGBA s_XrayTint = { 0, 0, 0, 0 };
static Gfx* s_RangeEnd = nullptr;   /* G_RUNRANGE_EXT: the command the stretch ends before */
static float s_XrayPull = 60.0f;    /* G_XRAY_EXT: view units a body is pulled toward the eye (GE_XRAYPULL) */
/* an X-ray stretch is never clipped at the far plane (Murk: "can we make the
 * spectator xray distance infinite?"): its fragments depth-clamp, so a body
 * past the far plane still tints where a wall hides it. GE_XRAYALL=0 (also
 * specvis.c) restores the far clip. */
static bool ge_xray_far(void) {
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("GE_XRAYALL");
        on = (e != NULL && e[0] == '0') ? 0 : 1;
    }
    return s_XrayOn && on;
}
/* The textured rect being drawn: its UV span in S10.5, set by
 * gfx_dp_texture_rectangle around the draw. Lets the sampler tell a rect that
 * shows ONE copy of its texture (an icon, a glyph) from one that tiles it. */
static bool s_RectUvValid = false;
static int32_t s_RectUvS0, s_RectUvS1, s_RectUvT0, s_RectUvT1;
/* textrelated.c PORT_TEXT_GLYPHS: the texrects being drawn are FONT GLYPHS.
 * s_RectGlyphBorder = this one was grown half a texel and wants a transparent
 * border from the sampler (see gfx_dp_texture_rectangle). */
static bool s_GeTextGlyphs = false;
static bool s_GeTextOutline = false;   /* textrelated.c PORT_TEXT_OUTLINE */
static bool s_RectGlyphBorder = false;
/* FORK-053: HUD ammo icon slot + 1 for the following texrect (gunfire.c via
 * portHudAmmoIconTag), 0 = none */
static uint8_t s_GeHudAmmoSlot = 0;
/* FORK-053: inside the first-person weapon and hands (G_NOOP 0x5C, gunfire.c via
 * portHudViewmodelTag); texture packs leave these textures alone */
static bool s_GeViewmodel = false;
/* FORK-082: Baked Lighting's probe for the viewmodel's vertex colours this frame
 * (G_NOOP 0x67 from port_graphics.c, 128 = 1.0); 1 = untouched */
static float s_GeViewmodelLight[3] = { 1.0f, 1.0f, 1.0f };
/* FORK-058: the shiny weapon being drawn (G_NOOP 0x5E, port_shiny.c), 0 = none;
 * its reflection-mapped triangles take gfx_shiny's lighting, coordinates and image */
static uint8_t s_GeShinyItem = 0;
/* FORK-058: the backend is mirroring this span's draws into its bloom buffer */
static bool s_GeShinyBloom = false;
/* FORK-058: the backend swaps in its screen reflection texture for shiny batches */
static bool s_GeShinyEnv = false;
/* FORK-058: the span's weapon takes the tuned look (tone curve, light, room,
 * bloom); the silver guns can take the screen reflection without it */
static bool s_GeShinyLook = false;
/* FORK-058: inside a PP7 draw taking the glint (G_NOOP 0x5E, item 4/5),
 * and inside a draw bracketed as never taking it (G_NOOP 0x61: sleeve, native hand) */
static bool s_GeGlint = false, s_GeGlintBlock = false;
/* FORK-058: the glint span's ADS blend (G_NOOP 0x62): at full ADS the glint keeps glint_ads of
 * its strength (default all of it) */
static float s_GeGlintAds = 0.0f;
/* FORK-058: the level's sky colour (G_NOOP 0x60), the reflection cube's empty space */
static uint8_t s_GeSkyRGB[3] = { 0, 0, 0 };
/* FORK-075: inside a long gun's own draw in the first-person depth layer
 * (G_NOOP 0x64, ads_hands.c): no depth compare, so the gun keeps the stock
 * unbuffered painter's order (its coplanar overlays always show), while its
 * depth writes stay for the generated arms drawn after it */
static bool s_GeGunPainter = false;
/* FORK-058: the current batch's glint triangles (15 floats per corner, gfx_glint.inl) */
static std::vector<float> s_GlintBuf;
/* FORK-066: inside a glass draw (G_NOOP 0x63, port_glass.c), its kind (port_glass.h), 0 = none;
 * its look, whether this frame's level cube exists, the overhead light in camera space,
 * and the current batch's glass triangles (18 floats per corner, gfx_glass.inl) */
static uint8_t s_GeGlass = 0;
static gfx_shiny::Glass s_GeGlassLook;
static bool s_GeGlassCube = false;
/* PERF(FORK-130): this span's level cube is owed and not built yet; the first
 * of its triangles to survive clipping and culling builds it (gfx_sp_tri1) */
static bool s_GeGlassCubeDue = false;
static float s_GeGlassLight[3] = { 0.0f, 1.0f, 0.0f };
static std::vector<float> s_GlassBuf;
/* This texture rect is an open-font glyph (FORK-050): the MSDF shader, no UV clamp. */
static bool s_RectMsdf = false;
/* port_fonts.c: the glyph being drawn comes from the player's own font file
 * (set << 8 | character, 0 = no). s_RectFontGlyph = the rect being drawn shows
 * it: linear, mipmapped, clamped to the picture's clear margin. */
static uint32_t s_GeFontGlyph = 0;
static float s_GeVtxScale = 1.0f;
static bool s_RectFontGlyph = false;
extern "C" { bool gfx_sampler_smooth = false; }   /* see gfx_rendering_api.h set_sampler_parameters */
/* options.c portHudScaleBegin (midas.ini hud_scale): G_NOOP tag 0x58 brackets
 * a HUD element, whose 2D rects then draw at half size about the pivot (U10.2),
 * as on a 640x480 canvas. 0x58FFFFFF ends the bracket. */
static bool s_GeHudBracket = false;
static float s_GeHudBracketPivotX = 0.f, s_GeHudBracketPivotY = 0.f;
/* bondwalk2.c portRectPreciseTag: G_NOOP tag 0x59 gives the NEXT rect sub-quarter
 * edge fractions (1/64 of a U10.2 unit: ulx, uly, lrx, lry) and no lr round-up,
 * so the crosshair is not snapped to the 10.2 grid. */
static bool s_GeRectFracPending = false, s_GeRectFracOn = false;
static float s_GeRectFrac[4];
static PortHudTextOffset s_GeTextPixelOffset = {0, 0};
/* FORK-028: the bottom-corner HUD element being drawn (G_NOOP 0x5F, gunfire.c),
 * its box so far, where each element last drew in full, how far this one drops,
 * and which bottom corners browser touch controls cover (port/web/touch.c) */
static uint8_t s_GeHudClearSlot = PORT_HUD_CLEAR_NONE;
static PortHudClearBox s_GeHudClearDrawing;
static PortHudClearBox s_GeHudClearDrawn[PORT_HUD_CLEAR_SLOTS];
static float s_GeHudClearDrop = 0.f;
static bool s_GeHudClearTouch[PORT_HUD_CLEAR_SIDES];
/* a wrap mode of our own, beside G_TX_WRAP / MIRROR / CLAMP: outside the
 * texture is TRANSPARENT (gfx_opengl.cpp maps it to GL_CLAMP_TO_BORDER) */
#define GE_TX_BORDER 0x10

static bool dropped_frame;

/* The triangle stream handed to draw_triangles. It is flushed when a state
 * change needs it, or when the next triangle might not fit: by CAPACITY, not by
 * a triangle count. (It used to flush every 256 triangles and assume at most 32
 * floats a vertex, which the widest layout below exceeds; a run of such
 * triangles could have written past the end.) */
#define BUF_VBO_VTX_FLOATS_MAX 56 /* widest vertex: 4 pos + 2 x (uv 2 + clamp 2) + fog 4 + pixfog 2 + sky q 1 + gray 4 + 7 inputs x 4 = 51 */
#define BUF_VBO_TRI_FLOATS_MAX (3 * BUF_VBO_VTX_FLOATS_MAX)
#define BUF_VBO_FLOATS (2048 * 3 * 32)
/* A ZMODE_DEC batch still ends every 256 triangles: the backends' decal clip
 * marks, draws and clears the stencil per batch, so its size is visible there. */
#define BUF_VBO_DECAL_TRIS 256
static float buf_vbo[BUF_VBO_FLOATS];
static size_t buf_vbo_len;
static size_t buf_vbo_num_tris;

static struct GfxWindowManagerAPI* gfx_wapi;
static struct GfxRenderingAPI* gfx_rapi;

static uintptr_t segmentPointers[16];

struct FBInfo {
    uint32_t orig_width, orig_height;
    uint32_t applied_width, applied_height;
    bool upscale, autoresize;
};

static bool fbActive = 0;
static std::map<int, FBInfo>::iterator active_fb;
static std::map<int, FBInfo> framebuffers;

static constexpr float clampf(const float x, const float min, const float max) {
    return (x < min) ? min : (x > max) ? max : x;
}

/* Title-bar phase split (see gfx_sdl3.cpp): microseconds spent inside
 * gfx_run - i.e. DL translation plus GL submission - and the number of
 * draw_triangles batches that took. Frame time minus this is the sim tick
 * plus display-list build. Two numbers instead of a full profiler. */
extern "C" {
    unsigned long long g_PortGfxRunUs = 0;
    unsigned int g_PortGfxDraws = 0;
    struct PortHwLoad g_PortHwLoadLast = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
}

static struct PortHwLoad g_PortHwLoad; /* the frame in progress (gfx_api.h) */
/* FORK-112: whether this frame's record gets the per-triangle fill estimate.
 * gfx_run asks once, before the frame's first triangle, so a record is whole
 * or has none; with nobody to read it the triangle path skips the arithmetic. */
extern "C" int portHwLoadWanted(void); /* frametiming.c */
static bool s_GeHwLoadFill = false;
/* The smaller and the larger of two floats by comparison: one instruction,
 * where fminf and fmaxf are calls into the C library in the 32-bit build.
 * They differ from those only for a NaN operand, and a NaN coordinate has
 * already made the triangle's area NaN whatever its bounding box is. */
static inline float ge_hw_lo(float a, float b) { return a < b ? a : b; }
static inline float ge_hw_hi(float a, float b) { return a > b ? a : b; }
/* FORK-077: inside the bullet-hole / scorch span (G_NOOP 0x65, explosion.c):
 * only those decals take the backend's two-sided decal window */
bool gfx_ge_dec_window = false;
/* FORK-110: inside Enemy X-Ray's span (G_NOOP 0x6A, port_wallhack_xray.c): 1 = the mark pass,
 * 2 = the ghost pass, 0 = outside it. The GL backend draws the span's batches (gfx_xray.inl) */
int gfx_ge_xray = 0;
/* FORK-086: inside a room's opaque list (G_NOOP 0x68, port_room_seams.c):
 * each opaque triangle also draws a backing copy, grown in its plane by
 * gfx_seam_amount() world units and pushed just behind the real surfaces,
 * which covers the level's seams (gfx_seam_grow.h) */
#include "gfx_seam_grow.h"
#include <unordered_map>
static bool s_GeRoomSeams = false;
/* FORK-101: Near Depth. While tag 0x69 is on (port_near_depth.c: Dam's
 * under-the-truck intro shot), each emitted vertex's clip z becomes
 * s z + (1 - s) w. That is affine in clip space, so it interpolates as
 * before; it keeps z > w exactly where it was (the far clip and its discard
 * hold), maps the near plane to depth 1 - 2s instead of -1, and so leaves
 * room in front of the near plane: surfaces closer than it keep their order
 * instead of all clamping to depth 0 under GL_DEPTH_CLAMP. Per-pixel fog,
 * which reads z / w, has its multiplier and offset adjusted to match. */
static float s_GeNearDepth = 1.0f;
static float gfx_near_depth_scale(void) {
    static float scale = -1.0f; /* GE_NEAR_DEPTH, 0.05 to 1; 1 = off */
    if (scale < 0.0f) {
        const char* e = getenv("GE_NEAR_DEPTH");
        scale = e != NULL ? (float) atof(e) : 0.2f;
        if (!(scale >= 0.05f) || scale > 1.0f) scale = 0.2f;
    }
    return scale;
}
/* Each room's edges, learned on its first draw: how many of its opaque
 * triangles have each edge (gfx_seam_edge_key). Only an edge one triangle has
 * grows, so the copy never overhangs a box's shared corner edges. Rooms are
 * forgotten when the tag names another stage. */
struct GfxSeamRoom {
    uint8_t state = 0; /* 0 unseen, 1 learning (this draw), 2 known */
    std::unordered_map<uint64_t, uint16_t> edges;
};
static std::vector<GfxSeamRoom> s_SeamRooms(1024);
static int s_SeamRoom = 0, s_SeamStage = -1;
/* the draws that take a backing copy: depth-tested, opaque, not a decal and
 * not a cutout (a copy behind a fence would double its pattern). The rooms'
 * opaque lists use the 1-minus-alpha blender, but with ALPHA_CVG_SEL and A_IN
 * their alpha is pixel coverage, which the renderer draws opaque. */
static bool gfx_seam_mode_ok(uint32_t oml) {
    const bool cvg_opaque = (oml & ALPHA_CVG_SEL) != 0 && (oml & CVG_X_ALPHA) == 0 && ((oml >> 24) & 3) == G_BL_A_IN;
    const bool blend = (oml & (3 << 20)) == (G_BL_CLR_MEM << 20) && (oml & (3 << 16)) == (G_BL_1MA << 16) && !cvg_opaque;
    const bool cutout = (oml & CVG_X_ALPHA) != 0 || (oml & (3U << G_MDSFT_ALPHACOMPARE)) == G_AC_THRESHOLD;
    return (oml & Z_CMP) != 0 && (oml & ZMODE_DEC) != ZMODE_DEC && !blend && !cutout;
}
static float gfx_seam_amount(void) {
    static float amount = -1.0f; /* world units; GE_SEAM_GROW overrides, 0 = off */
    if (amount < 0.0f) {
        const char* e = getenv("GE_SEAM_GROW");
        amount = e != NULL ? (float) atof(e) : 2.0f;
        if (!(amount >= 0.0f) || amount > 16.0f) amount = 2.0f;
    }
    return amount;
}
/* The fill estimate (six divides and a bounding-box clip per triangle) has two
 * readers: tickhz=hw pacing (frametiming.c portHwPaceFields) and the GE_HWCAL
 * demo log (ramromreplay.c). gfx_run latches whether either is on; the cheap
 * counters (tris, loads, lbytes, cmds, draws) are always kept. */
extern "C" int portTickHwPaceWanted(void);
static bool ge_hw_fill_wanted = true;
static void gfx_flush(void);
/* rendering_state.depth_mode carries zmode >> 6 above its four flag bits */
static inline bool gfx_buf_decal_state(void) {
    return (rendering_state.depth_mode & 0x70) == (ZMODE_DEC >> 6);
}
/* A triangle of `nfloats` is about to be appended: make room for it. */
static inline void gfx_buf_reserve(size_t nfloats) {
    if (buf_vbo_len + nfloats > BUF_VBO_FLOATS || (buf_vbo_num_tris + 1 >= BUF_VBO_DECAL_TRIS && gfx_buf_decal_state())) {
        gfx_flush();
    }
}
/* A triangle was appended (buf_vbo_len already covers it): count it, and
 * flush if another of any layout might not fit. */
static inline void gfx_buf_tri_done(void) {
    ++buf_vbo_num_tris;
    if (buf_vbo_len + BUF_VBO_TRI_FLOATS_MAX > BUF_VBO_FLOATS || (buf_vbo_num_tris >= BUF_VBO_DECAL_TRIS && gfx_buf_decal_state())) {
        gfx_flush();
    }
}
/* solid-core XLU, direct cut-outs (gfx_dxlu.inl): the pending batch is drawn
 * as alpha-tested, depth-written geometry; its flush ends the regime */
static bool ge_direct_on;
static void gfx_direct_end(void);
static void gfx_flush(void) {
    if (buf_vbo_len > 0 && gfx_ge_sub_hidden) {   /* G_SUBSCREEN_EXT 0x4000: a pass drawn nowhere */
        buf_vbo_len = 0;
        buf_vbo_num_tris = 0;
        if (ge_direct_on) {
            gfx_direct_end();
        }
        return;
    }
    if (buf_vbo_len > 0) {
        roc_stat_draw_origin[ge_flush_origin & 15u]++;
        if (s_GeShinyBloom || s_GeShinyEnv) { /* FORK-058: glow from / screen texture for reflection batches */
            gfx_rapi->bloom_mark(rendering_state.textures[0] != nullptr && rendering_state.textures[0]->first.shiny);
        }
        gfx_rapi->draw_triangles(buf_vbo, buf_vbo_len, buf_vbo_num_tris);
        if (!s_GlintBuf.empty()) { /* FORK-058: the Gun Glint over its metal */
            if (gfx_rapi->glint_draw) gfx_rapi->glint_draw(s_GlintBuf.data(), s_GlintBuf.size() / 15);
            s_GlintBuf.clear();
        }
        if (!s_GlassBuf.empty()) { /* FORK-066: the level's reflection over glass */
            if (gfx_rapi->glass_draw) gfx_rapi->glass_draw(s_GlassBuf.data(), s_GlassBuf.size() / 18, s_GeGlassCube,
                                                          s_GeGlassLook.split);
            s_GlassBuf.clear();
        }
        buf_vbo_len = 0;
        buf_vbo_num_tris = 0;
        g_PortGfxDraws++;
    }
    if (ge_direct_on) {
        gfx_direct_end();
    }
}

/* The GPU was reset under us (Xbox output mode switch): every cached
 * assumption about what it holds is void. */
extern "C" void gfx_ge_gpu_reset_c(void) {
    buf_vbo_len = 0;
    buf_vbo_num_tris = 0;
    rendering_state = {};
    rendering_state.shader_program = nullptr;
    rendering_state.depth_mode = 0xFF; /* no valid encoding: the next triangle re-sends */
    rdp.textures_changed[0] = rdp.textures_changed[1] = true;
    rdp.viewport_or_scissor_changed = true;
    ge_state_serial++;
}
