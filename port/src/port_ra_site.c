/* RetroAchievements (FORK-136, RA-004): the opener behind the Achievements
 * page's View on RetroAchievements row. port_ra_menu.c works out the
 * address and the row's words; this file asks the system's browser, and is
 * the only one of the client's files that includes SDL. An Apple TV has no
 * browser and a build with no window has none to ask. */
#if defined(GE_VIDEO) && !defined(GE_TVOS)
#include <SDL3/SDL.h>
#endif
#include <stddef.h>

#include "port_ra_menu.h"

extern void portConLogf(const char *fmt, ...); /* port_console.h, which brings in the game's headers */

int portRaSiteCanOpen(void)
{
#if defined(GE_VIDEO) && !defined(GE_TVOS)
    return 1;
#else
    return 0;
#endif
}

int portRaSiteOpen(const char *url)
{
    static const char site[] = "https://retroachievements.org/";
    size_t i;

    /* nothing but a page of the site itself is ever handed to a browser. Compared
     * by hand: the game's string.h and SDL's do not agree, so neither is used here. */
    if (url == NULL) {
        return 0;
    }
    for (i = 0; i < sizeof(site) - 1; i++) {
        if (url[i] != site[i]) {
            return 0;
        }
    }
#if defined(GE_VIDEO) && !defined(GE_TVOS)
    if (!SDL_OpenURL(url)) { /* SDL3: true when the page was opened */
        portConLogf("ge: ra: cannot open %s: %s\n", url, SDL_GetError());
        return 0;
    }
    portConLogf("ge: ra: opened %s\n", url);
    return 1;
#else
    return 0;
#endif
}
