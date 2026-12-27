/* The in-game updater's offer to move a Mac's app that cannot replace itself
 * (FORK-095 UPD-007): the question on the legal screen and its answer, and what
 * the Updates page says of a copy that was moved. The rules are
 * port_update_offer.c's and the folders port_update_move.c's; the run is
 * port_update_ui.c's (port_update_run.h). Off a Mac there is no move
 * (portUpdateAppMove), so nothing here asks or offers. Game thread only. */
/* SDL first and no <string.h>, as in port_update_ui.c. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

#include <ultra64.h>
#include <bondconstants.h>
#include <os_extension.h>
#include "joy.h"

#ifdef __APPLE__
#include "port_macos.h"
#endif
#include "port_update.h"
#include "port_update_app.h"
#include "port_update_files.h"
#include "port_update_move.h"
#include "port_update_offer.h"
#include "port_update_run.h"

extern s32 portInputP1PromptDevice(void);
extern s32 portInputDeviceModeIsN64(s32 device);
extern s32 portInputDeviceBindText(s32 device, const char *name, char *buf, s32 size);
extern s32 portVideoIniGetKey(const char *key, char *buf, s32 size);

_Static_assert(PORT_UPDATE_OFFER_A == A_BUTTON && PORT_UPDATE_OFFER_B == B_BUTTON &&
               PORT_UPDATE_OFFER_Z == Z_TRIG && PORT_UPDATE_OFFER_START == START_BUTTON,
               "the answers are read from the game's own buttons");

/* The "Runs from <folder> now." line holds 29 characters on the page. */
#define FOLDER_CHARS 14
#ifdef GE_UPDATE_TEST
#define TEST_ANSWER_FRAMES 90
#define TEST_PRESS_FRAMES 60
static int sPressIn;  /* frames to GE_UPDATE_TEST_PRESS's press; 0 for none */
#endif

static int sHasDest = -1;  /* a folder can take the app; -1: not asked yet */
static int sUp, sShown;    /* the question is on the legal screen, and for how many frames */
static long sBuild;        /* the build it names */
static char sRunsFrom[FOLDER_CHARS + 1];
static int sOldCopy;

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
    int at;

    if (env == NULL || move == NULL || name == NULL || !portUpdatePaths(env, &paths)) {
        return 0;
    }
    asked = *env;
    asked.move = move;
    return portUpdateMoveDest(&asked, &paths, name, build, 0, &at, app, size) != PORT_UPDATE_DEST_NONE;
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
    return portUpdateOfferHolds(launch, portUpdateUiRule(), sHasDest > 0, portUpdateUiState()->move_declined);
}

int portUpdateUiCanMove(void)
{
    return portUpdateOfferPageMoves(portUpdateUiMode(), portUpdateUiRule(), sHasDest > 0,
                                    portUpdateUiInFrontEnd(), 0);
}

/* ---- the question --------------------------------------------------------- */

void portUpdateOfferCollected(int atLaunch, int held, int result)
{
    const int declined = portUpdateUiState()->move_declined;
    const long build = portUpdateUiAvailable();
    char app[PORT_UPDATE_PATH];

    if (build != 0 && portUpdateUiInFrontEnd() &&
        portUpdateOfferAsks(held, result, portUpdateUiRule(), sHasDest > 0, declined)) {
        /* Again, now that the build is known: a yes must have somewhere to go. */
        sHasDest = findDest(build, app, sizeof(app));
        if (sHasDest) {
            sUp = 1;
            sShown = 0;
            sBuild = build;
            portUpdateAppNote("asked to move to %s", app);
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

int portUpdateOfferUp(void)
{
    return sUp;
}

void portUpdateOfferDrop(void)
{
    sUp = 0;
}

/* "Not now" is kept, and nothing else of the state changes. No run is busy
 * while the question is up. */
static void decline(void)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();
    struct PortUpdatePaths paths;
    struct PortUpdateState state;
    int kept = 0;

    if (env != NULL && portUpdatePaths(env, &paths)) {
        portUpdateStateRead(paths.state, &state);
        state.move_declined = 1;
        kept = portUpdateStateWrite(paths.state, &state);
    }
    if (!kept) {
        portUpdateAppNote("cannot keep the answer; the next launch asks again");
    }
    portUpdateUiReadState();
}

void portUpdateOfferFrameHeld(void)
{
    int answer = portUpdateOfferAnswer(joyGetButtonsPressedThisFrame(PLAYER_1, ANY_BUTTON), sShown);

#ifdef GE_UPDATE_TEST
    if (sShown == TEST_ANSWER_FRAMES && portUpdateTestAnswer() != PORT_UPDATE_ANSWER_NONE) {
        answer = portUpdateTestAnswer();
    }
#endif
    sShown++;
    if (answer == PORT_UPDATE_ANSWER_NONE) {
        return;
    }
    sUp = 0;
    if (answer == PORT_UPDATE_ANSWER_YES) {
        portUpdateAppNote("the player answered yes");
        portUpdateUiStartHeld(PORT_UPDATE_UI_MOVE);
        return;
    }
    if (answer == PORT_UPDATE_ANSWER_LATER) {
        portUpdateAppNote("the player answered later");
        return;
    }
    portUpdateAppNote("the player answered not now");
    decline();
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

/* The first of NAMES that DEVICE has a control for, in OUT; 0 when none. */
static int boundTo(s32 device, const char *const *names, char *out, s32 size)
{
    for (; *names != NULL; names++) {
        if (portInputDeviceBindText(device, *names, out, size) && out[0] != '\0' && SDL_strcmp(out, "unbound") != 0) {
            return 1;
        }
    }
    return 0;
}

/* The control that gives an answer on the input in use now. */
static const char *controlFor(int accept)
{
    /* The menu's own actions first, then the others that press A, Z, START or B
     * in a menu. A pad used as an N64 one has only the buttons themselves. */
    static const char *const yes[] = { "menu_accept", "use", "a", "z", "start", NULL };
    static const char *const no[] = { "menu_back", "next_inventory", "prev_inventory", "b", NULL };
    static char text[48];
    const s32 device = portInputP1PromptDevice();

    if (device > 0) {
        const int n64 = portInputDeviceModeIsN64(device) != 0;

        if (!boundTo(device, accept ? yes + (n64 ? 2 : 0) : no + (n64 ? 3 : 0), text, (s32) sizeof(text))) {
            snprintf(text, sizeof(text), "%s", accept ? "A" : "B");
        }
        return text;
    }
    if (!accept) {
        return "Esc or right-click";
    } else {
        char bound[128];

        portUpdateOfferAcceptKeys(text, sizeof(text), portVideoIniGetKey("start", bound, (s32) sizeof(bound)) ?
                                  bound : "");
        return text;
    }
}

const char *portUpdateOfferLine(int i)
{
    static char line[96];

    switch (i) {
    case 0:
        snprintf(line, sizeof(line), "Build %ld is out, but this copy\n", sBuild);
        return line;
    case 1:
        return "cannot update itself.\n";
    case 2:
        snprintf(line, sizeof(line), "%s: move to Applications and update\n", controlFor(1));
        return line;
    case 3:
        snprintf(line, sizeof(line), "%s: not now\n", controlFor(0));
        return line;
    default:
        return NULL;
    }
}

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

void portUpdateOfferReadPlace(void)
{
    sRunsFrom[0] = '\0';
    sOldCopy = 0;
#ifdef __APPLE__
    {
        const struct PortUpdateEnv *env = portUpdateAppEnv();
        const struct PortUpdateState *state = portUpdateUiState();

        if (env == NULL || env->bundle == NULL || SDL_strcmp(state->moved_to, env->bundle) != 0) {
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
