/* The in-game updater's move of a Mac's app that cannot replace itself (FORK-095
 * UPD-007): the launch that starts one without asking (owner decision,
 * 2026-12-27), whether the Updates page offers one, and what that page says of a
 * copy that was moved. The rules are port_update_offer.c's and the folders
 * port_update_move.c's; the run is port_update_ui.c's (port_update_run.h). Off a
 * Mac there is no move (portUpdateAppMove), so nothing here moves or offers.
 * Game thread only. */
#include <stdio.h>
#include <stdlib.h>

#include <ultra64.h>

#ifdef __APPLE__
#include "port_macos.h"
#endif
#include "port_update.h"
#include "port_update_app.h"
#ifdef __APPLE__
#include "port_update_bundle_plan.h"
#endif
#include "port_update_files.h"
#include "port_update_move.h"
#include "port_update_offer.h"
#include "port_update_run.h"
/* SDL3 after the game's headers and no <string.h>, as in port_update_ui.c. */
#include <SDL3/SDL.h>

/* The "Runs from <folder> now." line holds 29 characters on the page. */
#define FOLDER_CHARS 14
#ifdef GE_UPDATE_TEST
#define TEST_PRESS_FRAMES 60
static int sPressIn;  /* frames to GE_UPDATE_TEST_PRESS's press; 0 for none */
#endif

static int sHasDest = -1;  /* a folder can take the app; -1: not asked yet */
static char sRunsFrom[FOLDER_CHARS + 1];
static int sOldCopy;
static int sOtherFirst;

/* ---- the destination ------------------------------------------------------ */

/* The name a release's app has in its folder. */
static const char *appName(void)
{
    const struct PortUpdateFlavor *flavor;
    size_t i;

    for (i = 0; (flavor = portUpdateFlavorAt(i)) != NULL; i++) {
        if (flavor->kind == PORT_UPDATE_KIND_BUNDLE) {
            return flavor->folder;
        }
    }
    return NULL;
}

/* 1 when a folder can take BUILD, with the app's path there in APP. */
static int findDest(long build, char *app, size_t size)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();
    struct PortUpdateMove *move = portUpdateAppMove();
    const char *name = appName();
    struct PortUpdatePaths paths;
    struct PortUpdateEnv asked;
    unsigned long long id;
    int at;

    if (env == NULL || move == NULL || name == NULL || !portUpdatePaths(env, &paths)) {
        return 0;
    }
    asked = *env;
    asked.move = move;
    return portUpdateMoveDest(&asked, &paths, name, build, 0, &at, &id, app, size) != PORT_UPDATE_DEST_NONE;
}

void portUpdateOfferFindDest(void)
{
    char app[PORT_UPDATE_PATH];

    if (sHasDest < 0 && portUpdateOfferFits(portUpdateUiRule())) {
        sHasDest = findDest(0, app, sizeof(app));
    }
}

int portUpdateOfferHoldsLaunch(int launch)
{
    return portUpdateOfferHolds(launch, portUpdateUiRule(), sHasDest > 0);
}

int portUpdateUiCanMove(void)
{
    return portUpdateOfferPageMoves(portUpdateUiMode(), portUpdateUiRule(), sHasDest > 0,
                                    portUpdateUiInFrontEnd(), 0);
}

/* ---- the launch's move ---------------------------------------------------- */

void portUpdateOfferCollected(int atLaunch, int held, int result)
{
    const long build = portUpdateUiAvailable();
    char app[PORT_UPDATE_PATH];

    if (build != 0 && portUpdateUiInFrontEnd() &&
        portUpdateOfferMoves(held, result, portUpdateUiRule(), sHasDest > 0)) {
        /* Again, now that the build is known: the move must have somewhere to go. */
        sHasDest = findDest(build, app, sizeof(app));
        if (sHasDest) {
            /* The check was collected, so its run is over and the move's may begin.
             * Begun here, the legal screen is held with no frame in between. */
            portUpdateAppNote("moving to %s without asking", app);
            portUpdateUiStartHeld(PORT_UPDATE_UI_MOVE);
            return;
        }
    }
#ifdef GE_UPDATE_TEST
    if (atLaunch && result == PORT_UPDATE_AVAILABLE && portUpdateTestPress()) {
        sPressIn = TEST_PRESS_FRAMES + 1;  /* this frame's portUpdateOfferTestFrame takes one */
    }
#else
    (void) atLaunch;
#endif
}

#ifdef GE_UPDATE_TEST
void portUpdateOfferTestFrame(void)
{
    if (sPressIn == 0 || !portUpdateUiInFrontEnd() || --sPressIn != 0) {
        return;
    }
    portUpdateUiPressFirst();
}
#endif

/* ---- a copy that was moved, for the page ---------------------------------- */

#ifdef __APPLE__
/* 1 when the app at APP, a resolved path, is right in FOLDER, by whatever path
 * that is named. */
static int isIn(const char *app, const char *folder)
{
    const char *slash = SDL_strrchr(app, '/');
    char *real = realpath(folder, NULL);
    const int is = real != NULL && slash != NULL && SDL_strlen(real) == (size_t) (slash - app) &&
                   portUpdateStartsWith(app, real);

    free(real);
    return is;
}

/* The folder APP is in as the page names it, which is never one it is not in. */
static void nameFolder(const char *app)
{
    static const char *const names[] = { "/Applications", "~/Applications" };
    char folder[PORT_UPDATE_PATH], *slash;
    int i;

    for (i = 0; i < 2; i++) {
        if (portMacApplicationsFolder(i, portMacHomeFolder(), folder, sizeof(folder)) && isIn(app, folder)) {
            snprintf(sRunsFrom, sizeof(sRunsFrom), "%s", names[i]);
            return;
        }
    }
    snprintf(folder, sizeof(folder), "%s", app);
    slash = SDL_strrchr(folder, '/');
    if (slash == NULL) {
        return;
    }
    *slash = '\0';
    slash = SDL_strrchr(folder, '/');
    snprintf(sRunsFrom, sizeof(sRunsFrom), "%s", slash != NULL ? slash + 1 : folder);
}

/* The copy at APP is still in one of the folders a move uses. */
static int stillThere(const char *app)
{
    const struct PortUpdateMove *move = portUpdateAppMove();
    int i;

    for (i = 0; move != NULL && app[0] != '\0' && move->folders[i] != NULL; i++) {
        if (isIn(app, move->folders[i])) {
            return portUpdateExists(app);
        }
    }
    return 0;
}
#endif

#ifdef __APPLE__
/* Whether another copy's install still blocks this one. */
static void readOtherCopy(const struct PortUpdateEnv *env, const struct PortUpdateState *state)
{
    struct PortUpdatePaths paths;
    struct PortUpdatePlan plan;
    const int journalled = portUpdatePaths(env, &paths) && portUpdatePlanRead(&paths, &plan) && plan.whole;

    sOtherFirst = portUpdateOfferOtherFirst(state->outcome, journalled ? plan.app : "",
                                            journalled && portUpdateExists(plan.app), env->bundle);
}
#endif

void portUpdateOfferReadPlace(void)
{
    sRunsFrom[0] = '\0';
    sOldCopy = 0;
    sOtherFirst = 0;
#ifdef __APPLE__
    {
        const struct PortUpdateEnv *env = portUpdateAppEnv();
        const struct PortUpdateState *state = portUpdateUiState();

        if (env == NULL || env->bundle == NULL) {
            return;
        }
        readOtherCopy(env, state);
        if (SDL_strcmp(state->moved_to, env->bundle) != 0) {
            return;
        }
        nameFolder(env->bundle);
        sOldCopy = SDL_strcmp(state->moved_from, env->bundle) != 0 && stillThere(state->moved_from);
    }
#endif
}

const char *portUpdateUiRunsFrom(void)
{
    return sRunsFrom[0] != '\0' ? sRunsFrom : NULL;
}

int portUpdateUiOldCopy(void)
{
    return sOldCopy;
}

int portUpdateUiOtherFirst(void)
{
    return sOtherFirst;
}
