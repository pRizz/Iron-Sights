/* Enemy X-Ray (FORK-110): how the GL backend draws a batch inside the X-ray
 * span. port_wallhack_xray.c sends every marked figure twice, after the
 * rooms' opaque geometry: once in the mark pass and once in the ghost pass
 * (gfx_ge_xray, set by gfx_pc.cpp at G_NOOP 0x6A). Included by
 * gfx_opengl.cpp before gfx_opengl_draw_triangles.
 *
 * - Mark: no colour or depth is written. Where the figure passes LEQUAL, so
 *   it is the surface that shows, the stencil is set. The figure's positions
 *   are the ones its own drawing used, through the same program, so its depth
 *   compares equal with what that drawing stored.
 * - Ghost: where the stored depth is nearer than the figure (GREATER) and no
 *   figure has marked or ghosted the pixel, the figure's own colour is
 *   blended in, tinted: colour * tint + what is there * (1 - alpha). The
 *   stencil counts the pixel, so overlapping parts of a ghost blend once.
 *
 * The first batch drawn after the span clears the stencil, which the decal
 * clip below expects to find at zero. No GL state is asked for: the depth and
 * blend states are put back from what the backend last set. */
extern int gfx_ge_xray;

static bool gl_xray_marks; /* the span left marks in the stencil */

/* The ghost's tint over the figure's own colour, and how much of what is
 * behind it stays. */
#define GL_XRAY_TINT_R 1.0f
#define GL_XRAY_TINT_G 0.42f
#define GL_XRAY_TINT_B 0.36f
#define GL_XRAY_ALPHA 0.8f

/* True when the batch was an X-ray pass's and has been drawn. */
static bool gl_xray_draw(const float buf_vbo[], size_t buf_vbo_len, size_t buf_vbo_num_tris) {
    if (gfx_ge_xray == 0) {
        if (gl_xray_marks) {
            gl_xray_marks = false;
            glDisable(GL_SCISSOR_TEST); /* as gfx_opengl_clear_framebuffer: the scissor is on between draws */
            glStencilMask(0xFF);
            glClearStencil(0);
            glClear(GL_STENCIL_BUFFER_BIT);
            glEnable(GL_SCISSOR_TEST);
        }
        return false;
    }
    if (buf_vbo_num_tris == 0) return true;

    gl_gpuprof_mark(GPS_XRAY); /* FORK-130 */
    gl_xray_marks = true;
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * buf_vbo_len, buf_vbo, GL_STREAM_DRAW);
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    if (gfx_ge_xray == 1) {
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    } else {
        glDepthFunc(GL_GREATER);
        glStencilFunc(GL_EQUAL, 0, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glEnable(GL_BLEND);
        glBlendColor(GL_XRAY_TINT_R * GL_XRAY_ALPHA, GL_XRAY_TINT_G * GL_XRAY_ALPHA, GL_XRAY_TINT_B * GL_XRAY_ALPHA,
                     GL_XRAY_ALPHA);
        glBlendFunc(GL_CONSTANT_COLOR, GL_ONE_MINUS_CONSTANT_ALPHA);
    }
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(3 * buf_vbo_num_tris));
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_STENCIL_TEST);
    gfx_opengl_set_use_alpha(gl_xray_alpha[0], gl_xray_alpha[1]);
    gfx_opengl_set_depth_mode(ge_dm_args[0], ge_dm_args[1], ge_dm_args[2], ge_dm_args[3], ge_dm_zmode);
    return true;
}
