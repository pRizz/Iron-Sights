/* UPS-000's browser probe (scripts/port/upstream_1_1_0_ups_000.md): what SDL3
 * does in a page that the fork's SDL2 code relies on today. It is not the
 * game and holds none of its code or data. scripts/port/sdl3_probe.py builds
 * it with the game's own link options; probe_web.html runs it.
 *
 * It is shaped as the game is: the page starts main, main never returns, a
 * window layer is reached through a table of function pointers (as gfx_wapi
 * is), the swap is called directly and followed by the program's own
 * emscripten_sleep(0) (FORK-130), and SDL's own pauses are turned off.
 * Each question prints a line, `probe: B4: yes: ...` or `probe: B4: no: ...`;
 * events print `probe: event: ...` the first time each kind arrives. */
#include <SDL3/SDL.h>
/* The program keeps its own main, as the game does: SDL_main.h declares
 * SDL_SetMainReady, and without SDL_MAIN_HANDLED would rename main. */
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define CANVAS "#canvas"
#define AUTOMATED_FRAMES 600

/* SDL internals port/web/lifecycle.c would declare, as 3.4.2's
 * src/events/SDL_mouse_c.h and SDL_keyboard_c.h give them. The builder
 * defines PROBE_HAS_<name> for each one the library defines. */
#ifdef PROBE_HAS_SDL_SetKeyboardFocus
extern bool SDL_SetKeyboardFocus(SDL_Window *window);
#endif
#ifdef PROBE_HAS_SDL_SetMouseFocus
extern void SDL_SetMouseFocus(SDL_Window *window);
#endif
#ifdef PROBE_HAS_SDL_SendMouseButton
extern void SDL_SendMouseButton(Uint64 timestamp, SDL_Window *window, SDL_MouseID mouseID, Uint8 button, bool down);
#endif

struct window_api {
    bool (*init)(int width, int height);
    void (*pump)(void);
};

static SDL_Window *sWindow;
static SDL_AudioStream *sStream;
static GLuint sProgram;
static Uint32 sSeen;          /* one bit per kind of event already printed */
static int sFrame;
static bool sRelativeAsked;

static void answer(const char *question, bool yes, const char *format, ...)
{
    char text[400];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    printf("probe: %s: %s: %s\n", question, yes ? "yes" : "no", text);
}

static void canvas_size(int *width, int *height, double *cssWidth, double *cssHeight)
{
    emscripten_get_canvas_element_size(CANVAS, width, height);
    emscripten_get_element_css_size(CANVAS, cssWidth, cssHeight);
}

static void first(int kind, const char *format, ...)
{
    char text[300];
    va_list arguments;
    if (sSeen & (1u << kind)) return;
    sSeen |= 1u << kind;
    va_start(arguments, format);
    vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    printf("probe: event: %s (frame %d)\n", text, sFrame);
}

static void on_event(const SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
        first(0, "key down, keyboard id %u, scancode %d", (unsigned)event->key.which, (int)event->key.scancode);
        break;
    case SDL_EVENT_TEXT_INPUT:
        first(1, "text input \"%s\"", event->text.text);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        first(2, "mouse motion, mouse id %u", (unsigned)event->motion.which);
        if (sRelativeAsked && (event->motion.xrel != 0 || event->motion.yrel != 0)) {
            first(3, "relative motion %.1f,%.1f, page pointer lock %d", event->motion.xrel, event->motion.yrel,
                  EM_ASM_INT({ return document.pointerLockElement ? 1 : 0; }));
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        first(4, "mouse button %d down, mouse id %u", (int)event->button.button, (unsigned)event->button.which);
        if (!sRelativeAsked) {
            sRelativeAsked = true;
            printf("probe: event: SDL_SetWindowRelativeMouseMode -> %d\n",
                   (int)SDL_SetWindowRelativeMouseMode(sWindow, true));
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        first(5, "mouse wheel %.2f, mouse id %u", event->wheel.y, (unsigned)event->wheel.which);
        break;
    case SDL_EVENT_FINGER_DOWN:
        first(6, "finger down at %.2f,%.2f, touch id %llu", event->tfinger.x, event->tfinger.y,
              (unsigned long long)event->tfinger.touchID);
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        first(7, "gamepad added: %s", SDL_GetGamepadName(SDL_OpenGamepad(event->gdevice.which)));
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        first(8, "gamepad button %d down", (int)event->gbutton.button);
        break;
    case SDL_EVENT_WINDOW_RESIZED:
        printf("probe: event: window resized to %dx%d (frame %d)\n", (int)event->window.data1,
               (int)event->window.data2, sFrame);
        break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        printf("probe: event: window pixel size %dx%d (frame %d)\n", (int)event->window.data1,
               (int)event->window.data2, sFrame);
        break;
    default:
        break;
    }
}

static void window_pump(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) on_event(&event);
}

static GLuint shader(GLenum kind, const char *source)
{
    GLuint made = glCreateShader(kind);
    glShaderSource(made, 1, &source, NULL);
    glCompileShader(made);
    return made;
}

static void triangle_setup(void)
{
    static const GLfloat corners[] = { -0.8f, -0.8f, 1, 0, 0, 0.8f, -0.8f, 0, 1, 0, 0.0f, 0.8f, 0, 0, 1 };
    GLuint buffer, array;
    sProgram = glCreateProgram();
    glAttachShader(sProgram, shader(GL_VERTEX_SHADER, "#version 300 es\nin vec2 p; in vec3 c; out vec3 v;"
                                                      "void main(){ v = c; gl_Position = vec4(p, 0.0, 1.0); }"));
    glAttachShader(sProgram, shader(GL_FRAGMENT_SHADER, "#version 300 es\nprecision mediump float;"
                                                        "in vec3 v; out vec4 o; void main(){ o = vec4(v, 1.0); }"));
    glBindAttribLocation(sProgram, 0, "p");
    glBindAttribLocation(sProgram, 1, "c");
    glLinkProgram(sProgram);
    glGenVertexArrays(1, &array);
    glBindVertexArray(array);
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void *)(2 * sizeof(GLfloat)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
}

static bool window_init(int width, int height)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) return false;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    /* not resizable, as the game's browser window is: the page owns the size */
    sWindow = SDL_CreateWindow("SDL3 probe", width, height, SDL_WINDOW_OPENGL);
    if (!sWindow || !SDL_GL_CreateContext(sWindow)) return false;
    SDL_StartTextInput(sWindow);
    triangle_setup();
    return true;
}

static struct window_api sWindowApi = { window_init, window_pump };
/* volatile, so that the calls stay calls through a pointer, as the game's are */
static struct window_api *volatile sApi = &sWindowApi;

static int SDLCALL thread_body(void *data)
{
    (void)data;
    return 7;
}

/* B7: a thread, and a tone through an audio stream. The tone is two seconds
 * long and too quiet to hear unless the page was opened with ?tone=1. */
static int sound_start(bool audible)
{
    static Sint16 samples[2 * 44100 * 2];
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 44100 };
    SDL_Thread *thread = SDL_CreateThread(thread_body, "probe", NULL);
    int at;
    printf("probe: note: SDL_CreateThread -> %s%s\n", thread ? "a thread" : "NULL: ", thread ? "" : SDL_GetError());
    for (at = 0; at < 2 * 44100; at++) {
        Sint16 value = (Sint16)((audible ? 3000.0 : 16.0) * sin(at * 2.0 * 3.14159265 * 440.0 / 44100.0));
        samples[2 * at] = samples[2 * at + 1] = value;
    }
    sStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!sStream || !SDL_PutAudioStreamData(sStream, samples, sizeof(samples))) return -1;
    SDL_ResumeAudioStreamDevice(sStream);
    return SDL_GetAudioStreamQueued(sStream);
}

/* B6: what port/web/lifecycle.c does when the page pauses the game. */
static void focus_check(void)
{
    bool cleared = false, restored = false, internal = false;
    SDL_ResetKeyboard();
#ifdef PROBE_HAS_SDL_SendMouseButton
    SDL_SendMouseButton(0, sWindow, 0, SDL_BUTTON_LEFT, false);
#endif
#ifdef PROBE_HAS_SDL_SetMouseFocus
    SDL_SetMouseFocus(sWindow);
#endif
#ifdef PROBE_HAS_SDL_SetKeyboardFocus
    internal = true;
    SDL_SetKeyboardFocus(NULL);
    cleared = SDL_GetKeyboardFocus() == NULL;
    SDL_SetKeyboardFocus(sWindow);
    restored = SDL_GetKeyboardFocus() == sWindow;
#endif
    answer("B6", internal && cleared && restored,
           "SDL_ResetKeyboard is public; internals linked and called: %d; keyboard focus cleared %d, restored %d; "
           "mouse buttons held after the release: %u",
           (int)internal, (int)cleared, (int)restored, (unsigned)SDL_GetMouseState(NULL, NULL));
}

static void draw(void)
{
    int width, height;
    SDL_GetWindowSizeInPixels(sWindow, &width, &height);
    glViewport(0, 0, width, height);
    glClearColor(0.05f, 0.05f, 0.1f + 0.1f * (float)(sFrame % 60) / 60.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(sProgram);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

/* B4: the canvas's pixel size after each thing that could change it. */
static void canvas_report(const char *when)
{
    int width, height, windowWidth, windowHeight, pixelWidth, pixelHeight;
    double cssWidth, cssHeight;
    canvas_size(&width, &height, &cssWidth, &cssHeight);
    SDL_GetWindowSize(sWindow, &windowWidth, &windowHeight);
    SDL_GetWindowSizeInPixels(sWindow, &pixelWidth, &pixelHeight);
    printf("probe: note: canvas %s: %dx%d pixels, %.0fx%.0f CSS; SDL window %dx%d, %dx%d pixels\n", when, width,
           height, cssWidth, cssHeight, windowWidth, windowHeight, pixelWidth, pixelHeight);
}

static void canvas_steps(int askedWidth, int askedHeight)
{
    static int afterCreate[2], afterSet[2];
    static double cssAtCreate[2];
    double css[2];
    int now[2];
    if (sFrame == 1) {
        canvas_size(&afterCreate[0], &afterCreate[1], &cssAtCreate[0], &cssAtCreate[1]);
        canvas_report("after SDL_CreateWindow");
    } else if (sFrame == 120) {
        SDL_SetWindowSize(sWindow, 800, 450); /* the game's portWebResizeFramebuffer */
    } else if (sFrame == 180) {
        canvas_size(&afterSet[0], &afterSet[1], &css[0], &css[1]);
        canvas_report("after SDL_SetWindowSize(800, 450)");
        EM_ASM({ /* the page makes the canvas smaller on screen, as a browser resize does */
            document.querySelector('#canvas').style.width = '480px';
            window.dispatchEvent(new Event('resize'));
        });
    } else if (sFrame == 260) {
        canvas_size(&now[0], &now[1], &css[0], &css[1]);
        canvas_report("after the page changed its CSS size");
        /* The answer rests on the size set after creation, which is how the
         * game sets it. At creation SDL3 gives a canvas that the page sizes
         * by CSS that CSS size, whatever was asked (Emscripten_CreateWindow,
         * external_size); the line gives all three for the reader to see. */
        answer("B4", afterSet[0] == 800 && afterSet[1] == 450 && now[0] == 800 && now[1] == 450,
               "GL %s; canvas pixels %dx%d at creation (%dx%d asked, CSS %.0fx%.0f), %dx%d after "
               "SDL_SetWindowSize(800, 450), %dx%d after the page changed the CSS size to %.0fx%.0f",
               (const char *)glGetString(GL_VERSION), afterCreate[0], afterCreate[1], askedWidth, askedHeight,
               cssAtCreate[0], cssAtCreate[1], afterSet[0], afterSet[1], now[0], now[1], css[0], css[1]);
    }
}

static void automated_end(int queuedAtStart, Uint64 startedAt)
{
    const int version = SDL_GetVersion();
    const int queued = sStream ? SDL_GetAudioStreamQueued(sStream) : -1;
    unsigned char pixel[4] = { 0 };
    int width, height;
    SDL_GetWindowSizeInPixels(sWindow, &width, &height);
    glReadPixels(width / 2, height / 3, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    answer("B1", true, "SDL %d.%d.%d (%s) linked with the game's options and ran", SDL_VERSIONNUM_MAJOR(version),
           SDL_VERSIONNUM_MINOR(version), SDL_VERSIONNUM_MICRO(version), SDL_GetRevision());
    answer("B2", true, "%d frames of the program's own loop in %llu ms, the triangle's pixel is %u,%u,%u",
           AUTOMATED_FRAMES, (unsigned long long)(SDL_GetTicks() - startedAt), pixel[0], pixel[1], pixel[2]);
    answer("B3", !SDL_GetHintBoolean(SDL_HINT_EMSCRIPTEN_ASYNCIFY, true),
           "%d frames with SDL's pauses off, the pump called through a pointer, the swap directly, and no abort",
           AUTOMATED_FRAMES);
    answer("B7", queuedAtStart > 0 && queued >= 0 && queued < queuedAtStart,
           "audio stream without a thread: %d bytes queued at the start, %d after %d frames", queuedAtStart,
           queued, AUTOMATED_FRAMES);
    printf("probe: automated part done; events are still reported\n");
}

int main(int argc, char **argv)
{
    bool audible = false, sdlPauses = false;
    int width, height, queuedAtStart, at;
    double cssWidth, cssHeight;
    Uint64 startedAt;

    for (at = 1; at < argc; at++) {
        if (strcmp(argv[at], "tone") == 0) audible = true;
        if (strcmp(argv[at], "sdlpause") == 0) sdlPauses = true;
    }
    SDL_SetMainReady();
    /* As gfx_sdl_init does for SDL2: SDL reaches its pauses through pointers,
     * so they are turned off. ?sdlpause=1 leaves them on, as the control: the
     * run must then abort, which shows that a pause under a pointer is caught. */
    SDL_SetHintWithPriority(SDL_HINT_EMSCRIPTEN_ASYNCIFY, sdlPauses ? "1" : "0", SDL_HINT_OVERRIDE);
    if (sdlPauses) printf("probe: note: control run, SDL's own pauses left on\n");
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_CANVAS_SELECTOR, CANVAS);
    canvas_size(&width, &height, &cssWidth, &cssHeight);
    printf("probe: note: the page's canvas is %dx%d pixels, %.0fx%.0f CSS\n", width, height, cssWidth, cssHeight);
    if (!sApi->init(width, height)) {
        answer("B1", false, "SDL_Init, the window or the GL context failed: %s", SDL_GetError());
        return 1;
    }
    queuedAtStart = sound_start(audible);
    startedAt = SDL_GetTicks();
    for (sFrame = 0;; sFrame++) {
        sApi->pump();
        canvas_steps(width, height);
        if (sFrame == 300) focus_check();
        draw();
        if (sFrame == AUTOMATED_FRAMES) automated_end(queuedAtStart, startedAt);
        SDL_GL_SwapWindow(sWindow);
        emscripten_sleep(0);
    }
}
