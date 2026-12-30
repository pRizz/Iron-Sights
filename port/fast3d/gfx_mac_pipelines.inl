/**
 * gfx_mac_pipelines.inl - Metal pipelines built while loading (FORK-134).
 *
 * Apple's OpenGL draws through Metal. A GL program has no Metal pipeline until
 * it first draws, and the pipeline is for that program with one vertex layout,
 * one blend state and one target's formats and sample count. Building one
 * takes 5 to 40 ms inside the draw call, on the first launch after an install,
 * an update of the game or of macOS, and for a target the anti-aliasing or
 * HDR setting has just changed; macOS then keeps it for later launches. The
 * shader prewarm compiles programs and draws nothing, so each program's first
 * draw was a stall in play: 47 draws of 1 ms or more over the stages on a new
 * install, 26 of them of 12 ms or more.
 *
 * While a stage loads (the title at boot included), every combiner program is
 * drawn once here: one triangle with all its corners at one point, which no
 * pixel sees, with the program's own vertex layout and the blend state its
 * options give it, into the scene's target. Its room-cache twin is drawn the
 * same way into a small target with the level cube's formats when the level
 * cube is in use (the cube itself is first made when a gun or a pane first
 * shows, which can be in play), and into the scene when rooms are drawn from
 * the cache. A program is drawn again only when a target it was drawn into
 * has changed its formats. The Gun Glint and Glass Reflections passes, which
 * first draw when a gun or a pane first shows, are drawn the same way through
 * their own draw functions.
 *
 * UPS-004 (FORK-148): upstream 1.1.0's solid-core pass (gfx_dxlu.inl) draws
 * the opaque texels of a cut-out surface with blending off, through a program
 * whose options say it blends (SHADER_OPT_GE_XLU_CUT with SHADER_OPT_ALPHA).
 * That is a second pipeline for the program, and its first use was a 52.6 ms
 * frame in Bunker 1. Each such program, 23 of the 119 listed, is drawn here
 * a second time with blending off, wherever it is drawn with it on.
 *
 * Not covered: a program the shader list does not have (compiled in play, as
 * before, and listed for the next run), the fork's other passes (bloom,
 * X-ray, exposure, grade, HDR), the decal clip's two passes that write no
 * colour (a bullet hole's and a scorch mark's programs, about 9 ms each:
 * drawing all 59 blending programs that way would add some 0.6 s to a first
 * launch), and a setting changed during play, which takes effect here at the
 * next load.
 *
 *   GE_PIPELINES_AHEAD=0   leave every pipeline to its first draw, as before
 *   GE_LOAD_AHEAD without part 2 does the same
 *
 * What is left shows in a late-load log: with GE_LATELOG set, every draw call
 * is timed, and one of GL_MAC_PIPE_SLOW_US or more during play is a late event
 * of kind "pipelines" naming its program and target (port_late_loads.c,
 * scripts/port/late_load_audit.py). Without GE_LATELOG no draw is timed.
 */

#define GL_MAC_PIPE_ATTRIBS 16 /* GL_MAX_VERTEX_ATTRIBS of a 4.1 context */
#define GL_MAC_PIPE_SLOW_US 1000ull
#define GL_MAC_PIPE_FLOATS (3 * (GL_RET_MAX_STREAM_FLOATS + GL_RET_HEADER_FLOATS))

static struct GlMacPipelines {
    int on = -1;
    GLuint vao = 0, vbo = 0;
    GLuint cube_fbo = 0, cube_tex = 0, cube_depth = 0; /* the level cube's formats, 4x4 */
    size_t pool_size = 0, twin_count = 0; /* the programs and twins the last walk saw */
    uint32_t scene_key = 0, cube_key = 0;
    bool rooms_retained = false;
} gl_mac_pipe;

/* What a pipeline takes from a target: its colour format, its samples and its
 * depth buffer. Never 0, which is a program not yet drawn. */
static uint32_t gl_mac_pipe_scene_key(void) {
    const Framebuffer& fb = framebuffers[current_framebuffer];
    if (fb.fbo == 0) {
        return 1; /* the window */
    }
    return 2u | ((uint32_t)fb.color_fmt << 12) | (fb.msaa_level << 4) | (fb.msaa_is_texture ? 8u : 0u)
         | (fb.has_depth_buffer ? 4u : 0u);
}

/* Three corners at one point, for any vertex layout here. */
static const float gl_mac_pipe_zeros[GL_MAC_PIPE_FLOATS] = { 0 };
static_assert(3 * (int)kGlassFloats <= GL_MAC_PIPE_FLOATS && 3 * (int)kGlintFloats <= GL_MAC_PIPE_FLOATS,
              "a pass's vertices fit the zeros");

static void gl_mac_pipe_scratch(void) {
    if (gl_mac_pipe.vao != 0) {
        return;
    }
    glGenVertexArrays(1, &gl_mac_pipe.vao);
    glGenBuffers(1, &gl_mac_pipe.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, gl_mac_pipe.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(gl_mac_pipe_zeros), gl_mac_pipe_zeros, GL_STATIC_DRAW);
}

/* A target with the formats of the level cube's (gfx_opengl_env_cube_begin in
 * gfx_screen_env.inl): a pipeline takes a target's formats, not its size. If
 * the two ever differ, a cold audit names each twin's draw into the level
 * cube as a late event. */
static void gl_mac_pipe_scratch_cube(void) {
    if (gl_mac_pipe.cube_fbo != 0) {
        return;
    }
    GLint had_tex = 0, had_rbo = 0, had_fbo = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &had_tex);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &had_rbo);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &had_fbo);
    glGenTextures(1, &gl_mac_pipe.cube_tex);
    glBindTexture(GL_TEXTURE_2D, gl_mac_pipe.cube_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenRenderbuffers(1, &gl_mac_pipe.cube_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, gl_mac_pipe.cube_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 4, 4);
    glGenFramebuffers(1, &gl_mac_pipe.cube_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, gl_mac_pipe.cube_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl_mac_pipe.cube_tex, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, gl_mac_pipe.cube_depth);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)had_fbo);
    glBindTexture(GL_TEXTURE_2D, (GLuint)had_tex);
    glBindRenderbuffer(GL_RENDERBUFFER, (GLuint)had_rbo);
}

/* One triangle of three equal corners with `program`, its `count` attributes
 * read from the scratch buffer as the real draws read theirs. */
static void gl_mac_pipe_draw(GLuint program, bool blend, int count, const GLint* locations, const uint8_t* sizes,
                             const uint8_t* offsets, size_t stride_floats) {
    for (GLuint i = 0; i < GL_MAC_PIPE_ATTRIBS; i++) {
        glDisableVertexAttribArray(i);
    }
    size_t pos = 0;
    for (int i = 0; i < count; i++) {
        if (locations[i] >= 0) {
            glEnableVertexAttribArray((GLuint)locations[i]);
            glVertexAttribPointer((GLuint)locations[i], sizes[i], GL_FLOAT, GL_FALSE,
                                  (GLsizei)(stride_floats * sizeof(float)),
                                  (void*)((offsets != nullptr ? offsets[i] : pos) * sizeof(float)));
        }
        pos += sizes[i];
    }
    if (blend) {
        glEnable(GL_BLEND);
    } else {
        glDisable(GL_BLEND);
    }
    glUseProgram(program);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

/* gfx_pc.cpp, render thread, each frame after the shader prewarm: while a
 * stage loads, draw every program not yet drawn into the targets as they are
 * now. `level_cube`: the room cache is on, if only for the level cube, so the
 * twins draw into that. `rooms_retained`: rooms are drawn from the room cache
 * ([display] room_cache = 2), so the twins draw into the scene too. */
extern "C" void gfx_opengl_pipelines_ahead(bool level_cube, bool rooms_retained) {
    if (portLateLoadActive()) {
        return; /* never in play */
    }
    if (gl_mac_pipe.on < 0) {
        const char* maybe_off = getenv("GE_PIPELINES_AHEAD");
        gl_mac_pipe.on = !(maybe_off != nullptr && maybe_off[0] == '0') && portLoadAheadPart(2);
    }
    if (!gl_mac_pipe.on) {
        return;
    }
    const uint32_t scene_key = gl_mac_pipe_scene_key();
    const uint32_t cube_key = level_cube ? 1u : 0u;
    if (scene_key == gl_mac_pipe.scene_key && cube_key == gl_mac_pipe.cube_key
        && rooms_retained == gl_mac_pipe.rooms_retained && shader_program_pool.size() == gl_mac_pipe.pool_size
        && gl_ret_programs.size() == gl_mac_pipe.twin_count) {
        return; /* nothing has changed since the last walk */
    }

    const unsigned long long t0 = portProfNow();
    const GLuint scene_fbo = framebuffers[current_framebuffer].fbo;
    const bool passes = scene_key != gl_mac_pipe.scene_key; /* the scene's target is new: its passes too */
    unsigned drawn = 0;
    bool saved = false;
    GLint had_program = 0, had_vao = 0, had_buffer = 0, had_blend[4] = { 0, 0, 0, 0 };
    GLboolean had_mask[4] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
    bool had_blend_on = false;
    for (auto& entry : shader_program_pool) {
        struct ShaderProgram& prg = entry.second;
        auto twin = gl_ret_programs.find(&prg);
        GlRetainedProgram* maybe_twin = (twin != gl_ret_programs.end() && twin->second.program != 0) ? &twin->second : nullptr;
        const uint32_t twin_scene_key = (maybe_twin != nullptr && rooms_retained) ? scene_key : 0;
        const uint32_t twin_cube_key = maybe_twin != nullptr ? cube_key : 0;
        const bool scene = prg.mac_pipe_keys[0] != scene_key;
        const bool twin_scene = twin_scene_key != 0 && prg.mac_pipe_keys[1] != twin_scene_key;
        const bool twin_cube = twin_cube_key != 0 && prg.mac_pipe_keys[2] != twin_cube_key;
        if (!scene && !twin_scene && !twin_cube) {
            continue;
        }
        if (!saved) {
            saved = true;
            gl_ret_restore(); /* a retained draw's program and arrays are put back first */
            glGetIntegerv(GL_CURRENT_PROGRAM, &had_program);
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &had_vao);
            glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &had_buffer);
            glGetIntegerv(GL_BLEND_SRC_RGB, &had_blend[0]);
            glGetIntegerv(GL_BLEND_DST_RGB, &had_blend[1]);
            glGetIntegerv(GL_BLEND_SRC_ALPHA, &had_blend[2]);
            glGetIntegerv(GL_BLEND_DST_ALPHA, &had_blend[3]);
            glGetBooleanv(GL_COLOR_WRITEMASK, had_mask);
            had_blend_on = glIsEnabled(GL_BLEND) != GL_FALSE;
            gl_mac_pipe_scratch();
            glBindVertexArray(gl_mac_pipe.vao);
            glBindBuffer(GL_ARRAY_BUFFER, gl_mac_pipe.vbo);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); /* gfx_opengl_set_use_alpha's, without modulate */
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        }
        const bool blend = (prg.shader_id1 & SHADER_OPT_ALPHA) != 0; /* gfx_pc.cpp: use_alpha is that option */
        /* the solid-core pass's second pipeline: the same draw with blending off (see the top of this file) */
        const bool core = blend && (prg.shader_id1 & SHADER_OPT_GE_XLU_CUT) != 0;
        if (scene) {
            gl_mac_pipe_draw(prg.opengl_program_id, blend, prg.num_attribs, prg.attrib_locations, prg.attrib_sizes,
                             nullptr, prg.num_floats);
            if (core) {
                gl_mac_pipe_draw(prg.opengl_program_id, false, prg.num_attribs, prg.attrib_locations,
                                 prg.attrib_sizes, nullptr, prg.num_floats);
                drawn++;
            }
            prg.mac_pipe_keys[0] = scene_key;
            drawn++;
        }
        if (twin_scene) {
            gl_mac_pipe_draw(maybe_twin->program, blend, maybe_twin->num_attribs, maybe_twin->attrib_locations,
                             maybe_twin->attrib_sizes, maybe_twin->attrib_offsets, (size_t)prg.num_floats + 4);
            if (core) {
                gl_mac_pipe_draw(maybe_twin->program, false, maybe_twin->num_attribs, maybe_twin->attrib_locations,
                                 maybe_twin->attrib_sizes, maybe_twin->attrib_offsets, (size_t)prg.num_floats + 4);
                drawn++;
            }
            prg.mac_pipe_keys[1] = twin_scene_key;
            drawn++;
        }
        if (twin_cube) {
            gl_mac_pipe_scratch_cube();
            glBindFramebuffer(GL_FRAMEBUFFER, gl_mac_pipe.cube_fbo);
            gl_mac_pipe_draw(maybe_twin->program, blend, maybe_twin->num_attribs, maybe_twin->attrib_locations,
                             maybe_twin->attrib_sizes, maybe_twin->attrib_offsets, (size_t)prg.num_floats + 4);
            if (core) {
                gl_mac_pipe_draw(maybe_twin->program, false, maybe_twin->num_attribs, maybe_twin->attrib_locations,
                                 maybe_twin->attrib_sizes, maybe_twin->attrib_offsets, (size_t)prg.num_floats + 4);
                drawn++;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, scene_fbo);
            prg.mac_pipe_keys[2] = twin_cube_key;
            drawn++;
        }
    }
    gl_mac_pipe.scene_key = scene_key;
    gl_mac_pipe.cube_key = cube_key;
    gl_mac_pipe.rooms_retained = rooms_retained;
    gl_mac_pipe.pool_size = shader_program_pool.size();
    gl_mac_pipe.twin_count = gl_ret_programs.size();
    if (saved) {
        glColorMask(had_mask[0], had_mask[1], had_mask[2], had_mask[3]);
        glBlendFuncSeparate((GLenum)had_blend[0], (GLenum)had_blend[1], (GLenum)had_blend[2], (GLenum)had_blend[3]);
        if (had_blend_on) {
            glEnable(GL_BLEND);
        } else {
            glDisable(GL_BLEND);
        }
        glBindVertexArray((GLuint)had_vao);
        glBindBuffer(GL_ARRAY_BUFFER, (GLuint)had_buffer);
        glUseProgram((GLuint)had_program);
    }
    if (passes) {
        /* each compiles its program if this is its first call, and puts back every state it touches */
        gfx_opengl_glint_draw(gl_mac_pipe_zeros, 3);
        gfx_opengl_glass_draw(gl_mac_pipe_zeros, 3, false, false);
        drawn += 2;
    }
    if (drawn == 0) {
        return;
    }
    const unsigned long long us = portProfNow() - t0;
    printf("ge: pipelines: %u drawn ahead of use in %llu.%llu ms (scene %x%s%s)\n", drawn, us / 1000, (us / 100) % 10,
           (unsigned)scene_key, cube_key ? ", level cube" : "", rooms_retained ? ", rooms from the cache" : "");
    fflush(stdout);
}

/* ---- the watch: slow draw calls during play, for the late-load log ---- */

extern "C" void portLateLoadNote(const char* kind, unsigned long long us, const char* fmt, ...); /* port_late_loads.c */

static struct {
    decltype(glad_glDrawArrays) DrawArrays;
    decltype(glad_glDrawElements) DrawElements;
} gl_mac_pipe_real;

/* The bound program and target by what they are, for a log line. */
static void gl_mac_pipe_note(unsigned long long us) {
    GLint program = 0, fbo = 0;
    char name[48];
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbo);
    snprintf(name, sizeof(name), "pass %d", (int)program);
    for (auto& entry : shader_program_pool) {
        if (entry.second.opengl_program_id == (GLuint)program) {
            snprintf(name, sizeof(name), "%016llx %08x", (unsigned long long)entry.first.first, (unsigned)entry.first.second);
        }
    }
    for (auto& entry : gl_ret_programs) {
        if (entry.second.program == (GLuint)program) {
            snprintf(name, sizeof(name), "twin %016llx %08x", (unsigned long long)entry.first->shader_id0,
                     (unsigned)entry.first->shader_id1);
        }
    }
    portLateLoadNote("pipelines", us, "%s into %s%s", name,
                     (GLuint)fbo == framebuffers[current_framebuffer].fbo ? "the scene"
                     : (gl_cube_fbo != 0 && (GLuint)fbo == gl_cube_fbo) ? "the level cube" : "another target",
                     glIsEnabled(GL_BLEND) ? ", blending" : "");
}

static void APIENTRY gl_mac_pipe_DrawArrays(GLenum mode, GLint first, GLsizei count) {
    if (!portLateLoadActive()) {
        gl_mac_pipe_real.DrawArrays(mode, first, count);
        return;
    }
    const unsigned long long t0 = portProfNow();
    gl_mac_pipe_real.DrawArrays(mode, first, count);
    const unsigned long long us = portProfNow() - t0;
    if (us >= GL_MAC_PIPE_SLOW_US) {
        gl_mac_pipe_note(us);
    }
}

static void APIENTRY gl_mac_pipe_DrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices) {
    if (!portLateLoadActive()) {
        gl_mac_pipe_real.DrawElements(mode, count, type, indices);
        return;
    }
    const unsigned long long t0 = portProfNow();
    gl_mac_pipe_real.DrawElements(mode, count, type, indices);
    const unsigned long long us = portProfNow() - t0;
    if (us >= GL_MAC_PIPE_SLOW_US) {
        gl_mac_pipe_note(us);
    }
}

/* gfx_opengl_init, after glad loads: only a run that writes a late-load log times its draws. */
static void gl_mac_pipe_watch_install(void) {
    const char* maybe_log = getenv("GE_LATELOG");
    if (maybe_log == nullptr || maybe_log[0] == '\0' || glad_glDrawArrays == gl_mac_pipe_DrawArrays) {
        return;
    }
    gl_mac_pipe_real.DrawArrays = glad_glDrawArrays;
    gl_mac_pipe_real.DrawElements = glad_glDrawElements;
    glad_glDrawArrays = gl_mac_pipe_DrawArrays;
    glad_glDrawElements = gl_mac_pipe_DrawElements;
}
