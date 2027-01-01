/* Browser focus can disappear without SDL receiving the key/button releases. */
#include <SDL3/SDL.h>
#include <ultra64.h>
#include <emscripten.h>
#include <emscripten/html5.h>

void portWebPointerRelease(void)
{
    EM_ASM({ if (typeof Module['onPointerRelease'] === 'function') Module['onPointerRelease'](); });
}

EMSCRIPTEN_KEEPALIVE f32 portWebFileMenuMetric(s32 metric)
{
    extern f32 frontWebFileMenuMetric(s32 metric);
    return frontWebFileMenuMetric(metric);
}

/* FORK-130: the browser build hands the page its event loop after the
 * swap by a direct call of its own (gfx_sdl3.cpp), so SDL's own pauses are
 * turned off: SDL reaches them under calls through a pointer, and the build's
 * pause instrumentation covers direct calls only (cmake/emscripten.cmake).
 * SDL3 can wait in far more of its functions than SDL2 could, so since UPS-004
 * (FORK-148) the link is told SDL's delay never pauses
 * (scripts/port/web_asyncify_removed.txt), and this is called at the top of
 * main, before SDL's first call, as well as from gfx_sdl_init. Returns whether
 * the game's own pause after the swap is on: SDL_EMSCRIPTEN_ASYNCIFY=0, the
 * audits' switch, still takes that away. */
s32 portWebSwapYield(void)
{
    static s32 s_Yield = -1;

    if (s_Yield < 0) {
        s_Yield = SDL_GetHintBoolean(SDL_HINT_EMSCRIPTEN_ASYNCIFY, true) ? 1 : 0;
        SDL_SetHintWithPriority(SDL_HINT_EMSCRIPTEN_ASYNCIFY, "0", SDL_HINT_OVERRIDE);
    }
    return s_Yield;
}

/* Yield between actual startup work items so the page can paint its progress. */
void portWebStartupProgress(const char *label, unsigned completed, unsigned total)
{
    EM_ASM({
        if (typeof Module['onStartupProgress'] === 'function')
            Module['onStartupProgress'](UTF8ToString($0), $1, $2);
    }, label, completed, total);
    emscripten_sleep(0);
}

/* A browser returns to its room instead of terminating the page's runtime. */
EMSCRIPTEN_KEEPALIVE void portWebReturnToRoom(void)
{
    extern void portWebSetPaused(s32 paused);
    portWebSetPaused(1);
    EM_ASM({ if (typeof Module['onRoomRequested'] === 'function') Module['onRoomRequested'](); });
}

/* The page sizes the framebuffer to its game stage (presentation.ts), so the
 * picture fills the window and follows rotation. The window is not resizable
 * in a browser (gfx_sdl3.cpp), so SDL never replaces this with a CSS size;
 * SDL_SetWindowSize sets the canvas and sends a pixel-size change, which the
 * renderer already handles. Returns 0 when nothing was applied: no window yet, or the
 * first-start icon stage owns the frames; the page asks again later. */
EMSCRIPTEN_KEEPALIVE s32 portWebResizeFramebuffer(s32 width, s32 height)
{
    extern int portIconStageBusy(void);
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    if (window == NULL || portIconStageBusy() || width < 1 || height < 1) return 0;
    SDL_SetWindowSize(window, width, height);
    return 1;
}

/* The canvas fills the stage edge to edge, under an iPhone's notch and rounded
 * corners too, so the page (safe-area.ts) reports how far each safe-area inset
 * reaches into the canvas, as a fraction of its width (left, right) or height
 * (top, bottom). Text pinned to a window edge moves in by that much. */
static f32 s_SafeArea[4];

static f32 safeAreaFraction(f32 value)
{
    if (!__builtin_isfinite(value) || value < 0) return 0;
    return value > 0.5f ? 0.5f : value;
}

EMSCRIPTEN_KEEPALIVE void portWebSetSafeArea(f32 left, f32 top, f32 right, f32 bottom)
{
    s_SafeArea[0] = safeAreaFraction(left);
    s_SafeArea[1] = safeAreaFraction(top);
    s_SafeArea[2] = safeAreaFraction(right);
    s_SafeArea[3] = safeAreaFraction(bottom);
}

/* The top-left safe-area inset in HUD units for a frame of viX x viY. A
 * left-anchored element's unit is the window height / viY in wide frames and
 * the window width / viX when the frame stretches, so x takes the larger
 * count and clears the inset either way. */
static void safeAreaTop(s32 side, s32 viX, s32 viY, s32 *dx, s32 *dy)
{
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    int width = 0;
    int height = 0;
    f32 across = (f32)viX;
    *dx = 0;
    *dy = 0;
    if (window == NULL) return;
    SDL_GetWindowSize(window, &width, &height);
    if (width > 0 && height > 0 && (f32)viY * width / height > across) across = (f32)viY * width / height;
    *dx = (s32)__builtin_ceilf(s_SafeArea[side] * across);
    *dy = (s32)__builtin_ceilf(s_SafeArea[1] * (f32)viY);
}

void portWebSafeAreaTopLeft(s32 viX, s32 viY, s32 *dx, s32 *dy)
{
    safeAreaTop(0, viX, viY, dx, dy);
}

/* The same at the top right (the Mission Status Mark, FORK-147): dx is how
 * far a right-anchored element moves in from the window's right edge. */
void portWebSafeAreaTopRight(s32 viX, s32 viY, s32 *dx, s32 *dy)
{
    safeAreaTop(2, viX, viY, dx, dy);
}

/* Internal SDL 3.4.18 contracts, from the pinned source the browser build links
 * (web_build.py; src/events/SDL_keyboard_c.h and SDL_mouse_c.h). SDL has no
 * public call that moves its focus or releases a button the page never saw
 * released. SDL_ResetKeyboard is public in SDL3. */
extern bool SDL_SetKeyboardFocus(SDL_Window *window);
extern void SDL_SetMouseFocus(SDL_Window *window);
extern void SDL_SendMouseButton(Uint64 timestamp, SDL_Window *window, SDL_MouseID mouseID, Uint8 button, bool down);
#define WEB_SDL_DEFAULT_MOUSE_ID ((SDL_MouseID)1) /* SDL_DEFAULT_MOUSE_ID, the id SDL's browser code gives the mouse */
extern void portInputWebFocus(s32 paused);
extern void portAudioWebPause(s32 paused);

/* front.c's menu pointer asks whether the pointer is locked: unlocked motion
 * in a page is already an absolute target. The fork had this in input_pc.c,
 * which upstream 1.1.0 broke up; only this build calls it. */
s32 portInputMouseLocked(void)
{
    extern int s_MouseLocked; /* input_pc.c */
    return s_MouseLocked;
}

/* A page request alone does not update SDL's relative-mode bookkeeping. */
EMSCRIPTEN_KEEPALIVE s32 portWebCaptureMouse(void)
{
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    if (!window) return -1;
    SDL_SetMouseFocus(window);
    return SDL_SetWindowRelativeMouseMode(window, true) ? 0 : -1; /* 0 and -1 as SDL2's call answered */
}

void portWebApplyFocus(s32 paused)
{
    extern void portWebTouchReset(void);
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    Uint8 button;
    portWebTouchReset();
    SDL_ResetKeyboard();
    /* SDL3 keeps the buttons of each mouse apart; a release finds whichever
     * holds the button (GetMouseInputSource), so one is sent until none does. */
    for (button = 1; button <= 32; button++) {
        int tries;
        for (tries = 0; tries < 8 && (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_MASK(button)); tries++) {
            SDL_SendMouseButton(0, window, WEB_SDL_DEFAULT_MOUSE_ID, button, false);
        }
    }
    SDL_GetRelativeMouseState(NULL, NULL);
    if (paused && window != NULL) SDL_SetWindowRelativeMouseMode(window, false);
    SDL_SetKeyboardFocus(paused ? NULL : window);
    portInputWebFocus(paused);
    portAudioWebPause(paused);
}
