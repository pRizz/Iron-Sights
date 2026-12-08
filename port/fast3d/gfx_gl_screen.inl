/**
 * gfx_gl_screen.inl - on tvOS the screen is SDL's framebuffer, not 0 (TV-002).
 *
 * On every other platform framebuffer 0 is the window, and the renderer and
 * its passes say "the screen" by binding 0, by comparing a saved binding with
 * 0 and by reading GL_BACK. SDL on UIKit draws into a framebuffer object of
 * its own (EAGL has no default framebuffer), so there a bind of 0 leaves no
 * framebuffer at all: every draw fails with GL_INVALID_FRAMEBUFFER_OPERATION
 * and the picture stays black (scripts/port/apple_tv_tv_002.md, Task 4).
 *
 * This file sits between glad's pointers and the driver, below the state
 * shadow (gfx_gl_shadow.inl), so the renderer keeps meaning the screen by 0:
 * a bind of 0 binds SDL's framebuffer, a binding query that would answer
 * SDL's framebuffer answers 0, and GL_BACK or GL_FRONT read from it is its
 * colour attachment. Installed on tvOS only, after glad loads and before the
 * shadow, when the context's framebuffer is not 0; nothing else compiles it.
 *
 * SDL presents the frame with whatever renderbuffer is bound (its swap leaves
 * the rebinding to code that binds another), and the renderer binds its own,
 * so the present failed with GL_INVALID_OPERATION and nothing was shown.
 * gfx_opengl_screen_before_swap() binds SDL's colour renderbuffer again,
 * through the shadow so its record stays true, just before the swap.
 */

static GLuint gl_screen_fbo;   /* SDL's framebuffer: what 0 means */
static GLuint gl_screen_read;  /* the framebuffer bound for reading, as the driver has it */
static GLuint gl_screen_color; /* SDL's colour renderbuffer, the one it presents */

static struct GlScreenReal {
    decltype(glad_glBindFramebuffer) BindFramebuffer;
    decltype(glad_glGetIntegerv) GetIntegerv;
    decltype(glad_glReadBuffer) ReadBuffer;
} gl_screen_real;

static void APIENTRY gl_screen_BindFramebuffer(GLenum target, GLuint framebuffer) {
    if (framebuffer == 0) {
        framebuffer = gl_screen_fbo;
    }
    if (target == GL_FRAMEBUFFER || target == GL_READ_FRAMEBUFFER) {
        gl_screen_read = framebuffer;
    }
    gl_screen_real.BindFramebuffer(target, framebuffer);
}

static void APIENTRY gl_screen_GetIntegerv(GLenum pname, GLint* data) {
    gl_screen_real.GetIntegerv(pname, data);
    /* GL_FRAMEBUFFER_BINDING is GL_DRAW_FRAMEBUFFER_BINDING's value */
    if ((pname == GL_DRAW_FRAMEBUFFER_BINDING || pname == GL_READ_FRAMEBUFFER_BINDING) && data != nullptr
        && (GLuint)data[0] == gl_screen_fbo) {
        data[0] = 0;
    }
}

static void APIENTRY gl_screen_ReadBuffer(GLenum mode) {
    if ((mode == GL_BACK || mode == GL_FRONT) && gl_screen_read == gl_screen_fbo) {
        mode = GL_COLOR_ATTACHMENT0;
    }
    gl_screen_real.ReadBuffer(mode);
}

static void gl_screen_install(void) {
    GLint bound = 0, color = 0;
    glad_glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
    if (bound <= 0 || glad_glBindFramebuffer == nullptr || glad_glReadBuffer == nullptr) {
        return;
    }
    /* SDL's view leaves its colour renderbuffer bound once it has made it */
    glad_glGetIntegerv(GL_RENDERBUFFER_BINDING, &color);
    gl_screen_color = (GLuint)color;
    gl_screen_fbo = gl_screen_read = (GLuint)bound;
    gl_screen_real.BindFramebuffer = glad_glBindFramebuffer;
    gl_screen_real.GetIntegerv = glad_glGetIntegerv;
    gl_screen_real.ReadBuffer = glad_glReadBuffer;
    glad_glBindFramebuffer = gl_screen_BindFramebuffer;
    glad_glGetIntegerv = gl_screen_GetIntegerv;
    glad_glReadBuffer = gl_screen_ReadBuffer;
    sysLogPrintf(LOG_NOTE, "GL: the screen is SDL's framebuffer %u, presenting renderbuffer %u", gl_screen_fbo,
                 gl_screen_color);
}

extern "C" void gfx_opengl_screen_before_swap(void) {
    if (gl_screen_color != 0) {
        glBindRenderbuffer(GL_RENDERBUFFER, gl_screen_color);
    }
}
