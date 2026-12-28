/* gfx_rect.inl - fill and texture rectangles and their 2D pinning. Part of
 * gfx_pc.cpp's translation unit. */

extern "C" uint32_t gfx_real_window_width;

/* FORK-028: whether browser touch controls cover a bottom corner (port/web/touch.c).
 * Leaving forgets where that corner's elements drew. */
extern "C" void gfx_hud_touch_corner(int side, int covered) {
    if (side < 0 || side >= PORT_HUD_CLEAR_SIDES) return;
    s_GeHudClearTouch[side] = covered != 0;
    if (covered) return;
    for (int slot = PORT_HUD_CLEAR_NONE + 1; slot < PORT_HUD_CLEAR_SLOTS; slot++) {
        if (portHudClearSide(slot) == side) s_GeHudClearDrawn[slot] = PortHudClearBox{};
    }
}

/* Where a corner's elements last drew, as canvas fractions (left, right, top,
 * bottom); 0 before any has drawn under touch controls. */
extern "C" int gfx_hud_touch_ammo_box(int side, float out[4]) {
    PortHudClearBox box{};
    for (int slot = PORT_HUD_CLEAR_NONE + 1; slot < PORT_HUD_CLEAR_SLOTS; slot++) {
        const PortHudClearBox drawn = s_GeHudClearDrawn[slot];
        if (portHudClearSide(slot) == side && drawn.valid) box = portHudClearUnion(box, drawn.x0, drawn.x1, drawn.y0, drawn.y1);
    }
    return portHudClearToCanvas(box, (float) gfx_real_window_width, (float) gfx_current_game_window_viewport.x,
                                (float) gfx_current_window_dimensions.width, out);
}

/* Opens a bottom-corner element's bracket, or closes it with 0, keeping a
 * completed box: a frame read between draws never sees half an element. */
static void gfx_hud_clear_begin(uint32_t slot) {
    if (s_GeHudClearSlot != PORT_HUD_CLEAR_NONE && s_GeHudClearDrawing.valid) {
        s_GeHudClearDrawn[s_GeHudClearSlot] = s_GeHudClearDrawing;
    }
    s_GeHudClearSlot = slot < PORT_HUD_CLEAR_SLOTS ? (uint8_t) slot : PORT_HUD_CLEAR_NONE;
    s_GeHudClearDrawing = PortHudClearBox{};
    s_GeHudClearDrop = 0.f;
    if (s_GeHudClearSlot == PORT_HUD_CLEAR_NONE || !s_GeHudClearTouch[portHudClearSide(s_GeHudClearSlot)]) return;
    /* native pixels to NDC; HUD Scale draws the bracket at half size */
    /* UPS-002: the fork's s_GeHudScale; upstream took that name for G_HUDSCALE_EXT's factor */
    s_GeHudClearDrop = PORT_HUD_CLEAR_DROP / HALF_SCREEN_HEIGHT * (s_GeHudBracket ? 0.5f : 1.0f);
}

/* PERF(FORK-130): an outlined glyph is one rectangle drawn again at every
 * step round a ring (32 copies at 1280x960, 72 at 2160p), and each copy went
 * through gfx_sp_tri1 twice; in play those copies were 42 to 68% of every
 * triangle drawn. The copies differ only in where they are, so the first
 * copy's two triangles are kept as written to the vertex buffer and each
 * further copy is that block with its six positions put in. GE_TEXT_RING=0
 * sends every copy through gfx_sp_tri1 as before; GE_TEXT_RING=check does
 * that too and counts the copies whose floats the short way would have
 * written differently. 0 = as before, 1 = copies, 2 = as before and counted */
static int gfx_text_ring_mode(void) {
    static int mode = -1;
    if (mode < 0) {
        const char* e = getenv("GE_TEXT_RING");
        mode = e == NULL ? 1 : e[0] == '0' ? 0 : strcmp(e, "check") == 0 ? 2 : 1;
    }
    return mode;
}

/* the first copy's two triangles, as gfx_sp_tri1 left them in buf_vbo */
struct GfxTextRing {
    float tri[2][3 * 32];
    size_t nf;   /* floats a triangle; 0 while there is nothing to copy */
    bool flip_y;
};

/* what buf_vbo held before a copy's two triangles, to tell what they added */
struct GfxTextRingMark {
    size_t len, tris, glint, glass;
};

static GfxTextRingMark gfx_text_ring_mark(void) {
    return { buf_vbo_len, buf_vbo_num_tris, s_GlintBuf.size(), s_GlassBuf.size() };
}

/* one copy's two triangles from the kept block: ul ll ur, then ll lr ur, as
 * gfx_draw_rectangle asks gfx_sp_tri1 for them */
static void gfx_text_ring_write(const GfxTextRing& ring, const struct LoadedVertex* const corner[6], int t, float* dst) {
    const size_t stride = ring.nf / 3;
    memcpy(dst, ring.tri[t], ring.nf * sizeof(float));
    for (int i = 0; i < 3; i++) {
        dst[i * stride] = corner[t * 3 + i]->x;
        dst[i * stride + 1] = ring.flip_y ? -corner[t * 3 + i]->y : corner[t * 3 + i]->y;
    }
}

/* Keeps the first copy if gfx_sp_tri1 wrote exactly its two triangles, one
 * after the other, to buf_vbo and nowhere else: `before` and `mid` are the
 * marks from before the first and the second. Anything else (a triangle kept
 * for the sorted translucent pass, a full buffer, a room being recorded, a
 * glint or glass corner) leaves nf at 0 and the glyph goes the long way. */
static void gfx_text_ring_keep(GfxTextRing& ring, const GfxTextRingMark& before, const GfxTextRingMark& mid,
                               const struct LoadedVertex* const corner[6]) {
    ring.nf = 0;
    if (roc_capturing != nullptr || buf_vbo_len <= mid.len || buf_vbo_num_tris != mid.tris + 1 || mid.tris < 1) {
        return;
    }
    const size_t nf = buf_vbo_len - mid.len;
    const bool appended = mid.tris == before.tris + 1 && mid.len == before.len + nf;
    const bool flushed_first = mid.tris == 1 && mid.len == nf;
    if (nf % 3 != 0 || nf < 3 * 4 || nf > 3 * 32 || (!appended && !flushed_first)) {
        return;
    }
    const size_t glint = appended ? before.glint : 0, glass = appended ? before.glass : 0;
    if (s_GlintBuf.size() != glint || s_GlassBuf.size() != glass) {
        return;
    }
    GfxTextRing kept;
    kept.nf = nf;
    kept.flip_y = gfx_rapi->get_clip_parameters().invert_y;
    memcpy(kept.tri[0], buf_vbo + mid.len - nf, nf * sizeof(float));
    memcpy(kept.tri[1], buf_vbo + mid.len, nf * sizeof(float));
    float again[3 * 32];
    for (int t = 0; t < 2; t++) {
        gfx_text_ring_write(kept, corner, t, again);
        if (memcmp(again, kept.tri[t], nf * sizeof(float)) != 0) {
            return; /* the positions are not where this expects them */
        }
    }
    ring = kept;
}

static void gfx_text_ring_copy(const GfxTextRing& ring, const struct LoadedVertex* const corner[6]) {
    for (int t = 0; t < 2; t++) {
        gfx_text_ring_write(ring, corner, t, buf_vbo + buf_vbo_len);
        buf_vbo_len += ring.nf;
        ge_flush_origin = 1u;
        roc_stat_tri_origin[1]++;
        ge_tris_submitted++;
        ge_tris_drawn++;
        gfx_buf_tri_done(); /* UPS-002: upstream's count-and-flush, where the fork counted to MAX_BUFFERED */
    }
}

/* GE_TEXT_RING=check: a copy gfx_sp_tri1 has just written, against the
 * floats the short way would have written. One line every 200,000 copies,
 * and the first 20 that differ. */
static void gfx_text_ring_checked(const GfxTextRing& ring, const GfxTextRingMark& before,
                                  const struct LoadedVertex* const corner[6]) {
    static unsigned long long checked, differ, apart;
    if (buf_vbo_num_tris != before.tris + 2 || buf_vbo_len != before.len + 2 * ring.nf) {
        apart++; /* the buffer filled and was drawn between the two: nothing to hold them against */
        return;
    }
    float want[3 * 32];
    bool same = true;
    for (int t = 0; t < 2; t++) {
        gfx_text_ring_write(ring, corner, t, want);
        same = same && memcmp(want, buf_vbo + before.len + t * ring.nf, ring.nf * sizeof(float)) == 0;
    }
    checked++;
    if (!same && ++differ <= 20) {
        printf("ge: textring: MISMATCH: an outline copy's triangles differ from the kept block with its positions\n");
        fflush(stdout);
    }
    if ((checked % 200000ull) == 0) {
        printf("ge: textring: %llu outline copies written both ways, %llu mismatches, %llu not compared\n", checked,
               differ, apart);
        fflush(stdout);
    }
}

static void gfx_draw_rectangle(int32_t ulx, int32_t uly, int32_t lrx, int32_t lry) {
    uint32_t saved_other_mode_h = rdp.other_mode_h;
    uint32_t cycle_type = (rdp.other_mode_h & (3U << G_MDSFT_CYCLETYPE));

    if (cycle_type == G_CYC_COPY) {
        rdp.other_mode_h = (rdp.other_mode_h & ~(3U << G_MDSFT_TEXTFILT)) | G_TF_POINT;
    }

    ulx += rdp.subpixel_ofs_x + s_RectShiftX;   /* G_RECTSHIFT_EXT */
    lrx += rdp.subpixel_ofs_x + s_RectShiftX;
    uly += rdp.subpixel_ofs_y + s_RectShiftY;
    lry += rdp.subpixel_ofs_y + s_RectShiftY;

    // U10.2 coordinates
    float ulxf = ulx;
    float ulyf = uly;
    float lrxf = lrx;
    float lryf = lry;

    if (s_GeRectFracOn) {
        ulxf += s_GeRectFrac[0];
        ulyf += s_GeRectFrac[1];
        lrxf += s_GeRectFrac[2];
        lryf += s_GeRectFrac[3];
    }
    if (s_GeHudBracket) {
        ulxf = s_GeHudBracketPivotX + (ulxf - s_GeHudBracketPivotX) * 0.5f;
        ulyf = s_GeHudBracketPivotY + (ulyf - s_GeHudBracketPivotY) * 0.5f;
        lrxf = s_GeHudBracketPivotX + (lrxf - s_GeHudBracketPivotX) * 0.5f;
        lryf = s_GeHudBracketPivotY + (lryf - s_GeHudBracketPivotY) * 0.5f;
    }

    ulxf = ulxf / (4.0f * HALF_SCREEN_WIDTH) - 1.0f;
    ulyf = -(ulyf / (4.0f * HALF_SCREEN_HEIGHT)) + 1.0f;
    lrxf = lrxf / (4.0f * HALF_SCREEN_WIDTH) - 1.0f;
    lryf = -(lryf / (4.0f * HALF_SCREEN_HEIGHT)) + 1.0f;

    ulxf = gfx_adjust_x_for_aspect_ratio(ulxf);
    lrxf = gfx_adjust_x_for_aspect_ratio(lrxf);

    if (s_GeHudClearSlot != PORT_HUD_CLEAR_NONE && s_GeHudClearTouch[portHudClearSide(s_GeHudClearSlot)]) {
        ulyf -= s_GeHudClearDrop;
        lryf -= s_GeHudClearDrop;
        s_GeHudClearDrawing = portHudClearUnion(s_GeHudClearDrawing, ulxf, lrxf, lryf, ulyf);
    }

    if (s_GeTextGlyphs) {
        const float dx = portHudTextOffsetNdc(s_GeTextPixelOffset.x, gfx_current_dimensions.width);
        const float dy = portHudTextOffsetNdc(s_GeTextPixelOffset.y, gfx_current_dimensions.height);
        ulxf += dx; lrxf += dx;
        ulyf -= dy; lryf -= dy;
    }

    /* textrelated.c PORT_TEXT_OUTLINE: an outline glyph is repeated around the
     * square one native pixel out, at most a framebuffer pixel apart. Its union
     * is the glyph grown by that square, as Rare's eight copies were at 320x240;
     * a whole native pixel apart, upscaled, they notch diagonal strokes. */
    float ring[2][256];
    int ring_n = 0;
    if (s_GeTextGlyphs && s_GeTextOutline) {
        const float native = s_GeHudBracket ? 0.5f : 1.0f; /* UPS-002: the fork's s_GeHudScale, renamed upstream */
        const float rx = fabsf(gfx_adjust_x_for_aspect_ratio(native / HALF_SCREEN_WIDTH) - gfx_adjust_x_for_aspect_ratio(0.0f));
        const float ry = native / HALF_SCREEN_HEIGHT;
        const int nx = std::clamp((int) ceilf(rx * gfx_current_dimensions.width * 0.5f - 0.01f), 1, 31);
        const int ny = std::clamp((int) ceilf(ry * gfx_current_dimensions.height * 0.5f - 0.01f), 1, 31);
        for (int i = -nx; i <= nx; i++) {
            for (int side = -1; side <= 1; side += 2) {
                ring[0][ring_n] = rx * i / nx;
                ring[1][ring_n++] = ry * side;
            }
        }
        for (int j = 1 - ny; j < ny; j++) {
            for (int side = -1; side <= 1; side += 2) {
                ring[0][ring_n] = rx * side;
                ring[1][ring_n++] = ry * j / ny;
            }
        }
    } else {
        ring[0][0] = ring[1][0] = 0.0f;
        ring_n = 1;
    }

    struct LoadedVertex* ul = &rsp.loaded_vertices[MAX_VERTICES + 0];
    struct LoadedVertex* ll = &rsp.loaded_vertices[MAX_VERTICES + 1];
    struct LoadedVertex* lr = &rsp.loaded_vertices[MAX_VERTICES + 2];
    struct LoadedVertex* ur = &rsp.loaded_vertices[MAX_VERTICES + 3];

    const float rectz = s_RectDepthOn ? s_RectDepthZ : -1.0f;   /* G_RECTDEPTH_EXT */

    ul->z = ll->z = lr->z = ur->z = rectz;
    ul->w = ll->w = lr->w = ur->w = 1.0f;

    // The coordinates for texture rectangle shall bypass the viewport setting
    struct XYWidthHeight default_viewport = { 0, (int16_t)SCREEN_HEIGHT, (uint32_t)SCREEN_WIDTH, (uint32_t)SCREEN_HEIGHT };
    struct XYWidthHeight viewport_saved = rdp.viewport;
    uint32_t geometry_mode_saved = rsp.geometry_mode;

    gfx_adjust_viewport_or_scissor(&default_viewport);

    rdp.viewport = default_viewport;
    rdp.viewport_or_scissor_changed = true;
    rsp.geometry_mode = 0;

    s_DrawingRect = true;
    /* PERF(FORK-130): the ring's copies after the first are written from the
     * first (gfx_text_ring_mode; GE_TEXT_RING=0 for the path as it was) */
    const int ring_mode = ring_n > 1 ? gfx_text_ring_mode() : 0;
    const struct LoadedVertex* const ring_corner[6] = { ul, ll, ur, ll, lr, ur };
    GfxTextRing ring_kept;
    ring_kept.nf = 0;
    for (int k = 0; k < ring_n; k++) {
        ul->x = ll->x = ulxf + ring[0][k];
        lr->x = ur->x = lrxf + ring[0][k];
        ul->y = ur->y = ulyf + ring[1][k];
        ll->y = lr->y = lryf + ring[1][k];
        if (ring_mode == 1 && ring_kept.nf != 0) {
            gfx_text_ring_copy(ring_kept, ring_corner);
            continue;
        }
        const GfxTextRingMark before = ring_mode != 0 ? gfx_text_ring_mark() : GfxTextRingMark{};
        gfx_sp_tri1(MAX_VERTICES + 0, MAX_VERTICES + 1, MAX_VERTICES + 3, true);
        const GfxTextRingMark mid = ring_mode != 0 ? gfx_text_ring_mark() : GfxTextRingMark{};
        gfx_sp_tri1(MAX_VERTICES + 1, MAX_VERTICES + 2, MAX_VERTICES + 3, true);
        if (ring_mode != 0 && k == 0) {
            gfx_text_ring_keep(ring_kept, before, mid, ring_corner);
        } else if (ring_mode == 2 && ring_kept.nf != 0) {
            gfx_text_ring_checked(ring_kept, before, ring_corner);
        }
    }
    s_DrawingRect = false;

    rsp.geometry_mode = geometry_mode_saved;
    rdp.viewport = viewport_saved;
    rdp.viewport_or_scissor_changed = true;

    if (cycle_type == G_CYC_COPY) {
        rdp.other_mode_h = saved_other_mode_h;
    }
}

/* Shared screen-space line/curve renderer. Shape 0 is the hit marker, 1 the
 * small cross, 2 GE's ring target, 3 a directional damage arc, 4 a weapon
 * image, 5 a flat fill, 7 a filled or outlined ellipse, 8 the small cross
 * in dashes marching outward (FORK-069: an impact out of sight), 9 the
 * Sprint Indicator's two chevrons (FORK-006), 10 and 11 the Mission
 * Status Mark's circled check and circled cross (FORK-147) and 12 and 13
 * the dark outlines under them. */
static void gfx_ge_vector_overlay(float x, float y, uint32_t rgba, int shape = 0,
                                  float size_x = 1, float size_y = 1, float start = 0, float end = 0) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(size_x) || !std::isfinite(size_y)
        || !std::isfinite(start) || !std::isfinite(end) || !(rgba & 0xffu) || size_x <= 0 || size_y <= 0) return;
    gfx_flush();
    const auto saved_viewport = rdp.viewport;
    const auto saved_geometry = rsp.geometry_mode;
    const auto saved_high = rdp.other_mode_h, saved_low = rdp.other_mode_l;
    const auto saved_combine = rdp.combine_mode;
    const auto saved_force_center = s_GeAspectForceCenter;
    const bool saved_rect = s_DrawingRect, saved_glyphs = s_GeTextGlyphs;
    LoadedVertex saved_vertices[4];
    memcpy(saved_vertices, &rsp.loaded_vertices[MAX_VERTICES], sizeof(saved_vertices));

    s_GeAspectForceCenter = gfx_ge_aspect_pin != 0;
    gfx_update_aspect_mode();
    XYWidthHeight viewport = {0, (int16_t)SCREEN_HEIGHT, (uint32_t)SCREEN_WIDTH, (uint32_t)SCREEN_HEIGHT};
    gfx_adjust_viewport_or_scissor(&viewport);
    rdp.viewport = viewport;
    rdp.viewport_or_scissor_changed = true;
    rsp.geometry_mode = 0;
    rdp.other_mode_h = (saved_high & ~(3u << G_MDSFT_CYCLETYPE)) | G_CYC_1CYCLE;
    rdp.other_mode_l = G_RM_XLU_SURF | G_RM_XLU_SURF2;
    gfx_dp_set_combine_mode(color_comb(0, 0, 0, G_CCMUX_SHADE), alpha_comb(0, 0, 0, G_ACMUX_SHADE), 0, 0);
    s_DrawingRect = true;
    s_GeTextGlyphs = false;
    ge_state_serial++;

    const float scale = std::max(0.01f, (float)gfx_current_dimensions.height / SCREEN_HEIGHT);
    /* Work in actual raster pixels for equal stroke width and edge softness
     * under both the pinned HUD and full-width mouse-aim mapping. */
    const float scale_x = std::max(0.01f, std::abs(gfx_adjust_x_for_aspect_ratio(1)-gfx_adjust_x_for_aspect_ratio(0))
                                  * (float)gfx_current_dimensions.width / SCREEN_WIDTH);
    const float marker_size = shape == 1 || shape == 2 || shape == 8 || shape == 9 ? size_y : 1.0f;
    /* The ring target's stroke is Visual Reticle Weight and the small cross's is Always Crosshair
     * Weight (FORK-010), in native units in `end`; a command without one draws the ring at one and
     * the cross at 0.30, the other shapes' weight, which is a hairline on a large screen. */
    const float set_weight = (shape == 1 || shape == 2) && end > 0 ? std::clamp(end, 0.1f, 3.0f) : shape == 2 ? 1.00f : 0.30f;
    /* The Mission Status Mark's shapes (FORK-147). Its dark outline, 12 and 13, reaches 7/18 of the
     * stroke's width past each edge of the coloured shape: 0.35 native units for a stroke of 0.9. */
    const bool mark = shape >= 10 && shape <= 13;
    const float mark_grow = shape == 12 || shape == 13 ? size_y * scale * (7.0f/18.0f) : 0.0f;
    const float half_width = std::max(1.0f, (shape == 3 ? 0.50f : shape == 1 || shape == 2 ? set_weight
                                             : mark ? size_y : 0.30f) * scale * marker_size) * 0.5f + mark_grow;
    /* The soft edge, in raster pixels. The Mission Status Mark's (FORK-147) grows with its stroke,
     * half a pixel and a quarter of the half width: 0.7 stepped where its colour meets the dark
     * stroke under it, and that wider stroke fades out as a shadow does. */
    const float feather = mark ? std::clamp(0.5f + 0.25f*half_width, 0.7f, 1.6f) : 0.7f;
    const RGBA color = {(uint8_t)(rgba >> 24), (uint8_t)(rgba >> 16), (uint8_t)(rgba >> 8), (uint8_t)rgba};
    /* Visual Reticle Shading (FORK-010): the ring target and the small cross lit from above and a
     * little to the right, as the original cursor image is drawn. A stroke's lit edge is its colour
     * with a pink glint and its far edge is darker; `start` carries the choice as nine, over the
     * ring's arm ends. A stroke under 4 raster pixels cannot show two edges, so it fades to that
     * image's average red, which it is by 2. */
    const int vector_code = shape == 1 || shape == 2 ? std::clamp((int)start, 0, 17) : 0;
    const bool shading = vector_code >= 9;
    const float shade_full = shading ? std::clamp(half_width - 1.0f, 0.0f, 1.0f) : 0.0f;
    const bool shaded = shade_full > 0;
    /* The two edges blend over the middle half of the stroke, as the image's two rows of texels
     * do when it is enlarged. */
    const float shade_blend = std::max(half_width * 0.5f, 0.35f);
    RGBA paint = color;
    /* `lit` is 1 at the lit edge and 0 at the far one, `facing` how squarely the stroke's side
     * faces the light, `glint` the highlight's strength there. */
    auto shade = [&](float lit, float facing, float glint) {
        const float mul = 1.0f - 0.33f * facing * (1.0f - lit);
        const float white = std::clamp(0.5f * facing*facing*facing*facing * glint * lit, 0.0f, 1.0f);
        auto channel = [&](uint8_t c) {
            const float full = c * mul + (255.0f - c * mul) * white;
            const float average = c * 0.906f + (255.0f - c * 0.906f) * 0.08f;
            return (uint8_t)std::lround(average + (full - average) * shade_full);
        };
        paint = {channel(color.r), channel(color.g), channel(color.b), color.a};
    };
    auto shade_lit = [&](float lit_side, float across) {
        return std::clamp(0.5f + 0.5f * lit_side * across / shade_blend, 0.0f, 1.0f);
    };
    if (shading) shade(0, 0, 0);
    auto vertex_at = [&](int index, float px, float py, float alpha) {
        auto &vertex = rsp.loaded_vertices[MAX_VERTICES+index];
        vertex = {};
        vertex.x = gfx_adjust_x_for_aspect_ratio((px / scale_x) / HALF_SCREEN_WIDTH - 1.0f);
        vertex.y = 1.0f - (py / scale) / HALF_SCREEN_HEIGHT;
        vertex.z = -1.0f;
        vertex.w = 1.0f;
        vertex.color = paint;
        vertex.color.a = (uint8_t)(color.a * alpha);
    };
    auto quad = [&]() {
        gfx_sp_tri1(MAX_VERTICES, MAX_VERTICES+1, MAX_VERTICES+2, true);
        gfx_sp_tri1(MAX_VERTICES, MAX_VERTICES+2, MAX_VERTICES+3, true);
    };
    auto line = [&](float x0, float y0, float x1, float y1) {
        x0 *= scale_x; x1 *= scale_x; y0 *= scale; y1 *= scale;
        const float length = std::hypot(x1-x0, y1-y0);
        if (length < 0.001f) return;
        const float dx = (x1-x0)/length, dy = (y1-y0)/length;
        const float along[4] = {-feather, 0, length, length+feather};
        const float across[4] = {-half_width-feather, -half_width, half_width, half_width+feather};
        for (int u = 0; u < 3; u++) for (int v = 0; v < 3; v++) {
            const int corners[4][2] = {{u,v}, {u+1,v}, {u+1,v+1}, {u,v+1}};
            for (int k = 0; k < 4; k++) {
                const int a = corners[k][0], b = corners[k][1];
                vertex_at(k, x0+dx*along[a]-dy*across[b], y0+dy*along[a]+dx*across[b],
                          a == 0 || a == 3 || b == 0 || b == 3 ? 0 : 1);
            }
            quad();
        }
    };
    auto arc = [&](float rx, float ry, float angle0, float angle1, bool closed) {
        const float radius_x = rx*scale_x, radius_y = ry*scale;
        const float span = angle1-angle0;
        const int steps = std::clamp((int)std::ceil(std::abs(span)*std::max(radius_x,radius_y)/4), closed ? 24 : 4, 256);
        const float radial4[6] = {-half_width-feather, -half_width, half_width, half_width+feather, 0, 0};
        const float radial6[6] = {-half_width-feather, -half_width, -shade_blend, shade_blend, half_width, half_width+feather};
        const float *radial = shaded ? radial6 : radial4;
        const int stations = shaded ? 6 : 4;
        const float cap = feather / std::max(radius_x, radius_y);
        const int count = steps + (closed ? 0 : 2);
        auto sample = [&](int n, int r, int vertex) {
            const float t = closed ? angle0+span*n/steps
                : n == 0 ? angle0-cap : n == count ? angle1+cap : angle0+span*(n-1)/steps;
            const float ct = std::cos(t), st = std::sin(t);
            float nx = ct/radius_x, ny = st/radius_y;
            const float norm = std::hypot(nx, ny); nx /= norm; ny /= norm;
            if (shaded) {
                const float toward = nx*0.5f - ny*0.866f; /* the light is 60 degrees up on the right */
                shade(shade_lit(toward >= 0 ? 1.0f : -1.0f, radial[r]), std::abs(toward), 1.0f);
            }
            vertex_at(vertex, x*scale_x+ct*radius_x+nx*radial[r], y*scale+st*radius_y+ny*radial[r],
                      r == 0 || r == stations-1 || (!closed && (n == 0 || n == count)) ? 0 : 1);
        };
        for (int n = 0; n < count; n++) for (int r = 0; r < stations-1; r++) {
            sample(n,r,0); sample(n+1,r,1); sample(n+1,r+1,2); sample(n,r+1,3); quad();
        }
    };
    /* One of the ring target's four arms, from its end by the centre gap to its end past the ring
     * (FORK-010). Each end is flat (0), round (1) or pointed (2). A round end's half disc and a
     * point's taper lie inside the arm's length, so the arm reaches no further than a flat one.
     * `ring_at` is where the ring crosses it, in raster pixels from its first end: the arm leaves
     * the ring's stroke out, so nothing there is drawn twice and seen darker. It runs a tenth of
     * a pixel into the stroke's solid part, under the ring's soft edge: stopping short of that
     * edge left pixels there that only the edge covered, a dim spot that came and went as the
     * reticle moved. Zero is no ring. */
    auto arm = [&](float x0, float y0, float x1, float y1, int cap0, int cap1, float ring_at) {
        x0 *= scale_x; x1 *= scale_x; y0 *= scale; y1 *= scale;
        const float length = std::hypot(x1-x0, y1-y0);
        if (length < 0.001f) return;
        const float dx = (x1-x0)/length, dy = (y1-y0)/length;
        const float h = half_width, f = feather;
        /* Which side of the arm faces the light, and how squarely; the glint grows toward it. */
        const float toward = -dy*0.5f - dx*0.866f, lit_side = toward >= 0 ? 1.0f : -1.0f;
        const float reach_x = (shape == 2 ? 14.5f : 7.0f) * size_x * scale_x, reach_y = (shape == 2 ? 14.5f : 7.0f) * size_y * scale;
        auto pt = [&](int index, float along, float across, float alpha) {
            const float px = x0+dx*along-dy*across, py = y0+dy*along+dx*across;
            if (shaded) shade(shade_lit(lit_side, across), std::abs(toward),
                              std::max(0.0f, 1.0f + 0.7f * ((px - x*scale_x) / reach_x - (py - y*scale) / reach_y)));
            vertex_at(index, px, py, alpha);
        };
        auto tri = [&]() { gfx_sp_tri1(MAX_VERTICES, MAX_VERTICES+1, MAX_VERTICES+2, true); };
        const bool holed = ring_at > 0;
        const float hole0 = ring_at - h + 0.1f, hole1 = ring_at + h - 0.1f;
        /* A point tapers over three stroke widths, and both ends together over no more than the arm;
         * an outer point starts no nearer the centre than the ring's outer edge. */
        const float taper0 = std::min(6.0f*h, length*0.4f);
        const float taper1 = holed ? std::min(taper0, std::max(0.0f, length - hole1)) : taper0;
        const float round = std::min(h, length*0.4f);
        const float a0 = cap0 == 1 ? round : cap0 == 2 ? taper0 : 0.0f;
        const float a1 = length - (cap1 == 1 ? round : cap1 == 2 ? taper1 : 0.0f);
        const float across4[6] = {-h-f, -h, h, h+f, 0, 0}, across6[6] = {-h-f, -h, -shade_blend, shade_blend, h, h+f};
        const float edge4[6] = {0, 1, 1, 0, 0, 0}, edge6[6] = {0, 1, 1, 1, 1, 0};
        const float *across = shaded ? across6 : across4, *edge = shaded ? edge6 : edge4;
        const int stations = shaded ? 6 : 4;
        auto body = [&](float from, float to) {
            if (to - from < 0.01f) return;
            for (int v = 0; v < stations-1; v++) {
                pt(0, from, across[v], edge[v]); pt(1, to, across[v], edge[v]);
                pt(2, to, across[v+1], edge[v+1]); pt(3, from, across[v+1], edge[v+1]); quad();
            }
        };
        if (holed) { body(a0, std::min(hole0, a1)); body(std::max(hole1, a0), a1); }
        else body(a0, a1);
        for (int end = 0; end < 2; end++) {
            const float s = end == 0 ? -1.0f : 1.0f, base = end == 0 ? a0 : a1;
            const float taper = end == 0 ? taper0 : taper1;
            const int cap = end == 0 ? cap0 : cap1;
            if (cap == 1) {
                /* A half disc: a segment every 2 raster pixels of its edge, 4 to 12 of them. */
                const int n = std::clamp((int)std::ceil(1.5708f*h), 4, 12);
                for (int i = 0; i < n; i++) {
                    const float t0 = -1.57079632679f + 3.14159265359f*i/n, t1 = -1.57079632679f + 3.14159265359f*(i+1)/n;
                    const float c0 = std::cos(t0), s0 = std::sin(t0), c1 = std::cos(t1), s1 = std::sin(t1);
                    pt(0, base, 0, 1); pt(1, base+s*h*c0, h*s0, 1); pt(2, base+s*h*c1, h*s1, 1); tri();
                    pt(0, base+s*h*c0, h*s0, 1); pt(1, base+s*h*c1, h*s1, 1);
                    pt(2, base+s*(h+f)*c1, (h+f)*s1, 0); pt(3, base+s*(h+f)*c0, (h+f)*s0, 0); quad();
                }
            } else if (cap == 2) {
                const float tip = base + s*taper;
                const float miter = std::min(f*std::hypot(h, taper)/h, 4.0f*f);
                for (int v = 1; v < stations-2; v++) {
                    pt(0, base, across[v], 1); pt(1, base, across[v+1], 1); pt(2, tip, 0, 1); tri();
                }
                for (float side : {-1.0f, 1.0f}) {
                    pt(0, base, side*h, 1); pt(1, tip, 0, 1); pt(2, tip+s*miter, 0, 0); pt(3, base, side*(h+f), 0); quad();
                }
            } else {
                for (int v = 0; v < stations-1; v++) {
                    pt(0, base, across[v], edge[v]); pt(1, base+s*f, across[v], 0);
                    pt(2, base+s*f, across[v+1], 0); pt(3, base, across[v+1], edge[v+1]); quad();
                }
            }
        }
    };
    if (shape == 0) {
        for (int sx : {-1,1}) for (int sy : {-1,1}) line(x+sx*5, y+sy*5, x+sx*8.5f, y+sy*8.5f);
    } else if (shape == 1 || shape == 2) {
        const float extent = shape == 2 ? 14.5f : 7.0f;
        /* The ring target's arms end as Visual Reticle Inner Ends and Outer Ends say: `start` is
         * the inner style plus three times the outer one, under the shading's nine. */
        const int ends = vector_code % 9, inner = ends % 3, outer = ends / 3;
        for (int sign : {-1,1}) {
            if (shape == 2) {
                arm(x+sign*1.75f*size_x, y, x+sign*extent*size_x, y, inner, outer, 7.75f*size_x*scale_x);
                arm(x, y+sign*1.75f*size_y, x, y+sign*extent*size_y, inner, outer, 7.75f*size_y*scale);
                continue;
            }
            if (shaded) { /* the cross's arms through `arm`, which shades; flat ends are a line's */
                arm(x+sign*1.75f*size_x, y, x+sign*extent*size_x, y, 0, 0, 0);
                arm(x, y+sign*1.75f*size_y, x, y+sign*extent*size_y, 0, 0, 0);
                continue;
            }
            line(x+sign*1.75f*size_x, y, x+sign*extent*size_x, y);
            line(x, y+sign*1.75f*size_y, x, y+sign*extent*size_y);
        }
        if (shape == 2) arc(9.5f*size_x, 9.5f*size_y, 0, 6.28318530718f, true);
    } else if (shape == 8) {
        /* Shape 1's arms, from 1.75 to 7 units out, as dashes that march
         * outward: `start` is the phase in native units. */
        const float dash = 1.5f, gap = 1.1f, period = dash + gap, inner = 1.75f, outer = 7.0f;
        const float phase = std::fmod(std::max(0.0f, start), period);
        for (int sign : {-1,1}) for (float s = inner - period + phase; s < outer; s += period) {
            const float a = std::max(s, inner), b = std::min(s + dash, outer);
            if (b - a < 0.2f) continue;
            line(x+sign*a*size_x, y, x+sign*b*size_x, y);
            line(x, y+sign*a*size_y, x, y+sign*b*size_y);
        }
    } else if (shape == 9) {
        /* Two right-pointing chevrons centred on x,y: size_x is each one's
         * half height (and depth), size_y the stroke scale. */
        const float h = size_x, pitch = 1.3f * size_x, tip0 = x - 0.5f * (pitch - h);
        for (int k = 0; k < 2; k++) {
            const float tip = tip0 + k * pitch;
            line(tip - h, y - h, tip, y);
            line(tip - h, y + h, tip, y);
        }
    } else if (mark) {
        /* Mission Status Mark (FORK-147): a circle of radius size_x, drawn from the top clockwise
         * over `start` of its round, and in it a check (10, 12) or a cross (11, 13) drawn over `end`:
         * 0 to 1 its first stroke, 1 to 2 its second, 0 none. size_y is the stroke's width in native
         * units. 12 and 13 are the dark outline that goes under 10 and 11: the same shape with every
         * edge `mark_grow` further out, the strokes' ends and corners with it.
         * The check and the cross are each one shape, a square where the strokes meet with an arm
         * for each stroke that leaves it, and its soft edge is one band round its outline: no part
         * is drawn twice and seen denser while the mark is faint. Their lengths use the height's
         * scale both ways, so the strokes stay at right angles in a stretched frame. */
        const float r = size_x, turn = 6.28318530718f, top = -1.57079632679f, d = 0.70710678f;
        const float first = std::clamp(end, 0.0f, 1.0f), second = std::clamp(end - 1.0f, 0.0f, 1.0f);
        const float h = half_width, core = half_width - mark_grow; /* the outline's and the colour's half widths */
        struct Point { float x, y; };
        /* Quads that share whole edges, then the soft band: `ring` is the outline in order, and
         * each of its corners is moved out along its two edges' normals by the soft edge. */
        auto soft_shape = [&](const Point *ring, int count, int (*quads)[4], int quad_count) {
            Point soft[12];
            float area = 0;
            for (int i = 0; i < count; i++) {
                const Point &p0 = ring[i], &p1 = ring[(i+1)%count];
                area += p0.x*p1.y - p1.x*p0.y;
            }
            const float out = area > 0 ? 1.0f : -1.0f;
            for (int i = 0; i < count; i++) {
                const Point &before = ring[(i+count-1)%count], &here = ring[i], &after = ring[(i+1)%count];
                const float l0 = std::hypot(here.x-before.x, here.y-before.y), l1 = std::hypot(after.x-here.x, after.y-here.y);
                const float n0x = out*(here.y-before.y)/l0, n0y = -out*(here.x-before.x)/l0;
                const float n1x = out*(after.y-here.y)/l1, n1y = -out*(after.x-here.x)/l1;
                const float reach = feather / std::max(0.25f, 1.0f + n0x*n1x + n0y*n1y);
                soft[i] = {here.x + (n0x+n1x)*reach, here.y + (n0y+n1y)*reach};
            }
            for (int q = 0; q < quad_count; q++) {
                for (int k = 0; k < 4; k++) vertex_at(k, ring[quads[q][k]].x, ring[quads[q][k]].y, 1);
                quad();
            }
            for (int i = 0; i < count; i++) {
                const int j = (i+1)%count;
                vertex_at(0, ring[i].x, ring[i].y, 1); vertex_at(1, ring[j].x, ring[j].y, 1);
                vertex_at(2, soft[j].x, soft[j].y, 0); vertex_at(3, soft[i].x, soft[i].y, 0);
                quad();
            }
        };
        /* Raster pixels along two axes at right angles, from a centre. */
        struct Frame { float cx, cy, ax, ay, bx, by; };
        auto point = [](const Frame &f, float along, float across) {
            return Point{f.cx + f.ax*along + f.bx*across, f.cy + f.ay*along + f.by*across};
        };
        /* One stroke alone, from `from` to `to` along the first axis. */
        auto bar = [&](const Frame &f, float from, float to) {
            if (to - from < 0.01f) return;
            const Point ring[4] = {point(f, from-mark_grow, -h), point(f, to+mark_grow, -h),
                                   point(f, to+mark_grow, h), point(f, from-mark_grow, h)};
            int quads[1][4] = {{0, 1, 2, 3}};
            soft_shape(ring, 4, quads, 1);
        };
        /* The square where the strokes meet and an arm on each side that has a length: back and
         * forward along the first axis, back and forward along the second. */
        auto arms = [&](const Frame &f, float a_back, float a_forward, float b_back, float b_forward) {
            const float corner_a[4] = {-h, h, h, -h}, corner_b[4] = {-h, -h, h, h};
            const float out_a[4] = {0, 1, 0, -1}, out_b[4] = {-1, 0, 1, 0}; /* the side from corner i to the next */
            const float length[4] = {b_back, a_forward, b_forward, a_back};
            Point ring[12];
            int quads[5][4] = {}, corner[4] = {}, end0[4] = {}, count = 0, quad_count = 1;
            for (int i = 0; i < 4; i++) {
                const int j = (i+1)%4;
                corner[i] = count;
                ring[count++] = point(f, corner_a[i], corner_b[i]);
                if (length[i] < 0.01f) continue;
                end0[i] = count;
                ring[count++] = point(f, corner_a[i]+out_a[i]*length[i], corner_b[i]+out_b[i]*length[i]);
                ring[count++] = point(f, corner_a[j]+out_a[i]*length[i], corner_b[j]+out_b[i]*length[i]);
            }
            for (int k = 0; k < 4; k++) quads[0][k] = corner[k];
            for (int i = 0; i < 4; i++) {
                if (length[i] < 0.01f) continue;
                quads[quad_count][0] = corner[i]; quads[quad_count][1] = end0[i];
                quads[quad_count][2] = end0[i]+1; quads[quad_count][3] = corner[(i+1)%4];
                quad_count++;
            }
            soft_shape(ring, count, quads, quad_count);
        };
        if (start >= 1.0f) arc(r, r, 0, turn, true);
        else if (start > 0.0f) arc(r, r, top, top + turn*start, false);
        if (shape == 10 || shape == 12) {
            /* The short stroke runs down to the elbow and makes its corner; the long one leaves it. */
            const Frame f = {x*scale_x - 0.12f*r*scale, y*scale + 0.34f*r*scale, d, d, d, -d};
            const float short_length = 0.42f*r*scale, long_length = 0.92f*r*scale;
            if (second <= 0 && first < 1) bar(f, -short_length, -short_length + (short_length + core)*first);
            else if (first > 0) arms(f, short_length - core, 0, 0, (long_length - core)*second);
        } else {
            const Frame f = {x*scale_x, y*scale, d, d, -d, d}, across = {f.cx, f.cy, f.bx, f.by, f.ax, f.ay};
            const float reach = 0.36f*r*scale/d, arm = reach - core, front = -reach + 2.0f*reach*second;
            if (second <= 0 && first < 1) {
                bar(f, -reach, -reach + 2.0f*reach*first);
            } else if (second > 0 && front < -core) { /* the second stroke has not reached the first */
                arms(f, arm, arm, 0, 0);
                bar(across, -reach, front);
            } else if (first > 0) {
                arms(f, arm, arm, second > 0 ? arm : 0, second > 0 ? std::max(0.0f, front - core) : 0);
            }
        }
    } else if (shape == 3) {
        arc(size_x, size_y, start, end, false);
    } else if (shape == 7) {
        /* Ellipse (FORK-048 hit map): centre x,y, radii size_x,size_y along an
         * axis turned by `start` radians. `end` is an outline's width in native
         * units; 0 fills it. Feathered edges either way. */
        const float cs = std::cos(start), sn = std::sin(start);
        const int n = std::clamp((int)std::ceil(3.2f*(size_x+size_y)*scale/3.0f), 12, 96);
        float px[96], py[96], nx[96], ny[96];
        for (int i = 0; i < n; i++) {
            const float t = 6.28318530718f*i/n, lx = size_x*std::cos(t), ly = size_y*std::sin(t);
            px[i] = (x+lx*cs-ly*sn)*scale_x;
            py[i] = (y+lx*sn+ly*cs)*scale;
        }
        const float ox = x*scale_x, oy = y*scale;
        for (int i = 0; i < n; i++) {
            /* Outward normal from the neighbours, in raster space. */
            const int prev = (i+n-1) % n, next = (i+1) % n;
            float vx = py[next]-py[prev], vy = px[prev]-px[next];
            const float length = std::max(0.001f, std::hypot(vx, vy));
            vx /= length; vy /= length;
            if (vx*(px[i]-ox)+vy*(py[i]-oy) < 0) { vx = -vx; vy = -vy; }
            nx[i] = vx; ny[i] = vy;
        }
        const float half = end > 0 ? std::max(0.5f, end*scale*0.5f) : 0.0f;
        for (int i = 0; i < n; i++) {
            const int j = (i+1) % n;
            if (half <= 0) {
                vertex_at(0, ox, oy, 1);
                vertex_at(1, px[i], py[i], 1);
                vertex_at(2, px[j], py[j], 1);
                gfx_sp_tri1(MAX_VERTICES, MAX_VERTICES+1, MAX_VERTICES+2, true);
            }
            /* Bands across the edge: feather, (stroke), feather. */
            const float offsets[4] = {-half-feather, -half, half, half+feather};
            for (int band = half > 0 ? 0 : 2; band < 3; band++) {
                const float a0 = offsets[band], a1 = offsets[band+1];
                const float alpha0 = band == 0 ? 0 : 1, alpha1 = band == 2 ? 0 : 1;
                vertex_at(0, px[i]+nx[i]*a0, py[i]+ny[i]*a0, alpha0);
                vertex_at(1, px[j]+nx[j]*a0, py[j]+ny[j]*a0, alpha0);
                vertex_at(2, px[j]+nx[j]*a1, py[j]+ny[j]*a1, alpha1);
                vertex_at(3, px[i]+nx[i]*a1, py[i]+ny[i]*a1, alpha1);
                quad();
            }
        }
    } else if (shape == 5) {
        vertex_at(0, x*scale_x, y*scale, 1);
        vertex_at(1, (x+size_x)*scale_x, y*scale, 1);
        vertex_at(2, (x+size_x)*scale_x, (y+size_y)*scale, 1);
        vertex_at(3, x*scale_x, (y+size_y)*scale, 1);
        quad();
    } else if (shape == 4) {
        if (const uint8_t *image = gfx_weapon_image((int)start)) {
            /* Save the emulated texture state; the normal importer takes
             * care of GPU binding/cache state when the following HUD draws. */
            const auto saved_rdp = rdp;
            auto &tile = rdp.texture_tile[0];
            tile = {};
            tile.fmt = G_IM_FMT_RGBA;
            tile.siz = G_IM_SIZ_32b;
            tile.cms = tile.cmt = G_TX_CLAMP;
            tile.width = PORT_WEAPON_IMAGE_WIDTH;
            tile.height = PORT_WEAPON_IMAGE_HEIGHT;
            tile.lrs = (tile.width-1)*4;
            tile.lrt = (tile.height-1)*4;
            tile.line_size_bytes = tile.width*2;
            auto &texture = rdp.loaded_texture[0];
            texture = {};
            texture.addr = image;
            texture.orig_size_bytes = texture.full_size_bytes = texture.size_bytes = tile.width*tile.height*4;
            texture.full_image_line_size_bytes = texture.line_size_bytes = tile.line_size_bytes;
            texture.tex_flags = 0x80000000u;
            texture.raw_tex_metadata.width = tile.width;
            texture.raw_tex_metadata.height = tile.height;
            rdp.first_tile_index = 0;
            rdp.tex_lod = rdp.tex_detail = false;
            rdp.textures_changed[0] = rdp.textures_changed[1] = true;
            rdp.other_mode_h = G_CYC_1CYCLE | G_TF_BILERP | G_TP_NONE;
            const float xy[4][2] = {{x,y},{x+size_x,y},{x+size_x,y+size_y},{x,y+size_y}};
            const float uv[4][2] = {{0,0},{1,0},{1,1},{0,1}};
            auto image_quad = [&](float dx, float dy, bool rim) {
                for (int k = 0; k < 4; k++) {
                    vertex_at(k, (xy[k][0]+dx)*scale_x, (xy[k][1]+dy)*scale, 1);
                    auto &v = rsp.loaded_vertices[MAX_VERTICES+k];
                    v.u = uv[k][0]*tile.width*32;
                    v.v = uv[k][1]*tile.height*32;
                    if (rim) v.color = {170,180,190,static_cast<uint8_t>(130*color.a/255)};
                }
                quad();
            };
            /* A subtle alpha-derived edge keeps black metal readable on the cards. Alpha is TEXEL0*SHADE:
             * B, D = G_ACMUX_0, not 0 = COMBINED, undefined in one cycle (Mesa drew nothing, FORK-092). */
            const uint32_t icon_alpha = alpha_comb(G_ACMUX_TEXEL0, G_ACMUX_0, G_ACMUX_SHADE, G_ACMUX_0); gfx_dp_set_combine_mode(color_comb(0,0,0,G_CCMUX_SHADE), icon_alpha, 0, 0);
            ge_state_serial++;
            image_quad(-0.25f,0,true); image_quad(0.25f,0,true);
            image_quad(0,-0.25f,true); image_quad(0,0.25f,true);
            gfx_dp_set_combine_mode(color_comb(0,0,0,G_CCMUX_TEXEL0), icon_alpha, 0, 0);
            ge_state_serial++;
            image_quad(0,0,false);
            gfx_flush();
            rdp = saved_rdp;
            rdp.textures_changed[0] = rdp.textures_changed[1] = true;
        }
    }
    gfx_flush();
    memcpy(&rsp.loaded_vertices[MAX_VERTICES], saved_vertices, sizeof(saved_vertices));
    s_DrawingRect = saved_rect;
    s_GeTextGlyphs = saved_glyphs;
    rsp.geometry_mode = saved_geometry;
    rdp.other_mode_h = saved_high;
    rdp.other_mode_l = saved_low;
    rdp.combine_mode = saved_combine;
    rdp.viewport = saved_viewport;
    rdp.viewport_or_scissor_changed = true;
    s_GeAspectForceCenter = saved_force_center;
    gfx_update_aspect_mode();
    ge_state_serial++;
}

/**
 * Textured rectangles are GE's entire 2D layer (HUD, menus, text, images).
 * In widescreen modes, draw them pinned to a centered native-aspect band so
 * they never spread or stretch across a wide window. Color fills keep the
 * plain path (they must span the window: fades, letterbox, dividers).
 */
/*
 * Full-screen overlay in a WIDE window: mirror the native 4:3 image into the
 * side bands instead of stretching it across the whole window.
 *
 *      | mirrored |     native 4:3     | mirrored |
 *
 * The death-blood and gunbarrel-blood overlays are a 96x80 image with real
 * structure - drips running down the screen - so stretching it to an
 * ultrawide window smears it. Reflecting it about each seam keeps the drips
 * at their authored proportions and still fills the bands.
 *
 * Geometry: in the pinned (centered) mapping gfx_adjust_x_for_aspect_ratio
 * scales native x by native_aspect/window_aspect, so the native screen
 * occupies |x| <= r with r = native/window and each band is (1 - r) wide in
 * NDC. Feeding NATIVE coordinates outside [0, nw4] therefore lands exactly
 * in the bands - the pillar is (window/native - 1) * nw4/2 in U10.2 units.
 * gfx_draw_rectangle's viewport is the full window (it does not pass
 * preserve_aspect) and in a wide gameplay frame the scissor uses the
 * full-window mapping too, so nothing clips the out-of-band draws.
 *
 * UVs are reflected about the seam: at the seam the band u equals the
 * centre edge u and runs back INTO the image as you move outward. A band
 * narrower than the image mirrors only the part that fits, which is right.
 *
 * Returns false (caller falls back to the old stretch) when the window is
 * not wider than native, or when GE_NOBLOODMIRROR=1.
 */
static bool gfx_ge_draw_rect_mirrored(int32_t ulx, int32_t uly, int32_t lrx, int32_t lry) {
    const int32_t nw4 = (int32_t) gfx_current_native_viewport.width * 4;
    static int disabled = -1;
    portEnvSet("GE_NOBLOODMIRROR", &disabled);
    if (disabled) {
        return false;
    }

    const float wf = gfx_current_dimensions.aspect_ratio / gfx_current_native_aspect;
    if (!(wf > 1.001f)) {
        return false;           /* 4:3 or taller: nothing to fill */
    }

    const int32_t width4 = lrx - ulx;
    if (width4 <= 0 || nw4 <= 0) {
        return false;
    }

    /* band width from the RECT's own width, not the whole screen's - for a
     * full-screen overlay they are the same (the old form), for a quadrant
     * overlay the bands fill exactly the quadrant's own side gaps */
    const int32_t pillar4 = (int32_t) ((wf - 1.0f) * (float) width4 * 0.5f + 0.5f);
    if (pillar4 <= 0) {
        return false;
    }

    struct LoadedVertex* ul = &rsp.loaded_vertices[MAX_VERTICES + 0];
    struct LoadedVertex* ll = &rsp.loaded_vertices[MAX_VERTICES + 1];
    struct LoadedVertex* lr = &rsp.loaded_vertices[MAX_VERTICES + 2];
    struct LoadedVertex* ur = &rsp.loaded_vertices[MAX_VERTICES + 3];

    /* the texrect handler left the image u range on these verts */
    const float u_left = ul->u;         /* u at native x = ulx */
    const float u_right = lr->u;        /* u at native x = lrx */
    const float du = (u_right - u_left) * ((float) pillar4 / (float) width4);

    s_GeAspectForceCenter = 1;
    gfx_update_aspect_mode();

    /* The scissor is the 4:3 band whenever the aspect mode is non-zero
     * (gfx_dp_set_scissor passes preserve_aspect = aspect_mode != 0), which
     * is exactly the pinned case we are drawing outside of - without this
     * the side bands are clipped away and you see the old pinned image with
     * bare margins. Widen to the full window for the three draws, then put
     * the DL's scissor back. */
    XYWidthHeight scissor_saved = rdp.scissor;
    {
        /* widen to the player's own viewport (raw scissor, plain-adjusted),
         * NOT the whole window - a quadrant's mirrored bands must not leak
         * into a neighbour's viewport; solo's raw scissor is the full
         * screen, so nothing changes there */
        XYWidthHeight full = s_GeRawScissor;
        gfx_adjust_viewport_or_scissor(&full);
        rdp.scissor = full;
        rdp.viewport_or_scissor_changed = true;
    }

    /* centre: the native image, untouched */
    gfx_draw_rectangle(ulx, uly, lrx, lry);

    /* left band: reflected about the ulx seam */
    ul->u = u_left + du;  ll->u = u_left + du;
    ur->u = u_left;       lr->u = u_left;
    gfx_draw_rectangle(ulx - pillar4, uly, ulx, lry);

    /* right band: reflected about the lrx seam */
    ul->u = u_right;      ll->u = u_right;
    ur->u = u_right - du; lr->u = u_right - du;
    gfx_draw_rectangle(lrx, uly, lrx + pillar4, lry);

    /* leave the verts as the caller set them */
    ul->u = u_left;  ll->u = u_left;
    ur->u = u_right; lr->u = u_right;

    rdp.scissor = scissor_saved;
    rdp.viewport_or_scissor_changed = true;

    s_GeAspectForceCenter = 0;
    gfx_update_aspect_mode();
    return true;
}

static void gfx_ge_draw_rect_pinned(int32_t ulx, int32_t uly, int32_t lrx, int32_t lry) {
    /* marked overlay in a wide frame: mirrored side bands, either pin mode */
    if (gfx_ge_mirror_pillars && gfx_ge_aspect_pin != 0 &&
        gfx_ge_draw_rect_mirrored(ulx, uly, lrx, lry)) {
        return;
    }

    if (gfx_ge_aspect_pin == 1) {
        /* Full-screen overlay exception (death-blood clamped
         * to 4:3): in a wide gameplay frame, a texrect covering the whole
         * native screen is an overlay (death blood, damage flashes) and
         * must bleed across the entire window like the 3D behind it -
         * pinning it leaves bare side bands. 4px tolerance for the
         * (x*4)-1 idiom and view-rect insets. Pin mode 2 (frontend)
         * keeps every rect pinned. */
        const int32_t nw4 = (int32_t) gfx_current_native_viewport.width * 4;
        const int32_t nh4 = (int32_t) gfx_current_native_viewport.height * 4;
        if (ulx <= 16 && uly <= 16 && lrx >= nw4 - 16 && lry >= nh4 - 16) {
            gfx_draw_rectangle(ulx, uly, lrx, lry);
            return;
        }
    }
    if (gfx_ge_aspect_pin != 0) {
        s_GeAspectForceCenter = 1;
        gfx_update_aspect_mode();
        gfx_draw_rectangle(ulx, uly, lrx, lry);
        s_GeAspectForceCenter = 0;
        gfx_update_aspect_mode();
    } else {
        gfx_draw_rectangle(ulx, uly, lrx, lry);
    }
}

static void gfx_dp_texture_rectangle(int32_t ulx, int32_t uly, int32_t lrx, int32_t lry, uint8_t tile, int16_t uls,
                                     int16_t ult, int16_t dsdx, int16_t dtdy, bool flip) {
    if (s_GeHudScale != 1.f) {   /* G_HUDSCALE_EXT: grow about the pivot, texels magnify */
        ulx = gfx_ge_hud_scaled(ulx, s_GeHudPivotX);
        lrx = gfx_ge_hud_scaled(lrx, s_GeHudPivotX);
        uly = gfx_ge_hud_scaled(uly, s_GeHudPivotY);
        lry = gfx_ge_hud_scaled(lry, s_GeHudPivotY);
        dsdx = (int16_t) std::lround((float) dsdx / s_GeHudScale);
        dtdy = (int16_t) std::lround((float) dtdy / s_GeHudScale);
    }
    bool precise = rect_fractions::take(s_GeRectFrac, s_GeRectFracPending); /* one-shot: this rect only */

    /* GE: zero-extent texrects occur (text path with bailed textures); the
     * N64 RDP draws nothing for them, but the math below divides by the
     * extent - SIGFPE. Match hardware: draw nothing. */
    if (lrx <= ulx || lry <= uly) {
        return;
    }

    /* Open fonts (FORK-050): a registered glyph drawn from its open-font field
     * grows to the field image's box - the sides always, the top and bottom
     * only where a clipped list did not cut the glyph - with sub-pixel corners,
     * and its UVs span that box. */
    s_RectMsdf = false;
    open_fonts::Box msdf_box{};
    float msdf_v0 = 0.0f, msdf_v1 = 0.0f;
    if (s_GeTextGlyphs && gfx_sharp_fonts && !flip && dsdx > 0 && dtdy > 0
        && (rdp.other_mode_h & (3U << G_MDSFT_CYCLETYPE)) != G_CYC_COPY) {
        const open_fonts::Glyph *glyph = open_fonts::find(rdp.loaded_texture[rdp.texture_tile[tile].tmem].addr);
        if (glyph != nullptr && open_fonts::usable(*glyph)) {
            int rom_w = 0, rom_h = 0;
            open_fonts::rom_size(*glyph, rom_w, rom_h);
            msdf_box = open_fonts::box(*glyph);
            const float qx = 4096.0f / dsdx, qy = 4096.0f / dtdy; /* rect quarter pixels per texel */
            const float l = ulx + (precise ? s_GeRectFrac[0] : 0.0f), t = uly + (precise ? s_GeRectFrac[1] : 0.0f);
            const float b = lry + (precise ? s_GeRectFrac[3] : 0.0f);
            const float s0 = (uls - rdp.texture_tile[tile].uls * 8) / 32.0f;
            const float t0 = (ult - rdp.texture_tile[tile].ult * 8) / 32.0f, t1 = t0 + (b - t) / qy;
            const float nl = l + (msdf_box.x0 - s0) * qx, nr = l + (msdf_box.x1 - s0) * qx;
            float nt = t, nb = b;
            msdf_v0 = t0;
            msdf_v1 = t1;
            if (t0 <= 0.5f) {
                nt = t + (msdf_box.y0 - t0) * qy;
                msdf_v0 = msdf_box.y0;
            }
            if (t1 >= rom_h - 0.5f) {
                nb = t + (msdf_box.y1 - t0) * qy;
                msdf_v1 = msdf_box.y1;
            }
            const float corners[4] = { nl, nt, nr, nb };
            int32_t *whole[4] = { &ulx, &uly, &lrx, &lry };
            for (int k = 0; k < 4; k++) {
                *whole[k] = (int32_t) floorf(corners[k]);
                s_GeRectFrac[k] = corners[k] - (float) *whole[k];
            }
            precise = true;
            s_RectMsdf = true;
        }
    }

    /* Enhanced fonts (FORK-052): a mask's ink may pass its glyph's width.
     * Grow only the quad and its UV span; the game's pen positions and
     * measurements stay the ROM's. */
    bool enhanced_rect = false;
    if (s_GeTextGlyphs && (gfx_enhanced_fonts || gfx_sharp_fonts) && !s_RectMsdf && rdp.texture_tile[tile].fmt == G_IM_FMT_I
        && rdp.texture_tile[tile].siz == G_IM_SIZ_8b) {
        enhanced_fonts::Drawn glyph{};
        if (ge_glyph_mask(rdp.loaded_texture[rdp.texture_tile[tile].tmem].addr, glyph)) {
            enhanced_rect = true;
            int32_t &edge = flip ? lry : lrx;
            const int32_t start = flip ? uly : ulx;
            const int32_t extent = enhanced_fonts::draw_extent(glyph, edge - start, dsdx, uls - rdp.texture_tile[tile].uls * 8);
            precise |= extent != edge - start;
            edge = start + extent;
        }
    }

    /* Filtered glyphs (and Enhanced masks, always smooth): grow half a texel
     * per side with a transparent border, so bilinear can finish the edge
     * fade that the tight glyph cells cut off. GE_NOGLYPHPAD=1 turns it off. */
    s_RectGlyphBorder = false;
    s_RectFontGlyph = false;
    int font_cw = 0, font_ch = 0;
    if (s_GeTextGlyphs && s_GeFontGlyph != 0 && dsdx > 0 && dtdy != 0
        && (rdp.other_mode_h & (3U << G_MDSFT_CYCLETYPE)) != G_CYC_COPY
        && portFontGlyph((int) (s_GeFontGlyph >> 8), (int) (s_GeFontGlyph & 0xFFu), &font_cw, &font_ch) != NULL) {
        /* A glyph from the player's own font: its picture has a clear margin of
         * PORT_FONT_PAD cart texels, so the rect grows by it, whatever filter_2d
         * says. As below, an edge textRender clipped stays where it is. */
        const int32_t ady = abs((int32_t) dtdy);
        const int32_t ex = (PORT_FONT_PAD * 4096 + dsdx / 2) / dsdx;
        const int32_t ey = (PORT_FONT_PAD * 4096 + ady / 2) / ady;
        if (flip) {   /* a sideways tab label: s runs down the rect, t backwards across it */
            ult += 32;   /* it starts at the last texel's near edge: take the far one */
            ulx -= ey;
            lrx += ey;
            uly -= ex;
            lry += ex;
            ult = (int16_t) (ult + ((ey * ady) >> 7));
        } else {
            const int32_t t1 = (int32_t) ult + (((lry - uly) * dtdy) >> 7);
            const bool growtop = ult <= 16;
            const bool growbot = t1 + 16 >= font_ch * 32;
            ulx -= ex;
            lrx += ex;
            if (growtop) {
                uly -= ey;
                ult = (int16_t) (ult - ((ey * dtdy) >> 7));
            }
            if (growbot) {
                lry += ey;
            }
        }
        uls = (int16_t) (uls - ((ex * dsdx) >> 7));
        s_RectFontGlyph = true;
    } else if (s_GeTextGlyphs && (gfx_filter_2d != 0 || enhanced_rect) && !s_RectMsdf && !flip && dsdx > 0 && dtdy > 0
        && (rdp.other_mode_h & (3U << G_MDSFT_CYCLETYPE)) != G_CYC_COPY) {
        static int glyphpad = -1;
        if (glyphpad < 0) {
            glyphpad = getenv("GE_NOGLYPHPAD") == NULL;
        }
        if (glyphpad) {
            const int32_t ex = (2048 + dsdx / 2) / dsdx;
            const int32_t ey = (2048 + dtdy / 2) / dtdy;
            /* A glyph that textRender clipped at a list's top or bottom starts
             * or ends inside its texture, so grow an edge only where it sits on
             * the texture's own edge (half a texel of slack); otherwise the ink
             * row past the cut would be drawn outside the clip. */
            const int32_t t0 = (int32_t) ult - (int32_t) rdp.texture_tile[tile].ult * 8;
            const int32_t t1 = t0 + (((lry - uly) * dtdy) >> 7);
            const int32_t th = ((int32_t) rdp.texture_tile[tile].lrt - (int32_t) rdp.texture_tile[tile].ult + 4) / 4;
            const bool growtop = t0 <= 16;
            const bool growbot = t1 + 16 >= th * 32;
            ulx -= ex;
            lrx += ex;
            if (growtop) {
                uly -= ey;
                ult = (int16_t) (ult - ((ey * dtdy) >> 7));
            }
            if (growbot) {
                lry += ey;
            }
            uls = (int16_t) (uls - ((ex * dsdx) >> 7));   /* rect units -> S10.5 texels */
            s_RectGlyphBorder = true;
        }
    }

    uint64_t saved_combine_mode = rdp.combine_mode;
    int32_t lrx0 = lrx, lry0 = lry;   /* pre-round-up extents (GE_RECTUV) */
    if ((rdp.other_mode_h & (3U << G_MDSFT_CYCLETYPE)) == G_CYC_COPY) {
        // Per RDP Command Summary Set Tile's shift s and this dsdx should be set to 4 texels
        // Divide by 4 to get 1 instead
        dsdx >>= 2;

        // Color combiner is turned off in copy mode
        gfx_dp_set_combine_mode(color_comb(0, 0, 0, G_CCMUX_TEXEL0), alpha_comb(0, 0, 0, G_ACMUX_TEXEL0), 0, 0);

        // Per documentation one extra pixel is added in this modes to each edge
        lrx += 1 << 2;
        lry += 1 << 2;
    } else {
        /* GE: 1/2-cycle rects use the (x << 2) - 1 idiom, but the RDP still
         * fills partially covered pixels, so round the lr edge up like the
         * hardware does. Otherwise thin gaps appear between 1px-row rects. */
        lrx0 = lrx;
        lry0 = lry;
        /* Skip this rounding for a grown glyph: its lr edge is sub-pixel on
         * purpose and the UVs already match it, so rounding up would stretch
         * the glyph w+1 texels over w+1.5 pixels. */
        if (!s_RectGlyphBorder && !s_RectFontGlyph && !precise) {
            lrx = (lrx + 3) & ~3;
            lry = (lry + 3) & ~3;
        }
    }

    /* GE_RECTDBG=1: dump icon-sized texrects (mine-icon extra-row hunt). */
    {
        static int rectdbg = -1;
        portEnvSet("GE_RECTDBG", &rectdbg);
        if (rectdbg) {
            int32_t h4 = lry - uly;
            if (h4 >= 48 && h4 <= 80) {
                fprintf(stderr, "gfx: rect ul=(%d,%d) lr=(%d,%d) lr0=(%d,%d) st=(%d,%d) dsdt=(%d,%d)\n",
                        ulx, uly, lrx, lry, lrx0, lry0, uls, ult, dsdx, dtdy);
            }
        }
    }

    // uls and ult are S10.5
    // dsdx and dtdy are S5.10
    // lrx, lry, ulx, uly are U10.2
    // lrs, lrt are S10.5

    const int16_t width = flip ? lry - uly : lrx - ulx;
    const int16_t height = flip ? lrx - ulx : lry - uly;
    float lrs = ((uls << 7) + dsdx * width) >> 7;
    float lrt = ((ult << 7) + dtdy * height) >> 7;

    /* Texrect UV cap: the round-up above makes the rect sample past its last
     * texel, a doubled edge row when upscaled, so UVs are capped at the
     * unrounded extent (GE_NORECTUV=1 turns this off). */
    {
        static int rectuv = -1;
        if (rectuv < 0) {
            rectuv = getenv("GE_NORECTUV") == NULL;
        }
        if (rectuv) {
            const int16_t width0 = flip ? lry0 - uly : lrx0 - ulx;
            const int16_t height0 = flip ? lrx0 - ulx : lry0 - uly;
            lrs = ((uls << 7) + dsdx * width0) >> 7;
            lrt = ((ult << 7) + dtdy * height0) >> 7;
        }
    }
    /* A precise glyph (textrelated.c's scaled text) is drawn at its exact
     * width and height, so its UVs span the corners' sub-quarter fractions
     * too; otherwise the glyph would stretch by up to a quarter pixel. */
    if (precise && s_GeTextGlyphs && !flip && !s_RectMsdf) {
        lrs += dsdx * (s_GeRectFrac[2] - s_GeRectFrac[0]) / 128.0f;
        lrt += dtdy * (s_GeRectFrac[3] - s_GeRectFrac[1]) / 128.0f;
    }
    if (s_RectMsdf) {
        /* FORK-050: span the field box. The shader normalizes u by the tile's line
         * width and v by its rows: u = 32 * n * width + 8 * tile.uls. */
        const auto& tt = rdp.texture_tile[tile];
        const float width = (float) (tt.line_size_bytes ? tt.line_size_bytes : 1);
        const float rows = (float) rdp.loaded_texture[tt.tmem].orig_size_bytes / width;
        const float bh = msdf_box.y1 - msdf_box.y0;
        uls = (int16_t) (8 * tt.uls);
        lrs = 32.0f * width + 8.0f * tt.uls;
        ult = (int16_t) lroundf(32.0f * rows * (msdf_v0 - msdf_box.y0) / bh + 8.0f * tt.ult);
        lrt = 32.0f * rows * (msdf_v1 - msdf_box.y0) / bh + 8.0f * tt.ult;
    }

    struct LoadedVertex* ul = &rsp.loaded_vertices[MAX_VERTICES + 0];
    struct LoadedVertex* ll = &rsp.loaded_vertices[MAX_VERTICES + 1];
    struct LoadedVertex* lr = &rsp.loaded_vertices[MAX_VERTICES + 2];
    struct LoadedVertex* ur = &rsp.loaded_vertices[MAX_VERTICES + 3];
    ul->u = uls;
    ul->v = ult;
    lr->u = lrs;
    lr->v = lrt;
    if (!flip) {
        ll->u = uls;
        ll->v = lrt;
        ur->u = lrs;
        ur->v = ult;
    } else {
        ll->u = lrs;
        ll->v = ult;
        ur->u = uls;
        ur->v = lrt;
    }

    if (s_RectFontGlyph) {
        /* The UVs so far are cart texels over the cell; the picture covers the cell
         * plus its margin. They are normalised by the cart texture's size (rows
         * padded to 8 texels), so scale by that over the picture's. */
        const float P = (float) PORT_FONT_PAD * 32.0f;
        const float ks = (float) ((font_cw + 7) & ~7) / (float) (font_cw + 2 * PORT_FONT_PAD);
        const float kt = (float) font_ch / (float) (font_ch + 2 * PORT_FONT_PAD);
        for (struct LoadedVertex* v : { ul, ll, lr, ur }) {
            v->u = (v->u + P) * ks;
            v->v = (v->v + P) * kt;
        }
    }

    uint8_t saved_tile = rdp.first_tile_index;
    if (saved_tile != tile) {
        rdp.textures_changed[0] = true;
        rdp.textures_changed[1] = true;
    }
    rdp.first_tile_index = tile;

    /* the rect's own UV span, for the sampler's "does this rect tile at all"
     * test (s_RectUv*, see the wrap override in gfx_sp_tri1) */
    s_RectUvS0 = (int32_t) ((uls < lrs) ? uls : lrs);
    s_RectUvS1 = (int32_t) ((uls < lrs) ? lrs : uls);
    s_RectUvT0 = (int32_t) ((ult < lrt) ? ult : lrt);
    s_RectUvT1 = (int32_t) ((ult < lrt) ? lrt : ult);
    s_RectUvValid = true;
    s_GeRectFracOn = precise;
    gfx_ge_draw_rect_pinned(ulx, uly, lrx, lry);
    s_GeRectFracOn = false;
    s_RectUvValid = false;
    s_RectGlyphBorder = false;
    s_RectMsdf = false;
    s_RectFontGlyph = false;
    if (saved_tile != tile) {
        rdp.textures_changed[0] = true;
        rdp.textures_changed[1] = true;
    }
    rdp.first_tile_index = saved_tile;
    rdp.combine_mode = saved_combine_mode;
}

static void gfx_dp_image_rectangle(int32_t tile, int32_t w, int32_t h,
                                   int32_t ulx, int32_t uly, int16_t uls, int16_t ult,
                                   int32_t lrx, int32_t lry, int16_t lrs, int16_t lrt) {
    uint64_t saved_combine_mode = rdp.combine_mode;

    struct LoadedVertex* ul = &rsp.loaded_vertices[MAX_VERTICES + 0];
    struct LoadedVertex* ll = &rsp.loaded_vertices[MAX_VERTICES + 1];
    struct LoadedVertex* lr = &rsp.loaded_vertices[MAX_VERTICES + 2];
    struct LoadedVertex* ur = &rsp.loaded_vertices[MAX_VERTICES + 3];
    ul->u = uls * 32;
    ul->v = ult * 32;
    lr->u = lrs * 32;
    lr->v = lrt * 32;
    ll->u = uls * 32;
    ll->v = lrt * 32;
    ur->u = lrs * 32;
    ur->v = ult * 32;

    // ensure we have the correct texture size
    rdp.texture_tile[tile].line_size_bytes = w << rdp.texture_tile[tile].siz >> 1;
    rdp.texture_tile[tile].width = w;
    rdp.texture_tile[tile].height = h;
    rdp.texture_tile[tile].cms = 0;
    rdp.texture_tile[tile].cmt = 0;
    rdp.texture_tile[tile].shifts = 0;
    rdp.texture_tile[tile].shiftt = 0;
    auto& loadtex = rdp.loaded_texture[rdp.texture_tile[tile].tmem];
    loadtex.full_image_line_size_bytes = loadtex.line_size_bytes = rdp.texture_tile[tile].line_size_bytes;
    loadtex.size_bytes = loadtex.orig_size_bytes = loadtex.full_size_bytes = loadtex.line_size_bytes * h;

    uint8_t saved_tile = rdp.first_tile_index;
    if (saved_tile != tile) {
        rdp.textures_changed[0] = true;
        rdp.textures_changed[1] = true;
    }
    rdp.first_tile_index = tile;

    gfx_ge_draw_rect_pinned(ulx, uly, lrx, lry);
    if (saved_tile != tile) {
        rdp.textures_changed[0] = true;
        rdp.textures_changed[1] = true;
    }
    rdp.first_tile_index = saved_tile;

    rdp.combine_mode = saved_combine_mode;
}

static void gfx_dp_fill_rectangle(int32_t ulx, int32_t uly, int32_t lrx, int32_t lry) {
    if (s_GeHudScale != 1.f) {   /* G_HUDSCALE_EXT */
        ulx = gfx_ge_hud_scaled(ulx, s_GeHudPivotX);
        lrx = gfx_ge_hud_scaled(lrx, s_GeHudPivotX);
        uly = gfx_ge_hud_scaled(uly, s_GeHudPivotY);
        lry = gfx_ge_hud_scaled(lry, s_GeHudPivotY);
    }
    const bool precise = rect_fractions::take(s_GeRectFrac, s_GeRectFracPending); /* one-shot: this rect only (G_NOOP tag 0x59) */
    { /* GE bring-up (GE_DUMP_BOND): the sky-wedge fill hunt */
        static int logged = -1;
        if (logged < 0) logged = getenv("GE_DUMP_BOND") != NULL ? 0 : 999;
        if (logged < 20 && (rdp.fill_color.r | rdp.fill_color.g | rdp.fill_color.b) != 0) {
            logged++;
            fprintf(stderr, "fillrect: %d,%d..%d,%d rgb=%d,%d,%d zimg=%d\n",
                    ulx / 4, uly / 4, lrx / 4, lry / 4,
                    rdp.fill_color.r, rdp.fill_color.g, rdp.fill_color.b,
                    rdp.color_image_address == rdp.z_buf_address);
        }
    }
    if (rdp.color_image_address == rdp.z_buf_address) {
        // Don't clear Z buffer here since we already did it with glClear
        return;
    }
    /* MP split-screen: each player's z-clear sets the colour image to zbuf plus
     * the viewport's row offset and fills a quadrant rect, which the
     * exact-equality test above misses, so the 0xFFFC z pattern would flash
     * near-white over the other viewports. Any fill whose colour image lands
     * inside the z-buffer (max 440x330 16-bit) is treated as a depth clear. */
    if (rdp.z_buf_address != 0 &&
        rdp.color_image_address > rdp.z_buf_address &&
        (uint8_t*)rdp.color_image_address < (uint8_t*)rdp.z_buf_address + 440u * 330u * 2u &&
        rdp.fill_color.r >= 240 && rdp.fill_color.g >= 240 && rdp.fill_color.b >= 240) {
        return;
    }
    uint32_t mode = (rdp.other_mode_h & (3U << G_MDSFT_CYCLETYPE));

    // OTRTODO: This is a bit of a hack for widescreen screen fades, but it'll work for now...
    if (ulx == 0 && uly == 0 && lrx == 319 * 4 && lry == 239 * 4) {
        ulx = -1024;
        uly = -1024;
        lrx = 2048;
        lry = 2048;
    }

    if (mode == G_CYC_COPY || mode == G_CYC_FILL) {
        // Per documentation one extra pixel is added in this modes to each edge
        lrx += 1 << 2;
        lry += 1 << 2;
    }

    for (int i = MAX_VERTICES; i < MAX_VERTICES + 4; i++) {
        struct LoadedVertex* v = &rsp.loaded_vertices[i];
        v->color = rdp.fill_color;
    }

    uint64_t saved_combine_mode = rdp.combine_mode;

    if (mode == G_CYC_FILL) {
        gfx_dp_set_combine_mode(color_comb(0, 0, 0, G_CCMUX_SHADE), alpha_comb(0, 0, 0, G_ACMUX_SHADE), 0, 0);
    }

    s_GeRectFracOn = precise;
    {
        unsigned drawn_before = ge_tris_drawn;
        /* A marked full-screen wash (the gunbarrel's red and the fade after
         * it) must cover the whole window, not the pinned 4:3 band. The
         * mirror helper already widens mapping and scissor, and for a flat
         * colour mirroring looks the same as spanning, so it is reused. */
        if (!(gfx_ge_mirror_pillars && gfx_ge_aspect_pin != 0 &&
              gfx_ge_draw_rect_mirrored(ulx, uly, lrx, lry)))
        {
            /* Pin fill rects like texrects, so a fill (such as the watch
             * highlight) stays aligned with the text beside it. Fills that span
             * the full native width (letterbox bars, fades, sky) stay full. */
            const int32_t nw4 = (int32_t) gfx_current_native_viewport.width * 4;
            /* A fill covering the current raw scissor's x-range also counts as
             * spanning, such as the MP pause darkener over one quadrant. */
            const int32_t vsx0 = (int32_t) s_GeRawScissor.x * 4;
            const int32_t vsx1 = ((int32_t) s_GeRawScissor.x + (int32_t) s_GeRawScissor.width) * 4;
            /* ...and so does a fill marked PORT_HUD_ANCHOR_SPAN (sky.c's
             * backdrop), which in 3P/4P spans its quadrant under a full-screen
             * scissor. Pinning it would leave black strips beside each quadrant. */
            if (gfx_ge_aspect_pin == 1 && !(ulx <= 16 && lrx >= nw4 - 16) &&
                !(ulx <= vsx0 + 16 && lrx >= vsx1 - 16) && !gfx_ge_span_marker()) {
                gfx_ge_draw_rect_pinned(ulx, uly, lrx, lry);
            } else {
                gfx_draw_rectangle(ulx, uly, lrx, lry);
            }
        }
        {
            static int logged = -1;
            if (logged < 0) logged = getenv("GE_DUMP_BOND") != NULL ? 0 : 999;
            if (logged < 8 && (rdp.fill_color.r | rdp.fill_color.g | rdp.fill_color.b) != 0 &&
                rdp.color_image_address != rdp.z_buf_address) {
                logged++;
                fprintf(stderr, "fillrect drawn %+d scissor=%d,%d %ux%u\n",
                        (int)(ge_tris_drawn - drawn_before),
                        rdp.scissor.x, rdp.scissor.y, rdp.scissor.width, rdp.scissor.height);
            }
        }
    }
    s_GeRectFracOn = false;
    rdp.combine_mode = saved_combine_mode;
}
