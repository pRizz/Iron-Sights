/* FORK-082: HDR Output, the GL side. Included by gfx_opengl.cpp after
 * gfx_grade.inl; the DXGI presenter is gfx_hdr_dxgi.cpp.
 *
 * While it is active, framebuffer 0 - "the window" to the rest of the renderer
 * - is an RGBA16F texture of the window's size (its fbo replaces GL's default
 * framebuffer in framebuffers[0]), and every other target allocates RGBA16F
 * too (gl_fb_color_format), so the grade's values above 1 survive MSAA
 * resolves, N64 AA and the Low Res scale. The values stay gamma-encoded and
 * relative to paper white (gfx_grade.inl). At swap, gfx_opengl_hdr_present
 * converts them to scRGB (linear Rec.709, 1.0 = 80 nits: lin * paper / 80)
 * into the texture shared with the DXGI swap chain, flipped to D3D's top-down
 * rows, and presents; gfx_sdl2.cpp skips SDL_GL_SwapWindow meanwhile.
 *
 * It runs only while the window's monitor is in Windows HDR mode (checked
 * every 2 s); otherwise, or when the presenter fails, the renderer keeps GL's
 * own window and reports why in g_PortGraphicsRender.hdr_state.
 *
 * On a Mac (MAC-007) there is no second presenter: the window's own back
 * buffer is a float one (gfx_sdl2.cpp), the pass at swap copies the frame
 * into it as it is, upright and still gamma-encoded, and SDL swaps, with
 * the window's framebuffer bound. macOS
 * shows what is above 1 brighter than white, up to the screen's headroom.
 * In place of the two nits settings, HDR Brightness shares that headroom:
 * the pass shows the whole frame a part of it brighter, and the grade's peak
 * is the rest (gfx_sdl2.cpp, port_macos.h). It runs
 * while the window's screen has headroom to give, in a game launched with
 * HDR Output saved on: only that game's window has the float back buffer.
 *
 * On an Apple TV (TV-006) SDL's framebuffer is 8-bit and cannot be another,
 * so the pass at swap draws the frame, as on a Mac, into one of two
 * half-float IOSurfaces instead, in turn (gl_hdr_tv_fbo), and a layer over
 * SDL's view shows the one just drawn (port_tvos_hdr.h). SDL still swaps,
 * to pace the frames. It is OpenGL ES 3 there, whose float targets come
 * with EXT_color_buffer_half_float; the window target's completeness is
 * the check. tvOS gives no headroom, so it is a fixed one. */

extern "C" SDL_Window* gfx_sdl_get_window(void);
#ifdef __APPLE__
#include <TargetConditionals.h> /* TARGET_OS_TV, before its first use in this file (test_tvos_guards.py) */
extern "C" bool gfx_sdl_mac_frame_hidden(void);      /* gfx_sdl2.cpp (MAC-007, TV-006) */
extern "C" float gfx_sdl_mac_edr_scale(void);        /* gfx_sdl2.cpp (MAC-007, TV-006): HDR Brightness */
#if TARGET_OS_TV
#include "port_tvos_hdr.h"                           /* TV-006: the surfaces the frame goes out through */
extern "C" int portIconStageActive(void);            /* weapon_cache.cpp (FORK-019) */
extern "C" int gfx_sdl_tv_hdr_turn(void);            /* gfx_sdl2.cpp (TV-006): the surface this frame is drawn into */
static GLuint gl_hdr_tv_tex[PORT_TVOS_HDR_SURFACES], gl_hdr_tv_fbo[PORT_TVOS_HDR_SURFACES];
static bool gl_hdr_tv_failed = false; /* OpenGL ES would not draw into a surface: not tried again */
#else
extern "C" bool gfx_sdl_mac_hdr_needs_restart(void); /* gfx_sdl2.cpp (MAC-007) */
#endif
#endif

static bool gl_hdr_prog_failed = false; /* gl_hdr_on is declared in gfx_opengl.cpp */
static GLuint gl_hdr_fbo = 0, gl_hdr_tex = 0, gl_hdr_out_fbo = 0, gl_hdr_out_tex = 0;
static uint32_t gl_hdr_w = 0, gl_hdr_h = 0;
static GLuint gl_hdr_prog = 0, gl_hdr_vao = 0, gl_hdr_vbo = 0;
static GLint gl_hdr_u_src = -1, gl_hdr_u_scale = -1, gl_hdr_u_h = -1;
static bool gl_hdr_display = false;
static uint32_t gl_hdr_check_frame = 0;

static bool gl_hdr_program(void) {
    if (gl_hdr_prog != 0) return true;
    if (gl_hdr_prog_failed || gl_glsl_version < 130 || glGenVertexArrays == NULL) {
        gl_hdr_prog_failed = true;
        return false;
    }
    char hdr[160];
    snprintf(hdr, sizeof(hdr), "#version %s\n", gl_glsl_version_str);
    const std::string vs = std::string(hdr) + "in vec2 aPos;\nvoid main() { gl_Position = vec4(aPos, 0.0, 1.0); }\n";
#ifdef __APPLE__
    /* MAC-007: the window takes the frame as the SDR one goes to it, upright
     * and gamma-encoded, so white and everything under it show as they do
     * with HDR Output off. HDR Brightness shows it uScale times brighter: the
     * window reads what it is given as extended sRGB (measured, FORK-082), so
     * the scale is applied in that curve's linear light. At a scale of 1 the
     * frame is copied untouched. TV-006: an Apple TV's surfaces are marked
     * extended sRGB and take the same frame; OpenGL ES wants the precision. */
    const std::string fs = std::string(hdr) + (gl_es ? "precision highp float;\n" : "") +
        "uniform sampler2D uSrc;\nuniform float uScale;\nout vec4 outColor;\n"
        "vec3 shown(vec3 v) { return mix(v / 12.92, pow((v + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), v)); }\n"
        "vec3 written(vec3 l) { return mix(l * 12.92, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); }\n"
        "void main() {\n"
        "    vec3 v = max(texelFetch(uSrc, ivec2(gl_FragCoord.xy), 0).rgb, 0.0);\n"
        "    if (uScale != 1.0) v = written(shown(v) * uScale);\n"
        "    outColor = vec4(v, 1.0);\n"
        "}\n";
#else
    const std::string fs = std::string(hdr) +
        "uniform sampler2D uSrc;\nuniform float uScale;\nuniform int uH;\nout vec4 outColor;\n"
        "void main() {\n"
        "    ivec2 p = ivec2(gl_FragCoord.xy);\n"
        "    vec3 v = texelFetch(uSrc, ivec2(p.x, uH - 1 - p.y), 0).rgb;\n"   /* D3D rows run top-down */
        "    outColor = vec4(pow(max(v, 0.0), vec3(2.2)) * uScale, 1.0);\n"
        "}\n";
#endif
    gl_hdr_prog = vi_compile(vs.c_str(), fs.c_str());
    if (gl_hdr_prog == 0) {
        gl_hdr_prog_failed = true;
        return false;
    }
    gl_hdr_u_src = glGetUniformLocation(gl_hdr_prog, "uSrc");
    gl_hdr_u_scale = glGetUniformLocation(gl_hdr_prog, "uScale");
    gl_hdr_u_h = glGetUniformLocation(gl_hdr_prog, "uH");
    static const float quad[] = { -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f };
    /* leave the renderer's VAO and buffer bound: it sets attribute pointers into
     * whatever VAO is bound, and once overwrote this quad's (half a window drew) */
    GLint had_vao = 0, had_vbo = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &had_vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &had_vbo);
    glGenVertexArrays(1, &gl_hdr_vao);
    glGenBuffers(1, &gl_hdr_vbo);
    glBindVertexArray(gl_hdr_vao);
    glBindBuffer(GL_ARRAY_BUFFER, gl_hdr_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    const GLint pos = glGetAttribLocation(gl_hdr_prog, "aPos");
    glEnableVertexAttribArray((GLuint)pos);
    glVertexAttribPointer((GLuint)pos, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glBindVertexArray((GLuint)had_vao);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)had_vbo);
    return true;
}

/* the window-sized float target that stands in for framebuffer 0 */
static bool gl_hdr_window_target(uint32_t w, uint32_t h) {
    if (gl_hdr_fbo == 0) {
        glGenFramebuffers(1, &gl_hdr_fbo);
        glGenTextures(1, &gl_hdr_tex);
        glGenFramebuffers(1, &gl_hdr_out_fbo);
    }
    GLint had_tex = 0, had_fbo = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &had_tex);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &had_fbo);
    glBindTexture(GL_TEXTURE_2D, gl_hdr_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_HALF_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, gl_hdr_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl_hdr_tex, 0);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
#if defined(__APPLE__) && !TARGET_OS_TV
    /* MAC-007: the frame goes out through the window's own back buffer, so
     * there is no texture to share: this asks for the window's extended range */
    (void)gl_hdr_out_tex;
    ok = ok && gfx_hdr_dxgi_target(gfx_sdl_get_window(), w, h, 0);
#elif defined(__APPLE__)
    /* TV-006: the frame goes out through the surfaces the presenter makes at
     * this size; each is a texture's storage here, with its own framebuffer */
    (void)gl_hdr_out_tex;
    ok = ok && gfx_hdr_dxgi_target(gfx_sdl_get_window(), w, h, 0);
    for (int i = 0; ok && i < PORT_TVOS_HDR_SURFACES; i++) {
        if (gl_hdr_tv_tex[i] != 0) glDeleteTextures(1, &gl_hdr_tv_tex[i]);
        glGenTextures(1, &gl_hdr_tv_tex[i]);
        if (gl_hdr_tv_fbo[i] == 0) glGenFramebuffers(1, &gl_hdr_tv_fbo[i]);
        glBindTexture(GL_TEXTURE_2D, gl_hdr_tv_tex[i]);
        ok = portTvosHdrBindSurface(i) != 0;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER, gl_hdr_tv_fbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl_hdr_tv_tex[i], 0);
        ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }
    if (!ok) {
        gl_hdr_tv_failed = true;
        sysLogPrintf(LOG_WARNING, "HDR Output: unavailable, OpenGL ES made no %u x %u float target on a shared surface", w, h);
    }
#else
    /* a fresh shared texture each size: the presenter registers it */
    if (gl_hdr_out_tex != 0) glDeleteTextures(1, &gl_hdr_out_tex);
    glGenTextures(1, &gl_hdr_out_tex);
    ok = ok && gfx_hdr_dxgi_target(gfx_sdl_get_window(), w, h, gl_hdr_out_tex);
    if (ok) {
        glBindFramebuffer(GL_FRAMEBUFFER, gl_hdr_out_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl_hdr_out_tex, 0);
    }
#endif
    glBindTexture(GL_TEXTURE_2D, (GLuint)had_tex);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)had_fbo);
    gl_hdr_w = w;
    gl_hdr_h = h;
    return ok;
}

static void gl_hdr_stop(void) {
    if (!gl_hdr_on) return;
    gl_hdr_on = false;
    framebuffers[0].fbo = 0;
    gfx_hdr_dxgi_shutdown();
    gl_hdr_w = gl_hdr_h = 0;
#if defined(__APPLE__) && TARGET_OS_TV
    /* TV-006: a texture keeps its surface, 8 bytes a pixel of the screen */
    glDeleteTextures(PORT_TVOS_HDR_SURFACES, gl_hdr_tv_tex);
    for (int i = 0; i < PORT_TVOS_HDR_SURFACES; i++) gl_hdr_tv_tex[i] = 0;
#endif
}

#if defined(__APPLE__) && !TARGET_OS_TV
/* MAC-007: whether the window's back buffer took the float format it was
 * asked for (gfx_sdl2.cpp). Asked of the driver once, the first time HDR
 * Output is wanted, never again. */
static bool gl_hdr_mac_window_is_float(void) {
    static int is_float = -1;
    if (is_float < 0) {
        GLint had_fbo = 0, type = 0;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &had_fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_BACK_LEFT,
                                              GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE, &type);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)had_fbo);
        is_float = type == GL_FLOAT;
        sysLogPrintf(LOG_NOTE, "HDR Output: the window's back buffer is %s", is_float ? "float" : "not float");
    }
    return is_float != 0;
}
#endif

/* update_framebuffer_parameters(0): start, resize or stop HDR Output for this frame */
static void gl_hdr_sync(uint32_t w, uint32_t h) {
    /* GE_HDR_FLIP=N (audits): HDR Output is held off for every second N
     * frames, so a run switches it in play where no key can (an Apple TV) */
    static int flip = -1;
    if (flip < 0) {
        const char* frames = getenv("GE_HDR_FLIP");
        flip = frames != NULL ? atoi(frames) : 0;
    }
    const bool flipped_off = flip > 0 && (frame_count / (unsigned)flip) % 2 == 1;
#if defined(__APPLE__) && TARGET_OS_TV
    /* TV-006: OpenGL ES 3. Not while the weapon icons are made (FORK-019): the
     * stage reads its captures back as bytes, which OpenGL ES refuses of a
     * float target, so every capture was blank and the stage gave up. */
    const bool want = g_PortGraphicsRender.hdr_output && gfx_framebuffers_enabled && !flipped_off &&
                      !portIconStageActive();
#else
    /* Not with Player Windows (upstream 1.1.0): each window is drawn and swapped
     * by itself through GL's framebuffer 0, and this presenter has one window. */
    const bool want = g_PortGraphicsRender.hdr_output && gfx_framebuffers_enabled && !gl_es && !flipped_off &&
                      gfx_player_windows_active() < 2;
#endif
    if (!want) {
        gl_hdr_stop();
        g_PortGraphicsRender.hdr_state = PORT_HDR_OFF;
        gl_hdr_check_frame = 0;
        return;
    }
#if defined(__APPLE__) && !TARGET_OS_TV
    if (gfx_sdl_mac_hdr_needs_restart()) { /* MAC-007: the window is 8-bit, HDR Output being off at launch */
        gl_hdr_stop();
        g_PortGraphicsRender.hdr_state = PORT_HDR_RESTART;
        return;
    }
#endif
    if (gfx_hdr_dxgi_failed() || gl_hdr_prog_failed) {
        gl_hdr_stop();
        g_PortGraphicsRender.hdr_state = PORT_HDR_UNSUPPORTED;
        return;
    }
#if defined(__APPLE__) && TARGET_OS_TV
    if (gl_hdr_tv_failed) { /* TV-006 */
        gl_hdr_stop();
        g_PortGraphicsRender.hdr_state = PORT_HDR_UNSUPPORTED;
        return;
    }
#endif
#if defined(__APPLE__) && !TARGET_OS_TV
    if (!gl_hdr_mac_window_is_float()) { /* MAC-007 */
        gl_hdr_stop();
        g_PortGraphicsRender.hdr_state = PORT_HDR_UNSUPPORTED;
        return;
    }
#endif
    if (gl_hdr_check_frame == 0 || frame_count - gl_hdr_check_frame >= 120) {
        float peak = 0.0f, white = 0.0f;
        const bool was = gl_hdr_display;
        gl_hdr_display = gfx_hdr_dxgi_display(gfx_sdl_get_window(), &peak, &white);
#ifdef __APPLE__
        g_PortGraphicsRender.hdr_display_peak = 0; /* MAC-007, TV-006: unknown, as the field's contract says */
#else
        g_PortGraphicsRender.hdr_display_peak = (int)peak;
#endif
        if (gl_hdr_display != was || gl_hdr_check_frame == 0) {
#if defined(__APPLE__) && TARGET_OS_TV
            /* TV-006: tvOS says only whether HDR video can play; the headroom is the fixed one */
            sysLogPrintf(LOG_NOTE, "HDR Output: this Apple TV and its television %s HDR; highlights are taken to reach %.2f times white",
                         gl_hdr_display ? "can show" : "cannot show", peak);
#elif defined(__APPLE__)
            /* MAC-007: no nits on a Mac; the presenter gives the headroom now and the most it could be */
            sysLogPrintf(LOG_NOTE, "HDR Output: screen headroom %s, %.2f times white now, %.2f at most",
                         gl_hdr_display ? "available" : "none", peak, white);
#else
            sysLogPrintf(LOG_NOTE, "HDR Output: monitor HDR %s, peak %.0f nits, Windows SDR white %.0f nits",
                         gl_hdr_display ? "on" : "off", peak, white);
#endif
        }
        gl_hdr_check_frame = frame_count ? frame_count : 1;
    }
    static int force = -1; /* GE_HDR_FORCE=1: run the presenter on an SDR monitor too (audits) */
    if (force < 0) force = getenv("GE_HDR_FORCE") != NULL;
    if (!gl_hdr_display && !force) {
        gl_hdr_stop();
        g_PortGraphicsRender.hdr_state = PORT_HDR_SDR_DISPLAY;
        return;
    }
    if (!gl_hdr_program() || ((w != gl_hdr_w || h != gl_hdr_h) && !gl_hdr_window_target(w, h))) {
        gl_hdr_stop();
        g_PortGraphicsRender.hdr_state = PORT_HDR_UNSUPPORTED;
        return;
    }
    gl_hdr_on = true;
    framebuffers[0].fbo = gl_hdr_fbo;
    g_PortGraphicsRender.hdr_state = PORT_HDR_ACTIVE;
}

static bool gl_target_is_float(size_t fb_id) {
    return fb_id == 0 ? gl_hdr_on : framebuffers[fb_id].color_fmt == GL_RGBA16F;
}

/* gfx_sdl2.cpp swap_buffers_begin: present through DXGI; false = GL swaps as usual */
extern "C" bool gfx_opengl_hdr_present(int vsync) {
    if (!gl_hdr_on) return false;
    if (!gfx_hdr_dxgi_lock()) {
        gl_hdr_stop();
        return false;
    }
    GLint viewport[4], prog, vao, vbo, tex0, active, draw_fbo;
    GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST), scissor = glIsEnabled(GL_SCISSOR_TEST);
    GLboolean cull = glIsEnabled(GL_CULL_FACE), stencil = glIsEnabled(GL_STENCIL_TEST), cmask[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &vbo);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
#if defined(__APPLE__) && !TARGET_OS_TV
    GLint read_fbo = 0; /* MAC-007: both bindings change for the swap below */
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
#endif
    glGetBooleanv(GL_COLOR_WRITEMASK, cmask);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex0);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);    /* the frame's last draw may have left either on: */
    glDisable(GL_STENCIL_TEST); /* culling dropped half the quad */
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
#if defined(__APPLE__) && !TARGET_OS_TV
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); /* MAC-007: the window's own back buffer */
#elif defined(__APPLE__)
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gl_hdr_tv_fbo[gfx_sdl_tv_hdr_turn()]); /* TV-006: this frame's surface */
#else
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gl_hdr_out_fbo);
#endif
    glViewport(0, 0, (GLsizei)gl_hdr_w, (GLsizei)gl_hdr_h);
    glUseProgram(gl_hdr_prog);
    glBindVertexArray(gl_hdr_vao);
    glBindTexture(GL_TEXTURE_2D, gl_hdr_tex);
    glUniform1i(gl_hdr_u_src, 0);
#if defined(__APPLE__) && !TARGET_OS_TV
    glUniform1f(gl_hdr_u_scale, gfx_sdl_mac_edr_scale()); /* MAC-007: HDR Brightness */
#elif defined(__APPLE__)
    /* TV-006: HDR Brightness; a loading frame is shown black, a scale of nothing (gfx_sdl2.cpp) */
    glUniform1f(gl_hdr_u_scale, gfx_sdl_mac_frame_hidden() ? 0.0f : gfx_sdl_mac_edr_scale());
#else
    glUniform1f(gl_hdr_u_scale, (float)g_PortGraphicsRender.hdr_paper / 80.0f);
#endif
    glUniform1i(gl_hdr_u_h, (GLint)gl_hdr_h);
#if defined(__APPLE__) && !TARGET_OS_TV
    /* MAC-007: a loading frame stays the black its back buffer was just cleared to (gfx_sdl2.cpp) */
    if (!gfx_sdl_mac_frame_hidden())
#endif
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
#if defined(__APPLE__) && TARGET_OS_TV
    {
        /* TV-006: SDL's swap waits for the screen only after its own
         * framebuffer was drawn into; left alone, the game ran 83 frames a
         * second on a 60 Hz screen (measured), which the layer shows
         * unevenly. The layer covers it, so black. glClearBufferfv leaves
         * the clear colour as it is. */
        static const GLfloat black[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glClearBufferfv(GL_COLOR, 0, black);
    }
#endif
    glBindTexture(GL_TEXTURE_2D, (GLuint)tex0);
    glActiveTexture((GLenum)active);
    glBindVertexArray((GLuint)vao);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)vbo);
    glUseProgram((GLuint)prog);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    glColorMask(cmask[0], cmask[1], cmask[2], cmask[3]);
    if (blend) glEnable(GL_BLEND);
    if (depth) glEnable(GL_DEPTH_TEST);
    if (scissor) glEnable(GL_SCISSOR_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    if (stencil) glEnable(GL_STENCIL_TEST);
#if defined(__APPLE__) && !TARGET_OS_TV
    /* MAC-007: the frame is in the window's back buffer and the presenter is
     * SDL's swap. It is made from here because Apple's OpenGL shows a black
     * window when any framebuffer but the window's is bound at the swap, and
     * the renderer's own stays bound while HDR Output runs (measured on
     * macOS 27.2: the back buffer read back whole, and the screen was black). */
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
#elif defined(__APPLE__)
    glFlush(); /* TV-006: the surface's frame is on its way before the layer is given it */
#endif
    if (!gfx_hdr_dxgi_present(vsync)) {
        gl_hdr_stop();
        return false;
    }
#if defined(__APPLE__) && !TARGET_OS_TV
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
#endif
    return true;
}
