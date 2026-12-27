/* UPS-000's Mac probe (scripts/port/upstream_1_1_0_ups_000.md, M1 to M8): what
 * SDL3 does on a Mac that the fork's SDL2 code relies on today. It is not the
 * game and holds none of its code or data. scripts/port/sdl3_probe.py builds
 * and runs it; probe_mac_window.m is its AppKit part.
 *
 * It is shaped as the game is: the main thread makes the window and the
 * OpenGL 4.1 core context and pumps events, and a render thread takes the
 * context, draws and swaps (port/src/video.c, portRenderThreadProc). Each
 * question prints a line, `probe: M3: yes: ...` or `probe: M3: no: ...`.
 *
 *     probe_mac            hidden: the window is made and never shown
 *     probe_mac control    hidden, with SDL's context update left synchronous
 *     probe_mac sitting    a window, and steps for a person (probe_mac_sitting.c)
 *     probe_mac sitting hdr     the sitting's brightness step alone (M4)
 *     probe_mac sitting-check   the sitting's steps with no window shown, each
 *                               left to its deadline: only that they start and end
 */
#include "probe_mac.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define RESIZE_CYCLES 20
#define WAIT_MS 2000

SDL_Window *gWindow;
SDL_AtomicInt gScene;
static SDL_GLContext sContext;
static SDL_AtomicInt sFrames, sStop, sPixelW, sPixelH, sShotAsked;
static struct shot { int width, height, background, triangle, other; unsigned char centre[4]; } sShot;
static char sGlVersion[96];

void answer(const char *question, bool yes, const char *format, ...)
{
    char text[600];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    printf("probe: %s: %s: %s\n", question, yes ? "yes" : "no", text);
    fflush(stdout);
}

void note(const char *format, ...)
{
    char text[600];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    printf("probe: note: %s\n", text);
    fflush(stdout);
}

void *ns_window(SDL_Window *window)
{
    return SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
}

/* main thread: the drawable's size, kept for the render thread, as the game's
 * mac_read_window_metrics does. */
void read_metrics(void)
{
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(gWindow, &width, &height);
    SDL_SetAtomicInt(&sPixelW, width);
    SDL_SetAtomicInt(&sPixelH, height);
}

static GLuint shader(GLenum kind, const char *source)
{
    GLuint made = glCreateShader(kind);
    glShaderSource(made, 1, &source, NULL);
    glCompileShader(made);
    return made;
}

/* The triangle's colours are multiplied by `gain`, and scene 1 draws two
 * halves, white and twice white, for the HDR step of the sitting. */
static GLuint triangle_setup(GLint *gain)
{
    static const GLfloat corners[] = { -0.8f, -0.8f, 1, 0, 0, 0.8f, -0.8f, 0, 1, 0, 0.0f, 0.8f, 0, 0, 1 };
    GLuint buffer, array, program = glCreateProgram();
    glAttachShader(program, shader(GL_VERTEX_SHADER, "#version 410 core\nin vec2 p; in vec3 c; out vec3 v;"
                                                     "void main(){ v = c; gl_Position = vec4(p, 0.0, 1.0); }"));
    glAttachShader(program, shader(GL_FRAGMENT_SHADER, "#version 410 core\nuniform float gain;"
                                                       "in vec3 v; out vec4 o; void main(){ o = vec4(v * gain, 1.0); }"));
    glBindAttribLocation(program, 0, "p");
    glBindAttribLocation(program, 1, "c");
    glLinkProgram(program);
    *gain = glGetUniformLocation(program, "gain");
    glGenVertexArrays(1, &array);
    glBindVertexArray(array);
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)(2 * sizeof(GLfloat)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    return program;
}

/* M7: the whole back buffer read back and sorted into the background's
 * colour, the triangle's colours and anything else. */
static void take_shot(int width, int height)
{
    unsigned char *pixels = SDL_malloc((size_t)width * height * 4);
    int at;
    if (pixels == NULL) return;
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    sShot.width = width;
    sShot.height = height;
    for (at = 0; at < width * height; at++) {
        const unsigned char *pixel = pixels + 4 * at;
        if (pixel[0] == 13 && pixel[1] == 13 && pixel[2] == 51) sShot.background++;
        else if (pixel[0] + pixel[1] + pixel[2] >= 200) sShot.triangle++;
        else sShot.other++;
    }
    memcpy(sShot.centre, pixels + 4 * ((height / 3) * width + width / 2), 4);
    SDL_free(pixels);
}

static int SDLCALL render_thread(void *data)
{
    GLint gain = -1;
    GLuint program;
    (void)data;
    if (!SDL_GL_MakeCurrent(gWindow, sContext)) {
        note("render thread: SDL_GL_MakeCurrent failed: %s", SDL_GetError());
        return 1;
    }
    program = triangle_setup(&gain);
    SDL_strlcpy(sGlVersion, (const char *)glGetString(GL_VERSION), sizeof(sGlVersion));
    while (!SDL_GetAtomicInt(&sStop)) {
        const int width = SDL_GetAtomicInt(&sPixelW), height = SDL_GetAtomicInt(&sPixelH);
        glViewport(0, 0, width, height);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(13.0f / 255.0f, 13.0f / 255.0f, 51.0f / 255.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (SDL_GetAtomicInt(&gScene) == 1) { /* left half white, right half twice white */
            glEnable(GL_SCISSOR_TEST);
            glScissor(0, 0, width / 2, height);
            glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            glScissor(width / 2, 0, width - width / 2, height);
            glClearColor(2.0f, 2.0f, 2.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
        } else {
            glUseProgram(program);
            glUniform1f(gain, 1.0f);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        if (SDL_CompareAndSwapAtomicInt(&sShotAsked, 1, 2)) {
            take_shot(width, height);
            SDL_SetAtomicInt(&sShotAsked, 3);
        }
        SDL_GL_SwapWindow(gWindow);
        SDL_AddAtomicInt(&sFrames, 1);
    }
    SDL_GL_MakeCurrent(gWindow, NULL);
    return 0;
}

void pump(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || event.type == SDL_EVENT_WINDOW_RESIZED) read_metrics();
        sitting_event(&event);
    }
}

/* Waits for the render thread to reach FRAME; with PUMPING false the main
 * thread services nothing meanwhile, as the game's does while it waits for
 * its render thread at a quit or a full frame slot. */
static bool wait_frames(int frame, bool pumping)
{
    const Uint64 deadline = SDL_GetTicks() + WAIT_MS;
    while (SDL_GetAtomicInt(&sFrames) < frame) {
        if (SDL_GetTicks() > deadline) return false;
        if (pumping) pump();
        SDL_Delay(1);
    }
    return true;
}

bool make_window(const char *title, bool hidden, bool floatBuffer)
{
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_FLOATBUFFERS, floatBuffer ? 1 : 0);
    gWindow = SDL_CreateWindow(title, 640, 480, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE |
                               SDL_WINDOW_HIGH_PIXEL_DENSITY | (hidden ? SDL_WINDOW_HIDDEN : 0));
    if (gWindow == NULL) return false;
    sContext = SDL_GL_CreateContext(gWindow);
    if (sContext == NULL) return false;
    SDL_GL_SetSwapInterval(1);
    read_metrics();
    return true;
}

SDL_Thread *start_render_thread(void)
{
    SDL_SetAtomicInt(&sStop, 0);
    SDL_SetAtomicInt(&sFrames, 0);
    SDL_GL_MakeCurrent(gWindow, NULL); /* the render thread owns the context from here */
    return SDL_CreateThread(render_thread, "probe-render", NULL);
}

void stop_render_thread(SDL_Thread *thread)
{
    const Uint64 deadline = SDL_GetTicks() + WAIT_MS;
    const int before = SDL_GetAtomicInt(&sFrames);
    SDL_SetAtomicInt(&sStop, 1);
    /* a swap that waits for the main thread is let through, then the join */
    while (SDL_GetAtomicInt(&sFrames) == before && SDL_GetTicks() < deadline) { pump(); SDL_Delay(1); }
    SDL_WaitThread(thread, NULL);
    SDL_GL_MakeCurrent(gWindow, sContext);
}

/* M3 and M6: the NSWindow behind the SDL window, and the sizes both give. */
static void window_questions(void)
{
    struct probe_ns ns;
    int points[2] = { 0 }, pixels[2] = { 0 }, plain[4] = { 0 };
    SDL_Window *other;
    const bool found = probe_ns_read(ns_window(gWindow), &ns);
    answer("M3", found && strcmp(ns.title, "SDL3 probe") == 0,
           "SDL_PROP_WINDOW_COCOA_WINDOW_POINTER is %s NSWindow titled \"%s\", content view %s, layer %d, "
           "fullscreen %d, scale %.1f, screen headroom %.2f of %.2f, pointer over it %d",
           found ? "an" : "not an", ns.title, ns.viewClass, (int)ns.hasLayer, (int)ns.fullScreen, ns.scale,
           ns.headroom, ns.potential, (int)ns.pointerOver);
    SDL_GetWindowSize(gWindow, &points[0], &points[1]);
    SDL_GetWindowSizeInPixels(gWindow, &pixels[0], &pixels[1]);
    /* what a run with GE_WINDOW set asks for: one pixel a point */
    SDL_GL_ResetAttributes();
    other = SDL_CreateWindow("SDL3 probe (one pixel a point)", 640, 480, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (other != NULL) {
        SDL_GetWindowSize(other, &plain[0], &plain[1]);
        SDL_GetWindowSizeInPixels(other, &plain[2], &plain[3]);
        SDL_DestroyWindow(other);
    }
    answer("M6", found && points[0] == (int)ns.pointsW && points[1] == (int)ns.pointsH &&
           pixels[0] == (int)ns.pixelsW && pixels[1] == (int)ns.pixelsH && pixels[0] == (int)(points[0] * ns.scale),
           "SDL_GetWindowSize %dx%d and SDL_GetWindowSizeInPixels %dx%d (pixel density %.1f); the NSView has "
           "%.0fx%.0f points and %.0fx%.0f pixels at scale %.1f; without SDL_WINDOW_HIGH_PIXEL_DENSITY %dx%d "
           "points are %dx%d pixels", points[0], points[1], pixels[0], pixels[1],
           (double)SDL_GetWindowPixelDensity(gWindow), ns.pointsW, ns.pointsH, ns.pixelsW, ns.pixelsH, ns.scale,
           plain[0], plain[1], plain[2], plain[3]);
}

/* M2: frames from the render thread, then waits right after a resize in which
 * the main thread services nothing. With SDL's context update synchronous
 * such a wait can never end; the control run counts how many do not. */
static void thread_questions(bool control)
{
    int cycle, stuck = 0;
    SDL_Thread *thread = start_render_thread();
    const bool drew = thread != NULL && wait_frames(60, true);
    SDL_SetAtomicInt(&sShotAsked, 1);
    wait_frames(SDL_GetAtomicInt(&sFrames) + 3, true);
    for (cycle = 0; drew && cycle < RESIZE_CYCLES; cycle++) {
        SDL_SetWindowSize(gWindow, 640 + 32 * (cycle % 2), 480 + 16 * (cycle % 2));
        SDL_SetWindowPosition(gWindow, 80 + 8 * (cycle % 3), 80);
        SDL_SyncWindow(gWindow);
        read_metrics();
        if (!wait_frames(SDL_GetAtomicInt(&sFrames) + 3, false)) stuck++;
        wait_frames(SDL_GetAtomicInt(&sFrames) + 2, true);
    }
    stop_render_thread(thread);
    if (control) {
        note("control: with SDL_MAC_OPENGL_ASYNC_DISPATCH=0, %d of %d waits after a resize got no frame in %d ms "
             "while the main thread serviced nothing", stuck, RESIZE_CYCLES, WAIT_MS);
        return;
    }
    answer("M2", drew && stuck == 0 && sShot.centre[0] + sShot.centre[1] + sShot.centre[2] >= 200,
           "GL %s; %d frames drawn and swapped on a second thread with events pumped on the main thread; "
           "SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH is \"%s\" (the same name) and %d of %d waits after a resize, the "
           "main thread servicing nothing, got no frame; the triangle's pixel is %u,%u,%u", sGlVersion,
           SDL_GetAtomicInt(&sFrames), SDL_GetHint(SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH), stuck, RESIZE_CYCLES,
           sShot.centre[0], sShot.centre[1], sShot.centre[2]);
}

/* M7: the window was never shown, and the picture read back is whole. */
static void hidden_questions(void)
{
    struct probe_ns ns;
    const int all = sShot.width * sShot.height;
    const bool found = probe_ns_read(ns_window(gWindow), &ns);
    const bool hidden = (SDL_GetWindowFlags(gWindow) & SDL_WINDOW_HIDDEN) != 0;
    answer("M7", found && hidden && !ns.visible && all > 0 && sShot.other * 100 < all &&
           sShot.background * 2 > all && sShot.triangle * 5 > all,
           "SDL_WINDOW_HIDDEN %d, NSWindow visible %d, activation policy %d (2 is none: no Dock icon, no focus); "
           "read back %dx%d: %d pixels of background, %d of the triangle, %d other",
           (int)hidden, (int)ns.visible, probe_ns_activation_policy(), sShot.width, sShot.height, sShot.background,
           sShot.triangle, sShot.other);
}

/* M4's first half: a window asked for with float buffers, and a value above
 * white read back from its back buffer. The window is destroyed again. */
static void float_questions(void)
{
    GLint type = 0, red = 0;
    GLfloat pixel[4] = { 0 };
    int asked = -1;
    bool queried;
    SDL_Window *first = gWindow;
    SDL_GLContext firstContext = sContext;
    SDL_GL_ResetAttributes(); /* the game asks for SDL_GL_FLOATBUFFERS and no sizes (gfx_sdl_init) */
    if (!make_window("SDL3 probe (float)", true, true)) {
        answer("M4a", false, "no window or context with SDL_GL_FLOATBUFFERS: %s", SDL_GetError());
    } else {
        queried = SDL_GL_GetAttribute(SDL_GL_FLOATBUFFERS, &asked);
        glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_BACK_LEFT,
                                              GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE, &type);
        glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_BACK_LEFT,
                                              GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE, &red);
        glClearColor(2.0f, 1.5f, 0.25f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glReadPixels(1, 1, 1, 1, GL_RGBA, GL_FLOAT, pixel);
        answer("M4a", type == GL_FLOAT && pixel[0] > 1.9f,
               "asked with SDL_GL_FLOATBUFFERS alone, the back buffer's component type is %s with %d red bits; a "
               "clear to 2.0, 1.5, 0.25 reads back %.2f, %.2f, %.2f; SDL_GL_GetAttribute(SDL_GL_FLOATBUFFERS) -> %d, "
               "value %d", type == GL_FLOAT ? "GL_FLOAT" : "not float",
               (int)red, pixel[0], pixel[1], pixel[2], (int)queried, asked);
        SDL_GL_DestroyContext(sContext);
        SDL_DestroyWindow(gWindow);
    }
    gWindow = first;
    sContext = firstContext;
    SDL_GL_MakeCurrent(gWindow, sContext);
}

/* What of M8 a program can say alone, touching nothing of the owner's: no
 * rumble is sent, the pointer is not captured and the clipboard is not read. */
static void input_notes(void)
{
    int count = 0, at;
    SDL_JoystickID *pads = SDL_GetGamepads(&count);
    note("M8: a keyboard %d, a mouse %d, drop events enabled %d, %d gamepad(s) attached", (int)SDL_HasKeyboard(),
         (int)SDL_HasMouse(), (int)SDL_EventEnabled(SDL_EVENT_DROP_FILE), count);
    for (at = 0; pads != NULL && at < count; at++) {
        SDL_Gamepad *pad = SDL_OpenGamepad(pads[at]);
        const SDL_PropertiesID caps = pad != NULL ? SDL_GetGamepadProperties(pad) : 0;
        note("M8: gamepad \"%s\", type %s, rumble %d, trigger rumble %d (nothing was sent to it)",
             pad != NULL ? SDL_GetGamepadName(pad) : SDL_GetError(),
             pad != NULL ? SDL_GetGamepadStringForType(SDL_GetGamepadType(pad)) : "?",
             (int)SDL_GetBooleanProperty(caps, SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false),
             (int)SDL_GetBooleanProperty(caps, SDL_PROP_GAMEPAD_CAP_TRIGGER_RUMBLE_BOOLEAN, false));
        if (pad != NULL) SDL_CloseGamepad(pad);
    }
    SDL_free(pads);
}

/* A two-second tone through an audio stream, too quiet to hear unless AUDIBLE. */
SDL_AudioStream *tone_start(bool audible)
{
    static Sint16 samples[2 * 44100 * 2];
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 44100 };
    SDL_AudioStream *stream;
    int at;
    for (at = 0; at < 2 * 44100; at++) {
        Sint16 value = (Sint16)((audible ? 3000.0 : 16.0) * sin(at * PROBE_TAU * 440.0 / 44100.0));
        samples[2 * at] = samples[2 * at + 1] = value;
    }
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (stream == NULL || !SDL_PutAudioStreamData(stream, samples, sizeof(samples))) return NULL;
    SDL_ResumeAudioStreamDevice(stream);
    return stream;
}

int main(int argc, char **argv)
{
    const bool control = argc > 1 && strcmp(argv[1], "control") == 0;
    const bool check = argc > 1 && strcmp(argv[1], "sitting-check") == 0;
    const bool sitting = check || (argc > 1 && strcmp(argv[1], "sitting") == 0);
    const int version = SDL_GetVersion();
    SDL_AudioStream *tone;
    int queued;

    SDL_SetMainReady();
    /* MAC-002: the swap's context update must not wait for the main thread */
    SDL_SetHint(SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH, control ? "0" : "1");
    /* a tool's run takes no Dock icon and no focus (SDL_MAC_BACKGROUND_APP=1) */
    if (!sitting || check) SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        answer("M1", false, "SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    answer("M1", true, "SDL %d.%d.%d (%s) loaded and started, video driver %s, audio driver %s",
           SDL_VERSIONNUM_MAJOR(version), SDL_VERSIONNUM_MINOR(version), SDL_VERSIONNUM_MICRO(version),
           SDL_GetRevision(), SDL_GetCurrentVideoDriver(), SDL_GetCurrentAudioDriver());
    if (sitting) return sitting_run(check, argc > 2 && strcmp(argv[2], "hdr") == 0);
    if (!make_window("SDL3 probe", true, false)) {
        answer("M2", false, "no hidden window with an OpenGL 4.1 core context: %s", SDL_GetError());
        return 1;
    }
    tone = tone_start(false);
    queued = tone != NULL ? SDL_GetAudioStreamQueued(tone) : -1;
    if (!control) window_questions();
    thread_questions(control);
    if (control) return 0;
    hidden_questions();
    float_questions();
    input_notes();
    note("tone: an audio stream had %d bytes queued at the start and %d at the end", queued,
         tone != NULL ? SDL_GetAudioStreamQueued(tone) : -1);
    note("automated part done; M4b, M5 and M8 are the sitting's (probe_mac sitting)");
    SDL_Quit();
    return 0;
}
