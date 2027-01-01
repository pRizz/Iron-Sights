/* The in-game updater's screens and worker (port_update_ui.h, FORK-095
 * UPD-003): the Updates option, the run on its own thread, the legal-screen
 * indicator and the file-select notice. The Updates page is
 * port_update_page.c and the move of the app port_update_offer_ui.c, which
 * use the run through port_update_run.h. The run itself is port_update.c's; the
 * paths, the log and the restart are port_update_startup.c's
 * (port_update_app.h). */
#include <stdio.h>

#include <ultra64.h>
#include <bondconstants.h>
#include "boss.h"

#ifdef __APPLE__
#include "port_macos.h"
#endif
#include "port_update.h"
#include "port_update_app.h"
#include "port_update_files.h"
#ifdef __APPLE__
#include "port_update_bundle_plan.h"
#endif
#include "port_update_gate.h"
#include "port_update_move.h"
#include "port_update_notice.h"
#include "port_update_offer.h"
#include "port_update_run.h"
#include "port_update_ui.h"
/* After the game's headers: SDL3 brings <stdbool.h>, whose bool the game's
 * own typedef (bondtypes.h) cannot follow. No <string.h>: SDL_strcmp and its
 * like stand in, as they did under SDL2. */
#include <SDL3/SDL.h>

extern s32 portIniWriteStrs(const char *section, const char *const *keys, const char *const *vals, s32 n);
extern s32 portInputP1PromptDevice(void);

/* A launch run that the legal screen has not held by then (a harness that
 * boots straight into a stage) no longer waits for it. */
#define LAUNCH_HOLD_FRAMES 600
#ifdef __APPLE__
/* How long a mission's load waits for a swap: its renames, and also the removal
 * of an earlier kept app and earlier releases' folders and the state's write. */
#define SWAP_WAIT_MS 10000
#ifdef GE_UPDATE_TEST
void portUpdateTestHold(const char *name);  /* port_update_startup.c */
#else
#define portUpdateTestHold(name) ((void) 0)
#endif
#endif

/* ---- the option ----------------------------------------------------------- */

static int sMode = PORT_UPDATE_DEFAULT_MODE;
static const char *const kModeIni[] = { "off", "notify", "automatic" };

int portUpdateOptionGet(const char *key, int *out)
{
    if (SDL_strcmp(key, "mode") != 0) {
        return 0;
    }
    *out = sMode;
    return 1;
}

int portUpdateOptionSet(const char *key, int value)
{
    const char *keys[1] = { "mode" }, *values[1];

    if (SDL_strcmp(key, "mode") != 0) {
        return 0;
    }
    if (value < PORT_UPDATE_OFF || value > PORT_UPDATE_AUTOMATIC) {
        value = PORT_UPDATE_DEFAULT_MODE;
    }
    values[0] = kModeIni[value];
    portIniWriteStrs("[updates]", keys, values, 1);
    sMode = value;
    return 1;
}

void portUpdateOptionsLoad(void)
{
    sMode = portUpdateAppIniMode();
}

/* ---- the run, on its own thread ------------------------------------------- */

static struct {
    SDL_AtomicInt busy;    /* a worker is running or waits to be collected */
    SDL_AtomicInt done;    /* the worker has finished: result and msg are set */
    SDL_AtomicInt phase;   /* enum PortUpdatePhase, -1 before the first */
    SDL_AtomicInt build;
    SDL_AtomicInt kbytes;  /* package KB received */
    SDL_AtomicInt cancel;
#ifdef __APPLE__
    SDL_AtomicInt gate;    /* enum PortUpdateGate: the worker's swap or a mission's load */
#endif
    struct PortUpdateEnv env;
    int kind, force, launch, result;  /* launch: the legal screen waits for it */
    int atLaunch;
    char msg[256];
} sRun;

static struct PortUpdateState sState;
static int sStarted, sEligible = -1, sWritable = -1;
#ifdef __APPLE__
static int sSameDisk = -1;
#endif
static long sPendingBuild;     /* installed while in a mission: used at the next start */
static int sStartMoved;        /* a moved app that waits for the front end to be started */
static int sMoveDropped;       /* a mission's load overtook the page's move */
static long sFrames, sHeldAt;  /* frames seen, and the last the legal screen held */

static void progress(void *user, int phase, long build, long long bytes)
{
    (void) user;
    SDL_SetAtomicInt(&sRun.phase, phase);
    SDL_SetAtomicInt(&sRun.build, (int) build);
    SDL_SetAtomicInt(&sRun.kbytes, (int) (bytes / 1024));
}

static int cancelled(void *user)
{
    (void) user;
    return SDL_GetAtomicInt(&sRun.cancel) != 0;
}

#ifdef __APPLE__
/* Moves the gate by EVENT, in one step for both threads; returns the state it
 * was in. */
static int gate(int event)
{
    int was;

    do {
        was = SDL_GetAtomicInt(&sRun.gate);
    } while (!SDL_CompareAndSwapAtomicInt(&sRun.gate, was, portUpdateGateNext(was, event)));
    return was;
}

/* A Mac's swap moves the running app itself, so never under a mission. Once
 * granted, no mission loads until the run is collected. */
static int maySwap(void *user)
{
    int granted;

    (void) user;
    portUpdateTestHold("GE_UPDATE_TEST_ASK_MS");
    granted = gate(PORT_UPDATE_GATE_ASK) == PORT_UPDATE_GATE_FRONT;
    if (granted) {
        portUpdateTestHold("GE_UPDATE_TEST_SWAP_MS");
    }
    return granted;
}
#endif

static int worker(void *data)
{
    (void) data;
    sRun.result = portUpdateRun(&sRun.env, sRun.force, sRun.msg, sizeof(sRun.msg));
    SDL_SetAtomicInt(&sRun.done, 1);  /* a full barrier: result and msg are visible first */
    return 0;
}

static void readState(void)
{
    struct PortUpdatePaths paths;
    const struct PortUpdateEnv *env = portUpdateAppEnv();

    SDL_memset(&sState, 0, sizeof(sState));
    if (env != NULL && portUpdatePaths(env, &paths)) {
        portUpdateStateRead(paths.state, &sState);
    }
    portUpdateOfferReadPlace();
}

static int eligible(void)
{
    if (sEligible < 0) {
        char why[160];
        const struct PortUpdateEnv *env = portUpdateAppEnv();

        sEligible = env != NULL && portUpdateEligible(env, why, sizeof(why));
        if (env != NULL && !sEligible) {
            portUpdateAppNote("%s; this copy cannot update itself", why);
        }
    }
    return sEligible;
}

#ifdef __APPLE__
/* The app is on the disk of Data/Updates/, where it is swapped from: 1, 0, or
 * -1 when either cannot be read. */
static int onDataDisk(const struct PortUpdateEnv *env)
{
    struct PortUpdatePaths paths;

    if (!portUpdatePaths(env, &paths)) {
        return -1;
    }
    portUpdateMakeParents(paths.state);  /* or, where it cannot be made, the root says */
    return portMacSameDisk(env->bundle, portUpdateExists(paths.dir) ? paths.dir : env->root);
}

/* enum PortUpdateReplace. The app is asked about, never written to; the system
 * is asked once a run. A mark (no_swap) may be set by any run, so it is
 * compared each time. */
static int replaceRule(void)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();

    if (!eligible() || env->bundle == NULL) {
        return PORT_UPDATE_REPLACE_INELIGIBLE;
    }
    if (sWritable < 0) {
        sWritable = portMacAppReplaceable(env->bundle);
        sSameDisk = onDataDisk(env);
    }
    return portUpdateReplaceRule(1, sWritable, sSameDisk,
                                 portUpdateMarked(&sState, env->bundle, portUpdateIdOf(env->bundle)));
}

/* 1 when the launch's install may install; else it only checks, and says why. */
static int launchInstalls(int force)
{
    const int rule = replaceRule();
    const char *reason = portUpdateReplaceReason(rule);

    if (portUpdateLaunchMayInstall(rule, force)) {
        return 1;
    }
    if (reason != NULL) {
        portUpdateAppNote("this copy cannot replace itself: %s", reason);
    }
    return 0;
}
#endif

/* The program folder takes new files (an AppImage is replaced beside
 * $APPIMAGE, which the swap checks itself). */
static int canInstall(void)
{
#ifdef __APPLE__
    return replaceRule() == PORT_UPDATE_REPLACE_OK;
#else
    const struct PortUpdateEnv *env = portUpdateAppEnv();

    if (!eligible()) {
        return 0;
    }
    if (sWritable < 0) {
        sWritable = env->appimage != NULL || portUpdateFolderWritable(env->exe_dir);
    }
    return sWritable;
#endif
}

static int busy(void)
{
    return SDL_GetAtomicInt(&sRun.busy) != 0;
}

static int inFrontEnd(void)
{
    return bossGetStageNum() == LEVELID_TITLE;
}

/* A newer build that a check saw and that was not rolled back. */
static long available(void)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();

    if (env == NULL || sPendingBuild != 0 || sState.newest_tag[0] == '\0' || sState.newest <= env->build ||
        sState.newest == sState.bad_build) {
        return 0;
    }
    return sState.newest;
}

/* hold: a run the legal screen waits for. */
static void start(int kind, int force, int hold, int atLaunch)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();
    struct PortUpdateMove *move = kind == PORT_UPDATE_UI_MOVE ? portUpdateAppMove() : NULL;
    SDL_Thread *thread;

    if (env == NULL || busy() || !eligible() || (kind == PORT_UPDATE_UI_MOVE && move == NULL)) {
        return;
    }
    sMoveDropped = 0;
    sRun.env = *env;
    sRun.env.move = move;
    sRun.env.check_only = kind == PORT_UPDATE_UI_CHECK;
    sRun.env.progress = progress;
    sRun.env.cancelled = cancelled;
#ifdef __APPLE__
    sRun.env.may_swap = maySwap;
#endif
    sRun.env.user = NULL;
    sRun.kind = kind;
    sRun.force = force;
    sRun.launch = hold;
    sRun.atLaunch = atLaunch;
    sRun.msg[0] = '\0';
    SDL_SetAtomicInt(&sRun.phase, -1);
    SDL_SetAtomicInt(&sRun.kbytes, 0);
    SDL_SetAtomicInt(&sRun.cancel, 0);
    SDL_SetAtomicInt(&sRun.done, 0);
    SDL_SetAtomicInt(&sRun.busy, 1);
    thread = SDL_CreateThread(worker, "ge-update", NULL);
    if (thread == NULL) {
        SDL_SetAtomicInt(&sRun.busy, 0);
        portUpdateAppNote("cannot start the update thread: %s", SDL_GetError());
        return;
    }
    SDL_DetachThread(thread);
    portUpdateAppNote("%s %s",
                      kind == PORT_UPDATE_UI_CHECK ? "checking for a newer build" : "looking for a build to install",
                      atLaunch ? "at launch" : "from the menu");
}

static const char *const kResultNames[PORT_UPDATE_RESULTS] = {
    "not eligible", "not due", "up to date", "failed", "installed", "available", "cancelled", "blocked",
};

/* The app the last move placed, or found. It is started in the front end only,
 * and with no run in progress; a mission is not cut short for it. It is no
 * pending build: this copy's next start is still this build, so until then the
 * page goes on saying that the newer one is out. */
static void startMoved(void)
{
    const struct PortUpdateMove *move = portUpdateAppMove();

    if (move == NULL) {
        return;
    }
    if (!inFrontEnd()) {
        sStartMoved = 1;
        portUpdateAppNote("%s starts after the mission", move->placed);
        return;
    }
    sStartMoved = 0;
    if (portUpdateMoveStillPlaced(move)) {
        portUpdateAppStart(move->placed);
    } else {  /* a mission may have been played since the move */
        portUpdateAppNote("%s is no longer the app placed there; not started", move->placed);
    }
    /* It was not started: this copy goes on, and the page offers the move again. */
}

static void collect(void)
{
    const int result = sRun.result, move = sRun.kind == PORT_UPDATE_UI_MOVE;
    const int held = sRun.launch && sRun.kind == PORT_UPDATE_UI_CHECK;

    portUpdateAppNote("%s (%s)", result >= 0 && result < PORT_UPDATE_RESULTS ? kResultNames[result] : "?",
                      sRun.msg);
    readState();
    sRun.launch = 0;
#ifdef __APPLE__
    gate(PORT_UPDATE_GATE_COLLECT);
#endif
    SDL_SetAtomicInt(&sRun.done, 0);
    SDL_SetAtomicInt(&sRun.busy, 0);
    portUpdateOfferFindDest();  /* a refused swap has just made this a copy that cannot replace itself */
    sMoveDropped = portUpdateOfferDropped(move, sRun.atLaunch, result);
    if (move) {
        if (result == PORT_UPDATE_INSTALLED) {
            startMoved();
        }
        return;
    }
    if (result != PORT_UPDATE_INSTALLED) {
        portUpdateOfferCollected(sRun.atLaunch, held, result);
        return;
    }
    if (inFrontEnd()) {
        portUpdateAppRestart();
    }
    /* In a mission the new files wait for the next start; the swap's
     * journal counts that start as the new build's. */
    sPendingBuild = sState.newest;
    portUpdateAppNote("build %ld is installed; it starts next time", sPendingBuild);
}

#ifdef __APPLE__
void portUpdateLeaveStage(int next)
{
    const Uint64 from = SDL_GetTicks(); /* SDL3: milliseconds as 64 bits */

    if (next == LEVELID_TITLE || gate(PORT_UPDATE_GATE_LEAVE) != PORT_UPDATE_GATE_SWAPPING) {
        return;
    }
    portUpdateTestHold("GE_UPDATE_TEST_LEAVE_MS");
    while (!SDL_GetAtomicInt(&sRun.done)) {
        if (SDL_GetTicks() - from >= SWAP_WAIT_MS) {
            portUpdateAppNote("the swap did not finish in time");
            return;
        }
        SDL_Delay(1);
    }
    collect();  /* still the title here, so an install restarts the game */
}
#endif

void portUpdateFrame(void)
{
    sFrames++;
#ifdef __APPLE__
    if (inFrontEnd()) {
        gate(PORT_UPDATE_GATE_TITLE_FRAME);
    }
#endif
    if (!sStarted) {
        int force, launch;
        const struct PortUpdateEnv *env;

        sStarted = 1;
        /* the files the screens read, at boot rather than when a menu
         * first shows them: the state, package.txt and the folder probe */
        readState();
        canInstall();
        portUpdateOfferFindDest();
        launch = portUpdateAppLaunch(&force);
        env = portUpdateAppEnv();
        if (launch != PORT_UPDATE_LAUNCH_NONE && env != NULL &&
            (force || portUpdateCheckDue(env->now, sState.last_check))) {
#ifdef __APPLE__
            const int install = launch == PORT_UPDATE_LAUNCH_INSTALL && launchInstalls(force);

            start(install ? PORT_UPDATE_UI_INSTALL : PORT_UPDATE_UI_CHECK, force,
                  install || portUpdateOfferHoldsLaunch(launch), 1);
#else
            start(launch == PORT_UPDATE_LAUNCH_INSTALL ? PORT_UPDATE_UI_INSTALL : PORT_UPDATE_UI_CHECK,
                  force, launch == PORT_UPDATE_LAUNCH_INSTALL, 1);
#endif
        }
    }
    if (sRun.launch && sHeldAt == 0 && sFrames > LAUNCH_HOLD_FRAMES) {
        sRun.launch = 0;  /* never held: it finishes in the background */
    }
    if (busy() && SDL_GetAtomicInt(&sRun.done)) {
        collect();
    }
    if (sStartMoved && inFrontEnd() && !busy()) {
        startMoved();
    }
    portUpdateNoticeFrame();
#ifdef GE_UPDATE_TEST
    portUpdateOfferTestFrame();
    portUpdateUiTestPage();
#endif
}

/* ---- the legal screen and the file select -------------------------------- */

int portUpdateLegalHold(int pressed)
{
    if (!sRun.launch || !busy()) {
        return 0;
    }
    sHeldAt = sFrames;
    if (pressed && SDL_GetAtomicInt(&sRun.phase) != PORT_UPDATE_PHASE_INSTALLING && !SDL_GetAtomicInt(&sRun.done)) {
        SDL_SetAtomicInt(&sRun.cancel, 1);
        sRun.launch = 0;
        portUpdateAppNote("the player skipped the launch's update");
    }
    return 1;
}

const char *portUpdateIndicatorLine(int i)
{
    static char line[96];
    const int phase = SDL_GetAtomicInt(&sRun.phase);
    const long build = SDL_GetAtomicInt(&sRun.build);

    if (!sRun.launch || !busy() || phase < 0) {
        return NULL;
    }
    if (i == 0) {
        if (phase == PORT_UPDATE_PHASE_CHECKING) {
            return "Checking for updates...\n";
        }
        if (phase == PORT_UPDATE_PHASE_DOWNLOADING) {
            char mb[32];
            portUpdateUiMegabytes(mb, sizeof(mb), SDL_GetAtomicInt(&sRun.kbytes));
            snprintf(line, sizeof(line), "Downloading build %ld - %s\n", build, mb);
            return line;
        }
        snprintf(line, sizeof(line), "Installing build %ld - restarting\n", build);
        return line;
    }
    if (i == 1 && phase != PORT_UPDATE_PHASE_INSTALLING) {
        return portInputP1PromptDevice() > 0 ? "Press any button to skip\n" : "Press Esc or click to skip\n";
    }
    return NULL;
}

const char *portUpdateNotifyLine(void)
{
    static char line[64];
    const long build = available();

    if (sMode == PORT_UPDATE_OFF || build == 0 || busy()) {
        return NULL;
    }
    snprintf(line, sizeof(line), "Build %ld is out - System > Updates\n", build);
    return line;
}

/* ---- the run, as the page sees it (port_update_run.h) ---------------------- */

int portUpdateUiBusy(void)
{
    return busy();
}

int portUpdateUiPhase(void)
{
    return SDL_GetAtomicInt(&sRun.phase);
}

long portUpdateUiBuild(void)
{
    return SDL_GetAtomicInt(&sRun.build);
}

long portUpdateUiKbytes(void)
{
    return SDL_GetAtomicInt(&sRun.kbytes);
}

long portUpdateUiAvailable(void)
{
    return available();
}

long portUpdateUiPending(void)
{
    return sPendingBuild;
}

int portUpdateUiEligible(void)
{
    return eligible();
}

int portUpdateUiCanInstall(void)
{
    return canInstall();
}

int portUpdateUiInFrontEnd(void)
{
    return inFrontEnd();
}

int portUpdateUiMode(void)
{
    return sMode;
}

const struct PortUpdateState *portUpdateUiState(void)
{
    return &sState;
}

void portUpdateUiStart(int run)
{
    start(run, 1, 0, 0);
}

void portUpdateUiCancel(void)
{
    SDL_SetAtomicInt(&sRun.cancel, 1);
}

int portUpdateUiMoveDropped(void)
{
    return sMoveDropped;
}

int portUpdateUiRule(void)
{
#ifdef __APPLE__
    return replaceRule();
#else
    return PORT_UPDATE_REPLACE_OK;
#endif
}

void portUpdateUiStartHeld(int run)
{
    start(run, 1, 1, 1);
}
