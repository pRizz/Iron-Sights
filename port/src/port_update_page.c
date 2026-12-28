/* The in-game updater's Updates page (port_update_ui.h, FORK-095 UPD-003),
 * which both menus draw from portUpdatesPage (port_download_page.h). The
 * option, the run and the other screens are port_update_ui.c's, read through
 * port_update_run.h. */
#include <stdio.h>

#include "port_download_page.h"
#include "port_update.h"
#include "port_update_app.h"
#include "port_update_files.h"
#include "port_update_offer.h"
#include "port_update_run.h"
#include "port_update_ui.h"
/* SDL3 after the game's headers and no <string.h>, as in port_update_ui.c. */
#include <SDL3/SDL.h>

void portUpdateUiMegabytes(char *out, size_t size, long kb)
{
    snprintf(out, size, "%ld.%ld MB", kb / 1024, (kb % 1024) * 10 / 1024);
}

/* ---- the Updates page ------------------------------------------------------ */

/* Open Release Page, where this copy cannot install: the newest build seen,
 * or the latest release. */
static void openReleasePage(void)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();
    const struct PortUpdateState *state = portUpdateUiState();
    char url[320];

    if (env == NULL) {
        return;
    }
    if (state->newest_tag[0] != '\0' && state->newest > env->build) {
        snprintf(url, sizeof(url), "%s/tag/%s", env->downloads_url, state->newest_tag);
    } else {
        snprintf(url, sizeof(url), "%s/latest", env->downloads_url);
    }
    portUpdateAppNote("opening %s", url);
    if (!SDL_OpenURL(url)) { /* SDL3: true when the page was opened */
        portUpdateAppNote("cannot open the release page: %s", SDL_GetError());
    }
}

static const char *statusLine(void)
{
    static char line[48];
    const struct PortUpdateEnv *env = portUpdateAppEnv();
    const struct PortUpdateState *state = portUpdateUiState();

    if (env == NULL || !portUpdateUiEligible()) {
        return "This copy cannot update.\n";
    }
    if (portUpdateUiBusy()) {
        const int phase = portUpdateUiPhase();
        const long build = portUpdateUiBuild();

        if (phase == PORT_UPDATE_PHASE_DOWNLOADING) {
            char mb[32];
            portUpdateUiMegabytes(mb, sizeof(mb), portUpdateUiKbytes());
            snprintf(line, sizeof(line), "Downloading: %s\n", mb);
            return line;
        }
        if (phase == PORT_UPDATE_PHASE_INSTALLING) {
            snprintf(line, sizeof(line), "Installing build %ld...\n", build);
            return line;
        }
        return "Checking for updates...\n";
    }
    if (portUpdateUiPending() != 0) {
        snprintf(line, sizeof(line), "Build %ld starts next time.\n", portUpdateUiPending());
        return line;
    }
    if (portUpdateUiMoveDropped()) {
        return portUpdateOfferDroppedLine(0);
    }
    if (portUpdateUiAvailable() != 0 && portUpdateUiOtherFirst()) {
        return "Start your other copy first.\n";
    }
    if (portUpdateUiAvailable() != 0) {
        snprintf(line, sizeof(line),
                 portUpdateUiCanInstall() ? "Build %ld is available.\n" : "Build %ld is out (read-only).\n",
                 portUpdateUiAvailable());
        return line;
    }
    if (portUpdateUiRunsFrom() != NULL) {
        snprintf(line, sizeof(line), "Runs from %s now.\n", portUpdateUiRunsFrom());
        return line;
    }
    if (state->last_check == 0) {
        return "Not checked yet.\n";
    }
    if (state->outcome == PORT_UPDATE_FAILED) {
        return "Last check failed.\n";
    }
    snprintf(line, sizeof(line), "Up to date (build %ld).\n", env->build);
    return line;
}

/* The line under the status line, or NULL: a dropped move's second, or the
 * one under "Runs from ... now.". */
static const char *underLine(void)
{
    if (portUpdateUiMoveDropped()) {
        return portUpdateOfferDroppedLine(1);
    }
    return portUpdateUiEligible() && !portUpdateUiBusy() && portUpdateUiPending() == 0 &&
           portUpdateUiAvailable() == 0 && portUpdateUiRunsFrom() != NULL && portUpdateUiOldCopy() ?
           "The old copy can be deleted.\n" : NULL;
}

static const char *infoLine(int i)
{
    /* Short enough for the watch face (about 29 characters a line). */
    static const char *const lines[] = {
        "Checks GitHub at most twice\n",
        "a day for a newer build.\n",
        "Automatic installs it at\n",
        "launch; Notify only tells\n",
        "you. Saves and settings stay.\n",
        "Install from the main menu.\n",
    };
    const int fixed = (int) (sizeof(lines) / sizeof(lines[0]));

    if (i >= 0 && i < fixed) {
        return lines[i];
    }
    return i == fixed ? statusLine() : i == fixed + 1 ? underLine() : NULL;
}

/* What the first button does: */
enum { ACT_CHECK, ACT_CANCEL, ACT_WAIT, ACT_INSTALL, ACT_MOVE, ACT_PAGE };

static int firstAction(int watch)
{
    if (!portUpdateUiEligible()) {
        return ACT_PAGE;
    }
    if (portUpdateUiBusy()) {
        return portUpdateUiPhase() == PORT_UPDATE_PHASE_INSTALLING ? ACT_WAIT : ACT_CANCEL;
    }
    if (portUpdateUiAvailable() != 0 && !watch) {
        return portUpdateUiCanInstall() && portUpdateUiInFrontEnd() ? ACT_INSTALL :
               portUpdateUiCanMove() ? ACT_MOVE : ACT_PAGE;
    }
    return ACT_CHECK;
}

static const char *actionText(int action)
{
    static char line[40];

    switch (action) {
    case ACT_CANCEL:  return "Cancel\n";
    case ACT_WAIT:    return "Installing...\n";
    case ACT_PAGE:    return "Open Release Page\n";
    case ACT_MOVE:    return "Move and Update\n";
    case ACT_INSTALL:
        snprintf(line, sizeof(line), "Install Build %ld\n", portUpdateUiAvailable());
        return line;
    default:          return "Check for Updates\n";
    }
}

static void doAction(int action)
{
    switch (action) {
    case ACT_CANCEL:  portUpdateUiCancel(); break;
    case ACT_WAIT:    break;
    case ACT_PAGE:    openReleasePage(); break;
    case ACT_INSTALL: portUpdateUiStart(PORT_UPDATE_UI_INSTALL); break;
    case ACT_MOVE:    portUpdateUiStart(PORT_UPDATE_UI_MOVE); break;
    default:          portUpdateUiStart(PORT_UPDATE_UI_CHECK); break;
    }
}

static const char *actionLabel(int action)
{
    /* One button: no What's New until the releases say what is new. */
    return action == 0 ? actionText(firstAction(0)) : NULL;
}

static void primaryAction(void)
{
    doAction(firstAction(0));
}

#ifdef GE_UPDATE_TEST
void portUpdateUiPressFirst(void)
{
    const int action = firstAction(0);

    portUpdateAppNote("test: GE_UPDATE_TEST_PRESS presses %.*s", (int) SDL_strlen(actionText(action)) - 1,
                      actionText(action));
    if (action != ACT_PAGE) {  /* a run by itself never opens a browser */
        doAction(action);
    }
}

/* Notes what the page shows, whether it is open or not, each time that changes
 * and no run is in progress, so that update_e2e_macos.py can read its lines from
 * a hidden run. */
void portUpdateUiTestPage(void)
{
    static char last[160];
    const char *status, *under, *button;
    char line[sizeof(last)];

    if (!portUpdateTestPage() || portUpdateUiBusy()) {
        return;
    }
    status = statusLine();
    under = underLine();
    button = actionText(firstAction(0));
    snprintf(line, sizeof(line), "%.*s%s%.*s [%.*s]", (int) SDL_strlen(status) - 1, status, under != NULL ? " " : "",
             under != NULL ? (int) SDL_strlen(under) - 1 : 0, under != NULL ? under : "",
             (int) SDL_strlen(button) - 1, button);
    if (SDL_strcmp(line, last) != 0) {
        SDL_strlcpy(last, line, sizeof(last));
        portUpdateAppNote("test: the page says %s", line);
    }
}
#endif

static int noFiles(void)
{
    return 0;
}

int portUpdatesActionOpensBrowser(int watch)
{
    return firstAction(watch) == ACT_PAGE;
}

const char *portUpdatesWatchActionLabel(void)
{
    return actionText(firstAction(1));
}

void portUpdatesWatchAction(void)
{
    doAction(firstAction(1));
}

const struct PortDownloadPage portUpdatesPage = {
    infoLine,
    actionLabel,
    primaryAction,
    noFiles,
    NULL,
    NULL,
    "@updates_action",
    NULL,
};
