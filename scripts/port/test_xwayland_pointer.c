/* ROM-free tests of the XWayland pointer reset (FORK-091, on release FORK-092,
 * port/src/port_xwayland_pointer.c): when regaining focus resets the cursor,
 * and that a reset shows, then hides, the system cursor and leaves it hidden.
 * Built by scripts/port/test_xwayland_pointer.sh against a stand-in SDL3/SDL.h
 * that declares the calls the module makes; this file defines them and
 * records each show (1) and hide (0). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "port_xwayland_pointer.h"

static int s_failures;
static int s_cursorShown;
static const char *s_driver;
static int s_calls[8];
static int s_callCount;

static void expect(int condition, const char *what)
{
    if (!condition)
    {
        printf("FAIL: %s\n", what);
        s_failures++;
    }
}

#define CURSOR_SHOW 1
#define CURSOR_HIDE 0

static bool cursorSet(int shown)
{
    if (s_callCount < (int) (sizeof(s_calls) / sizeof(s_calls[0])))
    {
        s_calls[s_callCount] = shown;
    }
    s_callCount++;
    s_cursorShown = shown;
    return true;
}

bool SDL_CursorVisible(void)
{
    return s_cursorShown != 0;
}

bool SDL_ShowCursor(void)
{
    return cursorSet(CURSOR_SHOW);
}

bool SDL_HideCursor(void)
{
    return cursorSet(CURSOR_HIDE);
}

const char *SDL_GetCurrentVideoDriver(void)
{
    return s_driver;
}

typedef struct ResetCase
{
    const char *name;
    const char *driver;
    const char *wayland; /* NULL: WAYLAND_DISPLAY unset */
    int cursorShown;
    int wantReset;
} ResetCase;

static const ResetCase kCases[] = {
    {"XWayland, cursor hidden", "x11", "wayland-0", 0, 1},
    {"XWayland, cursor shown", "x11", "wayland-0", 1, 0},
    {"plain X11 (no Wayland display)", "x11", NULL, 0, 0},
    {"empty Wayland display", "x11", "", 0, 0},
    {"SDL's Wayland driver", "wayland", "wayland-0", 0, 0},
    {"offscreen driver", "offscreen", "wayland-0", 0, 0},
    {"no video driver", NULL, "wayland-0", 0, 0},
};

static void runCase(const ResetCase *c, void (*reset)(void), const char *when)
{
    char what[160];

    snprintf(what, sizeof(what), "%s (%s): policy", c->name, when);
    expect(portXwaylandPointerNeedsReset(c->driver, c->wayland, c->cursorShown) == c->wantReset, what);

    s_driver = c->driver;
    s_cursorShown = c->cursorShown;
    s_callCount = 0;
    if (c->wayland != NULL)
    {
        setenv("WAYLAND_DISPLAY", c->wayland, 1);
    }
    else
    {
        unsetenv("WAYLAND_DISPLAY");
    }
    reset();

    if (c->wantReset)
    {
        snprintf(what, sizeof(what), "%s (%s): shows, then hides, the cursor", c->name, when);
        expect(s_callCount == 2 && s_calls[0] == CURSOR_SHOW && s_calls[1] == CURSOR_HIDE, what);
    }
    else
    {
        snprintf(what, sizeof(what), "%s (%s): leaves the cursor alone", c->name, when);
        expect(s_callCount == 0, what);
    }
    snprintf(what, sizeof(what), "%s (%s): cursor ends as it began", c->name, when);
    expect(s_cursorShown == c->cursorShown, what);
}

int main(void)
{
    size_t i, n = 0;

    for (i = 0; i < sizeof(kCases) / sizeof(kCases[0]); i++)
    {
        runCase(&kCases[i], portXwaylandPointerFocusGained, "focus"); /* FORK-091 */
        runCase(&kCases[i], portXwaylandPointerReleased, "release");  /* FORK-092 */
        n += 2;
    }
    if (s_failures != 0)
    {
        printf("test_xwayland_pointer: %d failure(s)\n", s_failures);
        return 1;
    }
    printf("test_xwayland_pointer: %zu cases passed\n", n);
    return 0;
}
