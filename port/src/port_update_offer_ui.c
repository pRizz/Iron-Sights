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

#ifdef __APPLE__
#include "port_macos.h"
#endif
#include "port_console.h"
#include "port_front_dialog.h"
#include "port_update.h"
#include "port_update_app.h"
#include "port_update_files.h"
#include "port_update_move.h"
#include "port_update_offer.h"
#include "port_update_run.h"

extern s32 portVideoIniGetKey(const char *key, char *buf, s32 n);  /* video.c: a control's keys */

/* The "Runs from <folder> now." line holds 29 characters on the page. */
#define FOLDER_CHARS 14
#ifdef GE_UPDATE_TEST
#define TEST_ANSWER_FRAMES 90
#define TEST_PRESS_FRAMES 60
static int sPressIn;  /* frames to GE_UPDATE_TEST_PRESS's press; 0 for none */
#endif

static int sHasDest = -1;  /* a folder can take the app; -1: not asked yet */
static int sUp, sShown;    /* the question is on the legal screen, and for how many frames */
static int sLeftWas, sRightWas;  /* the arrow keys, last frame */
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

static void putUp(long build)
{
    const char *answers[PORT_UPDATE_OFFER_ANSWERS];
    char title[128];  /* what the dialog holds */
    int i;

    for (i = 0; i < PORT_UPDATE_OFFER_ANSWERS; i++) {
        answers[i] = portUpdateOfferAnswerText(i);
    }
    portUpdateOfferQuestion(title, sizeof(title), build);
    portFrontDlgOpen(title, answers, PORT_UPDATE_OFFER_ANSWERS, PORT_UPDATE_OFFER_LIT);
    sUp = 1;
    sShown = 0;
}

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
            putUp(build);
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
    portFrontDlgClose();
}

/* "Don't Ask Again" is kept, and nothing else of the state changes. No run is busy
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

/* 1 when the player has bound the key at CODE to a control the dialog hears itself,
 * by a button or by what the menus turn into A or B. The dialog then acts on the
 * press, on this frame or the next, and the arrow must not act on it too. */
static int dialogHears(SDL_Scancode code)
{
    static const char *const controls[] = {
        "c_left", "c_right", "dpad_left", "dpad_right", "a", "z", "start", "b",
        "use", "menu_accept", "menu_back", "prev_inventory", "next_inventory",
    };
    char bound[256];
    size_t i;

    for (i = 0; i < SDL_arraysize(controls); i++) {
        if (portVideoIniGetKey(controls[i], bound, sizeof(bound)) &&
            portUpdateOfferKeyIn(bound, SDL_GetScancodeName(code))) {
            return 1;
        }
    }
    return 0;
}

/* A new press of Left or Right steps the lit answer. The keys are followed from
 * the question's first frame, so one held since before an answer counts, or typed
 * in the console, does not step. */
static void stepByArrows(void)
{
    static int noinput = -1;
    const Uint8 *keys;
    int left, right, dir;

    if (noinput < 0) {
        noinput = getenv("GE_NOINPUT") != NULL;
    }
    if (noinput) {
        return;
    }
    keys = SDL_GetKeyboardState(NULL);
    left = keys[SDL_SCANCODE_LEFT] != 0;
    right = keys[SDL_SCANCODE_RIGHT] != 0;
    dir = portUpdateOfferArrowStep(sLeftWas, sRightWas, left, right);
    sLeftWas = left;
    sRightWas = right;
    if (dir == 0 || !portUpdateOfferTakes(sShown) || portConIsOpen() ||
        dialogHears(dir < 0 ? SDL_SCANCODE_LEFT : SDL_SCANCODE_RIGHT)) {
        return;
    }
    portFrontDlgStep(dir);
}

/* The answer given this frame: a test build's own at its frame, else the dialog's. */
static int answerNow(void)
{
    int pick;

#ifdef GE_UPDATE_TEST
    if (sShown == TEST_ANSWER_FRAMES && portUpdateTestAnswer() != PORT_UPDATE_ANSWER_NONE) {
        return portUpdateTestAnswer();
    }
#endif
    if (!portUpdateOfferTakes(sShown)) {
        return PORT_UPDATE_ANSWER_NONE;
    }
    pick = portFrontDlgTick();
    return pick == PORT_FRONT_DLG_RUNNING ? PORT_UPDATE_ANSWER_NONE : portUpdateOfferResult(pick);
}

void portUpdateOfferFrameHeld(void)
{
    int answer;

    /* The File Select closes any dialog as it opens. A harness can go there and
     * back with the question up; holding on would show nothing to answer. */
    if (!portFrontDlgIsOpen()) {
        portUpdateOfferDrop();
        portUpdateAppNote("the question's dialog was closed elsewhere; dropped");
        return;
    }
    stepByArrows();  /* before the answer: an arrow and Enter in one frame answer the new one */
    answer = answerNow();
    sShown++;
    if (answer == PORT_UPDATE_ANSWER_NONE) {
        return;
    }
    portUpdateOfferDrop();
    if (answer == PORT_UPDATE_ANSWER_YES) {
        portUpdateAppNote("the player answered yes");
        portUpdateUiStartHeld(PORT_UPDATE_UI_MOVE);
        return;
    }
    if (portUpdateOfferKeeps(answer)) {
        portUpdateAppNote("the player answered don't ask again");
        decline();
        return;
    }
    portUpdateAppNote("the player answered later");
}

Gfx *portUpdateOfferDraw(Gfx *gdl)
{
    return sUp ? portFrontDlgDraw(gdl, PORT_UPDATE_OFFER_DIM) : gdl;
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
