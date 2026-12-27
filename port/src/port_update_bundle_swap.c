/* The in-game updater's swap of the Mac's whole app, its undo and its rollback
 * (port_update_bundle.h, FORK-095 UPD-006); port_update_bundle_recover.c decides
 * at a start whether to undo, roll back or confirm. The journal's lines are in
 * port_update_bundle_plan.h: P is the install's path, S the staged app and K
 * where the old app is kept.
 *
 * Undoing does not count the lines. A rename keeps a folder's inode number, so
 * the numbers say which app is at P, K and S whichever move was the last, and
 * they do so again when an undo is itself cut short. An app at P that is neither
 * the old nor the new one is the player's and stays.
 *
 * With no app at P before (old_id=0, UPD-007) there is one move, S to P, and an
 * undo or a rollback only ever takes the new app away again. Nothing in it
 * compares a number with old_id, since 0 is also the number of nothing.
 *
 * A rollback is an undo of a finished install, and is journalled before its
 * first move: between its two renames there is no app at P to start, so any
 * other copy must be able to tell that it is to be completed.
 *
 * Nothing is deleted at P or beside it. What has to go is first renamed to
 * Data/Updates/discard-N, a name nothing else ever uses, so that a line of
 * cleanup.txt can never come to name a later install's files. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"

int portUpdateBundleNoExchange, portUpdateBundleDieAfter, portUpdateBundleFailWith;
void (*portUpdateBundleAtStep)(int step);

#ifdef _WIN32

int portUpdateBundleReady(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, long build,
                          char *msg, size_t msgsize)
{
    (void) env;
    (void) paths;
    (void) build;
    snprintf(msg, msgsize, "Windows has no app bundles");
    return 0;
}

int portUpdatePlaceBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const char *app, const char *staged, const char *tagdir, const char *tag,
                          long build, int *refused, char *msg, size_t msgsize)
{
    (void) env;
    (void) paths;
    (void) app;
    (void) staged;
    (void) tagdir;
    (void) tag;
    (void) build;
    *refused = 0;
    snprintf(msg, msgsize, "Windows has no app bundles");
    return 0;
}

int portUpdateSwapBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                         const char *staged, const char *tagdir, const char *tag, long build,
                         char *msg, size_t msgsize)
{
    (void) env;
    (void) paths;
    (void) staged;
    (void) tagdir;
    (void) tag;
    (void) build;
    snprintf(msg, msgsize, "Windows has no app bundles");
    return 0;
}

#else

/* ---- moving and discarding ------------------------------------------------ */

int portUpdateDiesAfter(int step)
{
    if (portUpdateBundleAtStep != NULL) {
        portUpdateBundleAtStep(step);
    }
    return portUpdateBundleDieAfter == step;
}

static int moveApp(const char *from, const char *to)
{
    if (portUpdateBundleFailWith != 0) {
        errno = portUpdateBundleFailWith;
        return 0;
    }
    return portUpdateRename(from, to);
}

/* Exchanges the folders A and B in one step; 0 with errno where the system
 * cannot. */
static int exchangeApps(const char *a, const char *b)
{
#ifdef __APPLE__
    if (portUpdateBundleFailWith == 0 && !portUpdateBundleNoExchange) {
        return renamex_np(a, b, RENAME_SWAP) == 0;
    }
#endif
    (void) a;
    (void) b;
    errno = portUpdateBundleFailWith != 0 ? portUpdateBundleFailWith : ENOTSUP;
    return 0;
}

int portUpdateDiscard(const struct PortUpdatePaths *paths, const char *path)
{
    char trash[PORT_UPDATE_PATH + 32];
    int number = 0;

    if (portUpdateIdOf(path) == 0) {
        return 1;
    }
    if (!portUpdateStartsWith(path, paths->dir)) {
        return 0;
    }
    do {
        snprintf(trash, sizeof(trash), "%sdiscard-%d", paths->dir, ++number);
    } while (portUpdateIdOf(trash) != 0);
    if (!portUpdateRename(path, trash)) {
        return portUpdateRemoveTree(paths->dir, path);
    }
    if (!portUpdateRemoveTree(paths->dir, trash)) {
        FILE *f = fopen(paths->cleanup, "ab");

        if (f != NULL) {
            fprintf(f, "%s\n", trash);
            fclose(f);
        }
    }
    return 1;
}

/* ---- undoing --------------------------------------------------------------- */

int portUpdatePlacedHere(const struct PortUpdateEnv *env, const struct PortUpdatePlan *plan)
{
    return env->bundle != NULL && strcmp(env->bundle, plan->app) == 0;
}

/* 1 when nothing is at PATH; 0 when something is, or errno says why that cannot
 * be told. */
static int nothingAt(const char *path)
{
    return portUpdateIdOf(path) == 0 && (errno == ENOENT || errno == ENOTDIR);
}

/* The undo of an install that found nothing at P: the new app goes back to S. */
static int takeNewAway(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan)
{
    const unsigned long long there = portUpdateIdOf(plan->app);

    if (there == 0) {
        return nothingAt(plan->app) ? UNDO_WAS_OLD : UNDO_FAILED;
    }
    if (there != plan->newId) {
        return UNDO_NONE;
    }
    if (!portUpdateDiscard(paths, plan->staged) || !portUpdateMakeParents(plan->staged) ||
        !moveApp(plan->app, plan->staged) || portUpdateDiesAfter(PORT_UPDATE_STEP_UNDO_NEW_ASIDE)) {
        return UNDO_FAILED;
    }
    return UNDO_MOVED;
}

/* Puts the old app back at P. Each move leaves a state this function knows. */
static int putOldBack(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan)
{
    const unsigned long long there = portUpdateIdOf(plan->app), kept = portUpdateIdOf(plan->previous);
    const int inStaged = portUpdateIdOf(plan->staged) == plan->oldId;

    if (there == plan->oldId) {
        return UNDO_WAS_OLD;
    }
    if (there != 0 && there != plan->newId) {
        return UNDO_NONE;
    }
    /* With nothing at P, the app at K is the old one whatever its number: a
     * player's disk restored from a backup has numbered it anew. */
    if (!inStaged && kept != plan->oldId && (there != 0 || kept == 0)) {
        /* No old app is left. With nothing at P either, the new one goes there:
         * the release's folder is about to be removed with it. */
        if (there != 0 || portUpdateIdOf(plan->staged) != plan->newId) {
            return UNDO_NONE;  /* only the app whose signature was checked goes there */
        }
        return moveApp(plan->staged, plan->app) ? UNDO_NONE : UNDO_FAILED;
    }
    if (there != 0 && exchangeApps(inStaged ? plan->staged : plan->previous, plan->app)) {
        return portUpdateDiesAfter(PORT_UPDATE_STEP_UNDO_EXCHANGED) ? UNDO_FAILED : UNDO_MOVED;
    }
    if (inStaged && (!moveApp(plan->staged, plan->previous) || portUpdateDiesAfter(PORT_UPDATE_STEP_UNDO_GATHERED))) {
        return UNDO_FAILED;
    }
    if (there != 0 && (!portUpdateDiscard(paths, plan->staged) || !portUpdateMakeParents(plan->staged) ||
                       !moveApp(plan->app, plan->staged) || portUpdateDiesAfter(PORT_UPDATE_STEP_UNDO_NEW_ASIDE))) {
        return UNDO_FAILED;
    }
    if (!moveApp(plan->previous, plan->app)) {
        const int error = errno;

        if (there != 0) {
            moveApp(plan->staged, plan->app);  /* the new app is better than none */
        }
        errno = error;
        return UNDO_FAILED;
    }
    return portUpdateDiesAfter(PORT_UPDATE_STEP_UNDO_OLD_BACK) ? UNDO_FAILED : UNDO_MOVED;
}

/* P as it was before the install, whichever kind that was. */
static int undoMoves(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan)
{
    return plan->oldId == 0 ? takeNewAway(paths, plan) : putOldBack(paths, plan);
}

int portUpdateUndoUnfinished(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, char *msg,
                             size_t msgsize)
{
    int undo = UNDO_WAS_OLD;

    if (plan->whole) {
        undo = undoMoves(paths, plan);
        if (undo == UNDO_FAILED) {
            snprintf(msg, msgsize, "cannot undo an interrupted install of build %ld: %s", plan->build,
                     strerror(errno));
            return UNDO_FAILED;
        }
    }
    if (plan->tagged) {
        portUpdateDiscard(paths, plan->dir);
    }
    if (portUpdateDiesAfter(PORT_UPDATE_STEP_UNDO_SWEPT)) {
        return UNDO_FAILED;
    }
    if (!portUpdatePlanEnd(paths)) {
        snprintf(msg, msgsize, "cannot remove %s", paths->journal);
        return undo;
    }
    snprintf(msg, msgsize, undo == UNDO_NONE ?
             "dropped an interrupted install of build %ld: another app is in its place, or the old one is gone" :
             "undid an interrupted install of build %ld", plan->build);
    return undo;
}

int portUpdateFinishRollBack(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, char *msg,
                             size_t msgsize)
{
    struct PortUpdateState state;
    char folder[PORT_UPDATE_PATH];
    const int undo = undoMoves(paths, plan);

    if (undo == UNDO_FAILED) {
        snprintf(msg, msgsize, "cannot roll back build %ld: %s", plan->build, strerror(errno));
        /* Refused before anything moved: the install stands as it did, and its
         * app may still reach the legal screen and confirm it. */
        if (portUpdateIdOf(plan->app) == plan->newId &&
            (plan->oldId == 0 || portUpdateIdOf(plan->previous) == plan->oldId)) {
            if (portUpdateJoin(folder, sizeof(folder), plan->dir, "/staged")) {
                portUpdateRemoveDir(folder);  /* empty, made for the new app */
            }
            portUpdatePlanAdd(paths, "installed", "");
        }
        return UNDO_FAILED;
    }
    if (undo == UNDO_NONE) {
        snprintf(msg, msgsize, "build %ld is not rolled back: another app is in its place, or the old one is gone",
                 plan->build);
    } else {
        portUpdateStateRead(paths->state, &state);
        state.bad_build = plan->build;
        if (strcmp(state.moved_to, plan->app) == 0) {  /* the move that placed it is undone with it */
            state.moved_to[0] = state.moved_from[0] = '\0';
        }
        snprintf(state.result, sizeof(state.result), "rolled back build %ld", plan->build);
        if (!portUpdateStateWrite(paths->state, &state)) {
            snprintf(msg, msgsize, "cannot record the rollback of build %ld in %s", plan->build, paths->state);
            return undo;  /* the journal stays, so that the next start records it */
        }
        if (portUpdateDiesAfter(PORT_UPDATE_STEP_ROLLBACK_RECORDED)) {
            return UNDO_FAILED;
        }
        snprintf(msg, msgsize, "rolled back build %ld: it never reached the legal screen", plan->build);
    }
    portUpdateDiscard(paths, plan->dir);
    if (portUpdateDiesAfter(PORT_UPDATE_STEP_UNDO_SWEPT)) {
        return UNDO_FAILED;
    }
    if (!portUpdatePlanEnd(paths)) {
        snprintf(msg, msgsize, "cannot remove %s", paths->journal);
    }
    return undo;
}

/* ---- swapping --------------------------------------------------------------- */

enum Moves { MOVES_DONE, MOVES_REFUSED /* errno says why */, MOVES_NO_JOURNAL, MOVES_DIED };

/* Writes the journal's line WORD PATH; MOVES_DONE when the move may be made. */
static int tell(const char *word, const char *path, int step)
{
    return !portUpdateJournalLine(word, path) ? MOVES_NO_JOURNAL : portUpdateDiesAfter(step) ? MOVES_DIED : MOVES_DONE;
}

/* One rename, told first. */
static int tellAndMove(const char *word, const char *from, const char *to, int toldStep, int movedStep)
{
    const int told = tell(word, from, toldStep);

    if (told != MOVES_DONE) {
        return told;
    }
    return !moveApp(from, to) ? MOVES_REFUSED : portUpdateDiesAfter(movedStep) ? MOVES_DIED : MOVES_DONE;
}

/* Puts S at P and the old app, if there is one, at K: by an exchange, during
 * which there is always an app at P, or by two renames where the system refuses
 * that. */
static int makeMoves(const struct PortUpdatePlan *plan)
{
    int moves;

    if (plan->oldId == 0) {
        return tellAndMove("move-new", plan->staged, plan->app, PORT_UPDATE_STEP_MOVE_NEW_TOLD,
                           PORT_UPDATE_STEP_NEW_MOVED);
    }
    moves = tell("exchange", plan->app, PORT_UPDATE_STEP_EXCHANGE_TOLD);
    if (moves != MOVES_DONE) {
        return moves;
    }
    if (exchangeApps(plan->staged, plan->app)) {
        return portUpdateDiesAfter(PORT_UPDATE_STEP_EXCHANGED) ? MOVES_DIED :
               tellAndMove("keep", plan->staged, plan->previous, PORT_UPDATE_STEP_KEEP_TOLD, PORT_UPDATE_STEP_KEPT);
    }
    if (errno == EXDEV) {
        return MOVES_REFUSED;
    }
    moves = tellAndMove("move-old", plan->app, plan->previous, PORT_UPDATE_STEP_MOVE_OLD_TOLD,
                        PORT_UPDATE_STEP_OLD_MOVED);
    if (moves != MOVES_DONE) {
        return moves;
    }
    return tellAndMove("move-new", plan->staged, plan->app, PORT_UPDATE_STEP_MOVE_NEW_TOLD,
                       PORT_UPDATE_STEP_NEW_MOVED);
}

/* Records that the system would not let the app at PATH, inode number ID, be
 * replaced. */
static void markNoSwap(const struct PortUpdatePaths *paths, const char *path, unsigned long long id)
{
    struct PortUpdateState state;

    portUpdateStateRead(paths->state, &state);
    snprintf(state.no_swap, sizeof(state.no_swap), "%s", path);
    state.no_swap_id = id;
    portUpdateStateWrite(paths->state, &state);
}

/* The app at PATH was swapped in place: its mark is gone, and so is what a move
 * recorded. */
static void forgetRefusalAndMove(const struct PortUpdatePaths *paths, const char *path)
{
    struct PortUpdateState state;

    portUpdateStateRead(paths->state, &state);
    if (strcmp(state.no_swap, path) == 0) {
        state.no_swap[0] = '\0';
        state.no_swap_id = 0;
    }
    state.moved_to[0] = state.moved_from[0] = '\0';
    portUpdateStateWrite(paths->state, &state);
}

enum Placing {
    PLACE_DONE,
    PLACE_FAILED,          /* the release's folder is gone */
    PLACE_REFUSED,         /* by the system; P, S and the release's folder are as they were, with no journal */
    PLACE_REFUSED_UNTIDY   /* by the system, and that could not be had: the journal may be left for the next start */
};

/* The swap stopped: puts everything back and says why. An enum Placing. */
static int failMoves(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, int moves, int error,
                     char *msg, size_t msgsize)
{
    const int refused = moves == MOVES_REFUSED && error != EXDEV;
    char undone[256];

    portUpdateJournalClose();
    if (refused) {
        snprintf(msg, msgsize, "the system refused the swap: %s", strerror(error));
        /* An app that appeared at P keeps the old one at K, where another place
         * would delete it: the journal stays, as after an undo that failed. */
        if (undoMoves(paths, plan) == UNDO_FAILED || portUpdateIdOf(plan->previous) != 0) {
            return PLACE_REFUSED_UNTIDY;
        }
        /* The staged app is as good as before, for another path. */
        if (portUpdateIdOf(plan->staged) == plan->newId && portUpdatePlanEnd(paths)) {
            return PLACE_REFUSED;
        }
    }
    /* Should the undo fail as well, the journal stays for the next start. */
    portUpdateUndoUnfinished(paths, plan, undone, sizeof(undone));
    if (moves == MOVES_NO_JOURNAL) {
        snprintf(msg, msgsize, "cannot write the journal: %s", paths->journal);
    } else if (error == EXDEV) {
        snprintf(msg, msgsize, "the app is on another disk than its data");
    }
    return refused ? PLACE_REFUSED_UNTIDY : PLACE_FAILED;
}

/* Removes the folders other releases' runs left, and what earlier deletes could
 * not finish. The journal, just written, names TAG's folder alone. */
static void sweepOthers(const struct PortUpdatePaths *paths, const char *tag)
{
    DIR *dir = opendir(paths->dir);
    struct dirent *entry;

    while (dir != NULL && (entry = readdir(dir)) != NULL) {
        char path[PORT_UPDATE_PATH];
        const int other = portUpdateTagValid(entry->d_name) && strcmp(entry->d_name, tag) != 0;

        if (!portUpdateJoin(path, sizeof(path), paths->dir, entry->d_name)) {
            continue;
        }
        if (other) {
            portUpdateDiscard(paths, path);
        } else if (portUpdateStartsWith(entry->d_name, "discard-")) {
            portUpdateRemoveTree(paths->dir, path);
        }
    }
    if (dir != NULL) {
        closedir(dir);
    }
}

/* portUpdatePlaceBundle; an enum Placing. */
static int placeApp(const struct PortUpdatePaths *paths, const char *app, const char *staged, const char *tagdir,
                    const char *tag, long build, char *msg, size_t msgsize)
{
    struct PortUpdatePlan plan;
    const char *name = strrchr(staged, '/');
    char stagedDir[PORT_UPDATE_PATH];
    int moves;

    memset(&plan, 0, sizeof(plan));
    plan.build = build;
    plan.tagged = plan.whole = 1;
    if (name == NULL || !portUpdatePlanPlace(&plan, paths, tag, name + 1) || strcmp(plan.staged, staged) != 0 ||
        !portUpdateJoin(plan.app, sizeof(plan.app), app, "") ||
        !portUpdateJoin(stagedDir, sizeof(stagedDir), tagdir, "staged") ||
        ((plan.oldId = portUpdateIdOf(plan.app)) == 0 && !nothingAt(plan.app)) ||
        (plan.newId = portUpdateIdOf(plan.staged)) == 0) {
        snprintf(msg, msgsize, "cannot replace %s", app);
        portUpdateRemoveTree(paths->dir, tagdir);
        return PLACE_FAILED;
    }
    if (!portUpdateDiscard(paths, plan.previous)) {
        snprintf(msg, msgsize, "cannot clear %s", plan.previous);
        portUpdateRemoveTree(paths->dir, stagedDir);
        return PLACE_FAILED;
    }
    moves = !portUpdatePlanWrite(paths, &plan, tag) ? MOVES_NO_JOURNAL :
            portUpdateDiesAfter(PORT_UPDATE_STEP_PLANNED) ? MOVES_DIED : makeMoves(&plan);
    if (moves == MOVES_DIED) {
        portUpdateJournalClose();  /* as the process's end would */
        snprintf(msg, msgsize, "died after step %d", portUpdateBundleDieAfter);
        return PLACE_FAILED;
    }
    if (moves != MOVES_DONE) {
        return failMoves(paths, &plan, moves, errno, msg, msgsize);
    }
    portUpdateRemoveDir(stagedDir);
    if (!portUpdateJournalLine("installed", "")) {
        return failMoves(paths, &plan, MOVES_NO_JOURNAL, 0, msg, msgsize);
    }
    portUpdateJournalClose();  /* the line is written, so nothing may be undone from here */
    sweepOthers(paths, tag);
    snprintf(msg, msgsize, "installed: %s", tag);
    return PLACE_DONE;
}

int portUpdatePlaceBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const char *app, const char *staged, const char *tagdir, const char *tag,
                          long build, int *refused, char *msg, size_t msgsize)
{
    const int placing = placeApp(paths, app, staged, tagdir, tag, build, msg, msgsize);

    (void) env;  /* the running app has no part in this */
    *refused = placing == PLACE_REFUSED;
    return placing == PLACE_DONE;
}

int portUpdateSwapBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                         const char *staged, const char *tagdir, const char *tag, long build,
                         char *msg, size_t msgsize)
{
    const unsigned long long id = portUpdateIdOf(env->bundle);
    char folder[PORT_UPDATE_PATH];
    int placing;

    if (id == 0) {  /* a swap in place needs an app there; a place does not */
        snprintf(msg, msgsize, "cannot replace %s", env->bundle);
        portUpdateRemoveTree(paths->dir, tagdir);
        return 0;
    }
    placing = placeApp(paths, env->bundle, staged, tagdir, tag, build, msg, msgsize);
    if (placing == PLACE_DONE) {
        forgetRefusalAndMove(paths, env->bundle);
        return 1;
    }
    if (placing == PLACE_REFUSED && portUpdateJoin(folder, sizeof(folder), paths->dir, tag)) {
        portUpdateDiscard(paths, folder);  /* there is no other path to try */
    }
    if (placing == PLACE_REFUSED || placing == PLACE_REFUSED_UNTIDY) {
        markNoSwap(paths, env->bundle, id);  /* the app that was there, wherever the undo left it */
    }
    return 0;
}

int portUpdateBundleReady(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, long build,
                          char *msg, size_t msgsize)
{
    struct PortUpdatePlan plan;
    unsigned long long there;

    if (!portUpdatePlanRead(paths, &plan)) {
        return 1;
    }
    if (!plan.installed) {
        /* Its process is dead, since the lock is held here. This copy's own is
         * left for its next start: undoing it now would delete the app this
         * process runs from. */
        if (portUpdatePlacedHere(env, &plan)) {
            snprintf(msg, msgsize, plan.rollingBack ? "the rollback of build %ld is completed at the next start" :
                     "an interrupted install of build %ld is undone at the next start", plan.build);
            return 0;
        }
        if (plan.rollingBack) {
            portUpdateFinishRollBack(paths, &plan, msg, msgsize);
        } else {
            portUpdateUndoUnfinished(paths, &plan, msg, msgsize);
        }
        return !portUpdateExists(paths->journal);
    }
    /* The journal has room for one install. Another copy's waits for that copy
     * to confirm it, or it could no longer be rolled back; it is void when its
     * app is gone, or the old one that it kept, if there was one. This copy's
     * own gives way to a newer build. Either stays until the swap writes its
     * own over it. An app that cannot be looked at is not gone. */
    there = portUpdateIdOf(plan.app);
    if ((there == plan.newId || (there == 0 && !nothingAt(plan.app))) &&
        (plan.oldId == 0 || portUpdateIdOf(plan.previous) != 0) &&
        (!portUpdatePlacedHere(env, &plan) || plan.build == build)) {
        snprintf(msg, msgsize, "build %ld is not confirmed yet: %s", plan.build, plan.app);
        return portUpdatePlacedHere(env, &plan) ? 0 : PORT_UPDATE_BUNDLE_BLOCKED;
    }
    return 1;
}

#endif
