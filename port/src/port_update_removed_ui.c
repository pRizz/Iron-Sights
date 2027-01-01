/* The message box for a Mac's app that did not start and has no older one to put
 * back (env->removing in port_update.h, FORK-095 UPD-008). It comes before any
 * window, as main.c's portMacStopWithoutRoot's does. */
/* SDL first and no <string.h>, as in port_update_ui.c. */
#include <SDL3/SDL.h>
#include <stdlib.h>

#include "port_modal.h"
#include "port_update_app.h"
#include "port_update_notice.h"

void portUpdateRemovedShow(const char *app)
{
    char text[PORT_UPDATE_PATH + 128];  /* a folder's name and the words around it */

    /* A run nobody watches shows nothing and does not wait, as in video.c's
     * portShowErrorBox, which does not say when SDL could not show its box. */
    if (getenv("GE_FRAMES") != NULL || getenv("GE_NOMSGBOX") != NULL) {
        return;
    }
    portUpdateNoticeRemoved(text, sizeof(text), app);
    portModalBegin();
    /* SDL3 (FORK-148, UPS-003): true when the box was shown. */
    if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Iron Sights", text, NULL)) {
        portUpdateAppNote("the message box could not be shown: %s", SDL_GetError());
    }
    portModalEnd();
}
