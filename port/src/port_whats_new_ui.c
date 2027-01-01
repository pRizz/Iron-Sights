/* What's New (FORK-117): the notice on the file-select screen, and the
 * opener behind the page's Full List on GitHub button. The list, the record
 * of shown lines and the page's text are port_whats_new.c's; front.c draws
 * the page as an Options sheet and port_watchpages.c as a watch page. */
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif
#include <stdio.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "game/textrelated.h"
#include "game/front.h"
#include "port_about.h"
#include "port_buildinfo.h"
#include "port_hud.h"
#include "port_whats_new.h"
#if !defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
/* After the game's headers: SDL3 brings <stdbool.h>, whose bool the game's own typedef
 * (bondtypes.h) cannot follow (FORK-148) */
#include <SDL3/SDL.h>
#endif

extern s16 viGetX(void);
extern s16 viGetY(void);

/* front.c's 440 x 330 menu coordinates: the label ends where "Exit Game" does
 * and sits inside the backdrop (from y 16) and above the folders (their
 * paperclips reach y 35), so its click box touches neither. */
#define NOTICE_RIGHT    419
#define NOTICE_TOP      19
#define NOTICE_SCALE    0.8f    /* the file-select buttons' text size */
#define NOTICE_INK      0xFFFFFFFFu
#define NOTICE_DOT      0x4DA6FFFFu
#define NOTICE_DOT_SIZE 6
#define NOTICE_DOT_GAP  4
#define NOTICE_HIT_PAD  4

static f32 sLeft, sUp, sRight, sDown;   /* the click box; empty while not shown */

/* A filled dot NOTICE_DOT_SIZE across, its left edge at x and its centre at
 * centerY, drawn as the renderer's feathered ellipse (port_hud.c), so its
 * edge is smooth at the window's own resolution rather than stepped in menu
 * units. */
static Gfx *noticeDot(Gfx *gdl, s32 x, f32 centerY)
{
    const f32 radius = NOTICE_DOT_SIZE * 0.5f;

    return portHudEllipse(gdl, x + radius, centerY, radius, radius, 0.0f, 0.0f, NOTICE_DOT);
}

/* The middle of the label's capitals for a line drawn from top: a glyph's ink
 * runs from baseline to baseline + height, both scaled with the text
 * (textrelated.c). textMeasure's height is the unscaled line, with room below
 * the baseline, so centring on it put the dot 1.4 units low. */
static f32 noticeCapsMiddle(s32 top)
{
    const struct fontchar *cap = &ptrFontZurichBoldChars['W' - 0x21];

    return top + (cap->baseline + cap->height * 0.5f) * NOTICE_SCALE;
}

Gfx *portWhatsNewNoticeDraw(Gfx *gdl)
{
    char label[] = "What's New\n";
    s32 height = 0, width = 0, x, y = NOTICE_TOP, dotX;
    f32 dotY;

    sLeft = sUp = sRight = sDown = 0.0f;
    if (!portWhatsNewUnread())
    {
        return gdl;
    }
    gdl = microcode_constructor(gdl);   /* text setup, not the art's combiner */
    portTextScale(NOTICE_SCALE);
    textMeasure(&height, &width, label, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    x = NOTICE_RIGHT - width;
    dotX = x - NOTICE_DOT_GAP - NOTICE_DOT_SIZE;
    dotY = noticeCapsMiddle(y);
    sLeft = (f32) (dotX - NOTICE_HIT_PAD);
    sUp = (f32) (y - NOTICE_HIT_PAD);
    sRight = (f32) (NOTICE_RIGHT + NOTICE_HIT_PAD);
    sDown = (f32) (y + height + NOTICE_HIT_PAD);
    gdl = textRender(gdl, &x, &y, label, ptrFontZurichBoldChars, ptrFontZurichBold,
        NOTICE_INK, viGetX(), viGetY(), 0, 0);
    portTextScale(1.0f);
    gdl = noticeDot(gdl, dotX, dotY);
    return microcode_constructor(gdl);
}

s32 portWhatsNewNoticeHit(f32 x, f32 y)
{
    return sRight > sLeft && sLeft <= x && x <= sRight && sUp <= y && y <= sDown;
}

/* FULL LIST ON GITHUB. A browser lets a page open a tab only on the player's
 * own press, and the game acts on a press a frame later, so the page does the
 * opening and says whether the tab came (web/src/open-link.ts). */
#if defined(__EMSCRIPTEN__)
EM_JS(int, pageOpenLink, (const char *url), {
    return typeof Module['onOpenLink'] === 'function' ? (Module['onOpenLink'](UTF8ToString(url)) | 0) : 0;
});
#endif

int portWhatsNewShowFullList(void)
{
    char url[160];

    if (!portWhatsNewFullListUrl(PORT_BUILD_DOWNLOADS_URL, url, (int) sizeof(url)) || !portAboutUrlAllowed(url)) {
        return PORT_WHATS_NEW_SHOWN_FAILED;
    }
#if defined(__EMSCRIPTEN__)
    {
        const int shown = pageOpenLink(url);

        return (shown == PORT_WHATS_NEW_SHOWN_OPENED || shown == PORT_WHATS_NEW_SHOWN_LINK)
             ? shown : PORT_WHATS_NEW_SHOWN_FAILED;
    }
#elif defined(GE_VIDEO)
    if (!SDL_OpenURL(url)) {   /* SDL3: true is opened */
        fprintf(stderr, "ge: whats new: cannot open %s: %s\n", url, SDL_GetError());
        return PORT_WHATS_NEW_SHOWN_FAILED;
    }
    return PORT_WHATS_NEW_SHOWN_OPENED;
#else
    return PORT_WHATS_NEW_SHOWN_FAILED;   /* a build with no window has no browser to ask */
#endif
}
