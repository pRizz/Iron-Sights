/* UPS-000's Apple TV probe (scripts/port/upstream_1_1_0_ups_000.md, T1 to T8):
 * what SDL3 does on tvOS that the fork's SDL2 code, with its scene patch,
 * relies on today. It is not the game and holds none of its code or data.
 * scripts/port/sdl3_probe.py builds it against SDL3 as released, with no
 * patch, makes the app and runs it in the simulator.
 *
 * It starts through SDL3's entry point: SDL_main.h renames this file's main
 * and supplies the real one, which hands the app to SDL_RunApp. Each question
 * prints a line, `probe: T6: yes: ...` or `probe: T6: no: ...`.
 *
 * PROBE_MODE in the environment (or the first argument) picks the run:
 *     (none)    the automated run; the builder sends the app to the
 *               background and brings it back
 *     box       a message box before any window exists (T3)
 *     sitting   the remote and a controller, for a person (T4, T7), after
 *               T2, T6 and the virtual gamepad: the screen is blue while
 *               Menu should reach the program, green while it should go to
 *               the Home screen, then grey
 *     sitting-check   the sitting with its tone unheard, to see it start
 *
 * ProbeSceneDelegate is used only when the builder's Info.plist names it
 * (`--scene own`), as the fork's names its own delegate today. */
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <OpenGLES/ES3/gl.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define PROBE_TAU 6.283185307179586
#define TONE_SECONDS 60
/* the Siri Remote's shape, as port/src/port_tvos_remote.c attaches it */
#define REMOTE_VENDOR 0x05AC
#define REMOTE_PRODUCT 0x0004

static SDL_Window *sWindow;
static SDL_GLContext sContext;
static SDL_Renderer *sPlain; /* where SDL3 as built has no OpenGL ES: a window drawn by SDL's own renderer */
static SDL_AudioStream *sTone;
static GLuint sProgram, sFramebuffer;
#define LIFE_KINDS 4
#define LIFE_KEPT 32
static int sLifeSeen[LIFE_KEPT], sLifeCount; /* each background event, in the order it came */
static SDL_AtomicInt sAway;                  /* between will-background and did-foreground */
static SDL_AtomicInt sReturned;              /* did-foreground came after a will-background */
static int sQueuedAtPause = -1, sQueuedAtResume = -1;
static bool sHintSet, sSitting;
static int sPhase;             /* the sitting: 0 Menu hint clear, 1 set, 2 both answered */
static Uint64 sMenuWhileSetAt; /* when an input reached the program with the hint set */
static Uint32 sSeen;

@interface ProbeSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property (strong, nonatomic) UIWindow *window;
@end

@implementation ProbeSceneDelegate
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session
      options:(UISceneConnectionOptions *)connectionOptions
{
    (void)scene; (void)session; (void)connectionOptions;
    printf("probe: note: the app's own scene delegate was connected\n");
    fflush(stdout);
}
@end

static void say(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    vprintf(format, arguments);
    va_end(arguments);
    printf("\n");
    fflush(stdout);
}

static void answer(const char *question, bool yes, const char *format, ...)
{
    char text[700];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    say("probe: %s: %s: %s", question, yes ? "yes" : "no", text);
}

/* The sitting's next phase: the Menu hint is set in phase 1 only. */
static void sitting_phase(int phase)
{
    sPhase = phase;
    sHintSet = phase == 1;
    sMenuWhileSetAt = 0;
    SDL_SetHint(SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, sHintSet ? "1" : "0");
}

/* The sitting: an input that may be the remote's Menu reached the program. */
static void sitting_input(const char *what)
{
    if (!sSitting || sPhase > 1) return;
    if (sPhase == 0) {
        say("probe: T4-clear: yes: with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS clear the press reached the program "
            "as %s", what);
        sitting_phase(1);
    } else if (sMenuWhileSetAt == 0) {
        say("probe: event: with the hint set the press reached the program as %s", what);
        sMenuWhileSetAt = SDL_GetTicks();
    }
}

/* The background's events must be handled as they are sent: a suspended app
 * runs no loop. The fork silences its sound here (port_tvos.m). */
static bool SDLCALL life_watch(void *userdata, SDL_Event *event)
{
    static const char *const names[LIFE_KINDS] = { "will-background", "did-background", "will-foreground",
                                                   "did-foreground" };
    int which;
    (void)userdata;
    switch (event->type) {
    case SDL_EVENT_WILL_ENTER_BACKGROUND: which = 0; break;
    case SDL_EVENT_DID_ENTER_BACKGROUND: which = 1; break;
    case SDL_EVENT_WILL_ENTER_FOREGROUND: which = 2; break;
    case SDL_EVENT_DID_ENTER_FOREGROUND: which = 3; break;
    default: return true;
    }
    if (sLifeCount < LIFE_KEPT) sLifeSeen[sLifeCount++] = which;
    say("probe: event: %s at %llu ms, Menu hint %s", names[which], (unsigned long long)SDL_GetTicks(),
        sHintSet ? "set" : "clear");
    if (which == 0 && !SDL_GetAtomicInt(&sAway)) {
        SDL_SetAtomicInt(&sAway, 1);
        if (sTone != NULL) {
            SDL_PauseAudioStreamDevice(sTone);
            if (sQueuedAtPause < 0) sQueuedAtPause = SDL_GetAudioStreamQueued(sTone);
        }
        if (sSitting && sPhase < 2) {
            answer(sPhase == 1 ? "T4-set" : "T4-clear", sPhase == 1, "with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS "
                   "%s the program went to the background", sPhase == 1 ? "set" : "clear");
            sitting_phase(sPhase + 1);
        }
    }
    if (which == 3 && SDL_GetAtomicInt(&sAway)) {
        if (sTone != NULL) {
            if (sQueuedAtResume < 0) sQueuedAtResume = SDL_GetAudioStreamQueued(sTone);
            SDL_ResumeAudioStreamDevice(sTone);
        }
        SDL_SetAtomicInt(&sAway, 0);
        SDL_SetAtomicInt(&sReturned, 1);
    }
    return true;
}

/* The background's events as they came, a run of one kind written once with its count. */
static void life_order(char *out, size_t size)
{
    static const char *const names[LIFE_KINDS] = { "will-background", "did-background", "will-foreground",
                                                   "did-foreground" };
    int at = 0;
    out[0] = '\0';
    while (at < sLifeCount) {
        char part[40];
        int run = 1;
        while (at + run < sLifeCount && sLifeSeen[at + run] == sLifeSeen[at]) run++;
        SDL_snprintf(part, sizeof(part), "%s%s x%d", at > 0 ? ", " : "", names[sLifeSeen[at]], run);
        SDL_strlcat(out, part, size);
        at += run;
    }
}

/* Whether the four kinds came in their order once the program had gone away. */
static bool life_in_order(void)
{
    int at, next = 0;
    for (at = 0; at < sLifeCount && next < LIFE_KINDS; at++) {
        if (sLifeSeen[at] == next) next++;
        else if (next > 0 && sLifeSeen[at] != next - 1) return false;
    }
    return next == LIFE_KINDS;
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

/* One frame into SDL's framebuffer for the view (tvOS has no framebuffer 0);
 * PIXEL, when given, is the triangle's colour read back before the swap. */
static void frame(float red, float green, float blue, unsigned char *maybePixel)
{
    int width = 0, height = 0;
    if (sContext == NULL) {
        SDL_SetRenderDrawColorFloat(sPlain, red, green, blue, 1.0f);
        SDL_RenderClear(sPlain);
        SDL_RenderPresent(sPlain);
        return;
    }
    SDL_GetWindowSizeInPixels(sWindow, &width, &height);
    glBindFramebuffer(GL_FRAMEBUFFER, sFramebuffer);
    glViewport(0, 0, width, height);
    glClearColor(red, green, blue, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(sProgram);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (maybePixel != NULL) glReadPixels(width / 2, height / 3, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, maybePixel);
    SDL_GL_SwapWindow(sWindow);
}

static UIWindow *ui_window(void)
{
    return (__bridge UIWindow *)SDL_GetPointerProperty(SDL_GetWindowProperties(sWindow),
                                                       SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, NULL);
}

/* The window as the game makes it: hidden, given an ES 3.0 context, then shown. */
static bool make_window(void)
{
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    sWindow = SDL_CreateWindow("SDL3 probe", 1920, 1080, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE |
                               SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (sWindow == NULL) return false;
    sContext = SDL_GL_CreateContext(sWindow);
    if (sContext == NULL) return false;
    sFramebuffer = (GLuint)SDL_GetNumberProperty(SDL_GetWindowProperties(sWindow),
                                                 SDL_PROP_WINDOW_UIKIT_OPENGL_FRAMEBUFFER_NUMBER, 0);
    SDL_GL_SetSwapInterval(1);
    SDL_ShowWindow(sWindow);
    triangle_setup();
    return true;
}

/* T2, T5, T7 and T8 do not need OpenGL: where the context cannot be made
 * (T6), they are asked of a window that SDL's own renderer draws. */
static bool make_plain_window(void)
{
    if (sWindow != NULL) SDL_DestroyWindow(sWindow);
    sWindow = SDL_CreateWindow("SDL3 probe", 1920, 1080, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    sPlain = sWindow != NULL ? SDL_CreateRenderer(sWindow, NULL) : NULL;
    if (sPlain == NULL) return false;
    SDL_SetRenderVSync(sPlain, 1);
    say("probe: note: without OpenGL the window is drawn by SDL's \"%s\" renderer", SDL_GetRendererName(sPlain));
    return true;
}

static void pump(void);

/* Frames for MS; while the app is away nothing is drawn, as the game draws
 * nothing there (port_tvos.m, portTvosWaitInBackground). */
static void frames_for(int ms, float red, float green, float blue, unsigned char *maybePixel)
{
    const Uint64 until = SDL_GetTicks() + (Uint64)ms;
    do {
        pump();
        if (SDL_GetAtomicInt(&sAway)) SDL_Delay(50);
        else frame(red, green, blue, maybePixel);
    } while (SDL_GetTicks() < until);
}

/* T2 and T6: is the window in the app's scene and on the screen, and did the
 * context draw. */
static void window_questions(void)
{
    unsigned char pixel[4] = { 0 };
    int points[2] = { 0 }, pixels[2] = { 0 }, frames = 0;
    const Uint64 started = SDL_GetTicks();
    UIWindow *window;
    UIWindowScene *scene;
    while (SDL_GetTicks() - started < 3000) {
        pump();
        frame(0.05f, 0.05f, 0.2f, pixel);
        frames++;
    }
    window = ui_window();
    scene = window.windowScene;
    SDL_GetWindowSize(sWindow, &points[0], &points[1]);
    SDL_GetWindowSizeInPixels(sWindow, &pixels[0], &pixels[1]);
    answer("T2", window != nil && scene != nil && !window.hidden &&
           scene.activationState == UISceneActivationStateForegroundActive,
           "with no patch the UIWindow is %s, in a window scene %d (activation state %ld, 0 is foreground active), "
           "hidden %d, key %d, %dx%d points and %dx%d pixels; %lu scene(s) connected", window != nil ? "there" : "nil",
           (int)(scene != nil), scene != nil ? (long)scene.activationState : -1L, (int)window.hidden,
           (int)window.isKeyWindow, points[0], points[1], pixels[0], pixels[1],
           (unsigned long)UIApplication.sharedApplication.connectedScenes.count);
    if (sContext == NULL) return;
    answer("T6", pixel[0] + pixel[1] + pixel[2] >= 200 && window != nil,
           "GL %s; %d frames drawn and swapped in 3 s into framebuffer %u "
           "(SDL_PROP_WINDOW_UIKIT_OPENGL_FRAMEBUFFER_NUMBER); the triangle's pixel is %u,%u,%u; "
           "SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER is a %s whose root view is a %s with a %s",
           (const char *)glGetString(GL_VERSION), frames, (unsigned)sFramebuffer, pixel[0], pixel[1], pixel[2],
           NSStringFromClass([window class]).UTF8String,
           NSStringFromClass([window.rootViewController.view class]).UTF8String,
           NSStringFromClass([window.rootViewController.view.layer class]).UTF8String);
}

static SDL_AtomicInt sThreadFrames;
static unsigned char sThreadPixel[4];

static int SDLCALL render_thread(void *data)
{
    int at;
    (void)data;
    if (!SDL_GL_MakeCurrent(sWindow, sContext)) return 1;
    for (at = 0; at < 20; at++) {
        frame(0.05f, 0.2f, 0.05f, sThreadPixel);
        SDL_AddAtomicInt(&sThreadFrames, 1);
    }
    SDL_GL_MakeCurrent(sWindow, NULL);
    return 0;
}

/* The game draws from a render thread on Apple TV too (port/src/video.c). */
static void thread_note(void)
{
    const Uint64 deadline = SDL_GetTicks() + 20000;
    SDL_Thread *thread;
    if (sContext == NULL) return;
    SDL_GL_MakeCurrent(sWindow, NULL);
    thread = SDL_CreateThread(render_thread, "probe-render", NULL);
    while (SDL_GetAtomicInt(&sThreadFrames) < 20 && SDL_GetTicks() < deadline) {
        SDL_PumpEvents();
        SDL_Delay(5);
    }
    say("probe: note: T6: %d of 20 frames drawn and swapped on a second thread with events pumped on the main "
        "thread, the triangle's pixel there %u,%u,%u", SDL_GetAtomicInt(&sThreadFrames), sThreadPixel[0],
        sThreadPixel[1], sThreadPixel[2]);
    if (SDL_GetAtomicInt(&sThreadFrames) >= 20) {
        SDL_WaitThread(thread, NULL);
        SDL_GL_MakeCurrent(sWindow, sContext);
    }
}

static SDL_JoystickID sVirtualId;
static bool sVirtualAdded, sVirtualButton, sVirtualAxis;

static void first(int kind, const char *format, ...)
{
    char text[300];
    va_list arguments;
    if (sSeen & (1u << kind)) return;
    sSeen |= 1u << kind;
    va_start(arguments, format);
    vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    say("probe: event: %s (Menu hint %s)", text, sHintSet ? "set" : "clear");
}

static void on_event(const SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
        say("probe: event: key down, scancode %d (%s), keyboard id %u (Menu hint %s)", (int)event->key.scancode,
            SDL_GetScancodeName(event->key.scancode), (unsigned)event->key.which, sHintSet ? "set" : "clear");
        if (!event->key.repeat) {
            char what[80];
            SDL_snprintf(what, sizeof(what), "a key, scancode %d (%s)", (int)event->key.scancode,
                         SDL_GetScancodeName(event->key.scancode));
            sitting_input(what);
        }
        break;
    case SDL_EVENT_JOYSTICK_ADDED:
        say("probe: event: joystick added: \"%s\", id %u", SDL_GetJoystickNameForID(event->jdevice.which),
            (unsigned)event->jdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_ADDED: {
        SDL_Gamepad *pad = SDL_OpenGamepad(event->gdevice.which);
        if (event->gdevice.which == sVirtualId) sVirtualAdded = true;
        say("probe: event: gamepad added: \"%s\", type %s, id %u%s", SDL_GetGamepadName(pad),
            SDL_GetGamepadStringForType(SDL_GetGamepadType(pad)), (unsigned)event->gdevice.which,
            event->gdevice.which == sVirtualId ? " (the virtual one)" : "");
        break;
    }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        if (event->gbutton.which == sVirtualId) {
            sVirtualButton = event->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH;
        } else if (sSitting) {
            char what[160];
            SDL_snprintf(what, sizeof(what), "gamepad button %d (%s) from \"%s\"", (int)event->gbutton.button,
                         SDL_GetGamepadStringForButton((SDL_GamepadButton)event->gbutton.button),
                         SDL_GetGamepadNameForID(event->gbutton.which));
            say("probe: event: %s down (Menu hint %s)", what, sHintSet ? "set" : "clear");
            sitting_input(what);
        } else {
            first(1 + (int)(event->gbutton.which % 8), "gamepad button %d down from \"%s\"",
                  (int)event->gbutton.button, SDL_GetGamepadNameForID(event->gbutton.which));
        }
        break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (sSitting && event->gaxis.which != sVirtualId && SDL_abs(event->gaxis.value) > 16000) {
            first(9 + (int)(event->gaxis.which % 8), "gamepad axis %d moved on \"%s\"", (int)event->gaxis.axis,
                  SDL_GetGamepadNameForID(event->gaxis.which));
        }
        if (event->gaxis.which == sVirtualId && event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
            sVirtualAxis = event->gaxis.value == 12345;
        }
        break;
    default:
        break;
    }
}

static void pump(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) on_event(&event);
}

/* T7's first half: the remote's virtual controller, as the fork attaches it. */
static void virtual_question(void)
{
    SDL_VirtualJoystickDesc desc;
    SDL_Joystick *joystick;
    bool set = false;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = 2;
    desc.nbuttons = 3;
    desc.vendor_id = REMOTE_VENDOR;
    desc.product_id = REMOTE_PRODUCT;
    desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_SOUTH) | (1u << SDL_GAMEPAD_BUTTON_EAST) |
                       (1u << SDL_GAMEPAD_BUTTON_WEST);
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_LEFTX) | (1u << SDL_GAMEPAD_AXIS_LEFTY);
    desc.name = "Siri Remote (keys)";
    sVirtualId = SDL_AttachVirtualJoystick(&desc);
    joystick = sVirtualId != 0 ? SDL_OpenJoystick(sVirtualId) : NULL;
    frames_for(300, 0.05f, 0.05f, 0.2f, NULL);
    if (joystick != NULL) {
        set = SDL_SetJoystickVirtualButton(joystick, 0, true) && SDL_SetJoystickVirtualAxis(joystick, 0, 12345);
    }
    frames_for(500, 0.05f, 0.05f, 0.2f, NULL);
    answer("T7-virtual", joystick != NULL && set && sVirtualAdded && sVirtualButton && sVirtualAxis,
           "SDL_AttachVirtualJoystick -> id %u%s%s, opened %d, values set %d; it arrived as a gamepad %d, its "
           "button 0 as SDL_GAMEPAD_BUTTON_SOUTH %d and its axis 0 as SDL_GAMEPAD_AXIS_LEFTX at 12345 %d",
           (unsigned)sVirtualId, sVirtualId != 0 ? "" : ": ", sVirtualId != 0 ? "" : SDL_GetError(),
           (int)(joystick != NULL), (int)set, (int)sVirtualAdded, (int)sVirtualButton, (int)sVirtualAxis);
}

static bool tone_start(bool audible)
{
    static Sint16 samples[TONE_SECONDS * 44100 * 2];
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 44100 };
    int at;
    for (at = 0; at < TONE_SECONDS * 44100; at++) {
        Sint16 value = (Sint16)((audible ? 2000.0 : 16.0) * sin(at * PROBE_TAU * 440.0 / 44100.0));
        samples[2 * at] = samples[2 * at + 1] = value;
    }
    sTone = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (sTone == NULL || !SDL_PutAudioStreamData(sTone, samples, sizeof(samples))) return false;
    return SDL_ResumeAudioStreamDevice(sTone);
}

/* T5 and T8, once the builder has sent the app away and brought it back. */
static void life_questions(int queuedAtStart, int queuedAfterSecond)
{
    const Uint64 deadline = SDL_GetTicks() + 90000;
    char order[400];
    int afterReturn, later;
    while (!SDL_GetAtomicInt(&sReturned) && SDL_GetTicks() < deadline) {
        frames_for(200, 0.05f, 0.05f, 0.2f, NULL);
    }
    frames_for(500, 0.05f, 0.05f, 0.2f, NULL);
    afterReturn = sTone != NULL ? SDL_GetAudioStreamQueued(sTone) : -1;
    frames_for(1500, 0.05f, 0.05f, 0.2f, NULL);
    later = sTone != NULL ? SDL_GetAudioStreamQueued(sTone) : -1;
    life_order(order, sizeof(order));
    answer("T5", SDL_GetAtomicInt(&sReturned) && life_in_order(),
           "main ran through SDL_main.h and SDL_RunApp; the background's events arrived in this order: %s",
           order[0] != '\0' ? order : "(none)");
    /* a quarter of a second of sound is 44100 bytes: less than that left the queue while away */
    answer("T8", queuedAfterSecond < queuedAtStart && sQueuedAtPause >= 0 && sQueuedAtResume >= 0 &&
           sQueuedAtPause - sQueuedAtResume < 44100 && later < afterReturn,
           "bytes queued: %d at the start, %d three seconds later; %d when paused on the way to the background and "
           "%d on return; %d after the return and %d 1.5 s later", queuedAtStart, queuedAfterSecond, sQueuedAtPause,
           sQueuedAtResume, afterReturn, later);
}

/* T3: is the alert in a window of the app's scene, where it can be seen. */
static void box_inspect(void)
{
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:[UIWindowScene class]]) continue;
        for (UIWindow *window in ((UIWindowScene *)scene).windows) {
            UIViewController *shown = window.rootViewController.presentedViewController;
            if (![shown isKindOfClass:[UIAlertController class]]) continue;
            answer("T3", !window.hidden && shown.view.window != nil,
                   "with no patch and no SDL window, the alert \"%s\" is presented in a window of the app's scene "
                   "(activation state %ld), hidden %d, key %d, level %.0f", shown.title.UTF8String,
                   (long)scene.activationState, (int)window.hidden, (int)window.isKeyWindow, (double)window.windowLevel);
            return;
        }
    }
    answer("T3", false, "no window of any connected scene presents an alert (%lu scene(s) connected)",
           (unsigned long)UIApplication.sharedApplication.connectedScenes.count);
}

static int box_run(void)
{
    const SDL_MessageBoxButtonData buttons[] = {
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Yes" },
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "No" },
    };
    const SDL_MessageBoxData box = { SDL_MESSAGEBOX_INFORMATION, NULL, "SDL3 probe",
                                     "T3: a message box raised before any window exists.", 2, buttons, NULL };
    int pressed = -1;
    bool shown;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 4 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ box_inspect(); });
    shown = SDL_ShowMessageBox(&box, &pressed); /* waits for a button; the builder ends the app */
    say("probe: note: T3: SDL_ShowMessageBox -> %d, button %d%s%s", (int)shown, pressed, shown ? "" : ": ",
        shown ? "" : SDL_GetError());
    return 0;
}

/* The owner's sitting: every key and controller event is printed with the
 * state of the Menu hint, and the screen's colour says which phase it is:
 * blue, green, then grey. A tone plays, to be heard stopping at the Home
 * screen and starting again on the way back. */
static int sitting_run(bool audible)
{
    static const float colours[3][3] = { { 0.05f, 0.05f, 0.4f }, { 0.05f, 0.35f, 0.05f }, { 0.2f, 0.2f, 0.2f } };
    sSitting = true;
    sitting_phase(0);
    tone_start(audible);
    say("probe: sitting: blue screen: press Menu on the remote once (the hint is clear: it should reach the program)");
    say("probe: sitting: green screen: press Menu once more (the hint is set: it should go to the Home screen), "
        "then open the app again");
    say("probe: sitting: grey screen: press the remote's other buttons, then a controller's buttons, and move a stick");
    for (;;) {
        if (sPhase == 1 && sMenuWhileSetAt != 0 && SDL_GetTicks() - sMenuWhileSetAt > 3000) {
            answer("T4-set", false, "with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS set the press reached the program "
                   "and it was still in the foreground 3 s later");
            sitting_phase(2);
        }
        frames_for(1, colours[sPhase][0], colours[sPhase][1], colours[sPhase][2], NULL);
    }
}

int main(int argc, char **argv)
{
    const int version = SDL_GetVersion();
    const char *mode = argc > 1 ? argv[1] : SDL_getenv("PROBE_MODE");
    int queuedAtStart, queuedAfterSecond, count = 0;
    SDL_JoystickID *pads;

    if (mode == NULL) mode = "";
    say("probe: note: main was called through SDL3's entry point, mode \"%s\"", mode);
    if (strcmp(mode, "box") == 0) return box_run();
    SDL_AddEventWatch(life_watch, NULL);
    sitting_phase(0);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        answer("T5", false, "SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    say("probe: note: SDL %d.%d.%d (%s), video driver %s, audio driver %s", SDL_VERSIONNUM_MAJOR(version),
        SDL_VERSIONNUM_MINOR(version), SDL_VERSIONNUM_MICRO(version), SDL_GetRevision(), SDL_GetCurrentVideoDriver(),
        SDL_GetCurrentAudioDriver());
    if (!make_window()) {
        answer("T6", false, "no window with an OpenGL ES 3.0 context: %s", SDL_GetError());
        if (!make_plain_window()) {
            answer("T2", false, "no window without OpenGL either: %s", SDL_GetError());
            return 1;
        }
    }
    if (strncmp(mode, "sitting", 7) == 0) {
        /* T2, T6 and the virtual gamepad first, so that a sitting on the real Apple TV answers them there */
        window_questions();
        virtual_question();
        return sitting_run(strcmp(mode, "sitting-check") != 0); /* sitting-check: the sitting, unheard */
    }
    tone_start(false);
    queuedAtStart = sTone != NULL ? SDL_GetAudioStreamQueued(sTone) : -1;
    window_questions();
    queuedAfterSecond = sTone != NULL ? SDL_GetAudioStreamQueued(sTone) : -1;
    pads = SDL_GetGamepads(&count);
    say("probe: note: T7: %d gamepad(s) before the virtual one is attached", count);
    SDL_free(pads);
    virtual_question();
    thread_note();
    say("probe: note: ready for the background");
    life_questions(queuedAtStart, queuedAfterSecond);
    say("probe: automated part done");
    for (;;) frames_for(1000, 0.05f, 0.05f, 0.2f, NULL);
}
