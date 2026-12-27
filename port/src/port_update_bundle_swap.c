/* The in-game updater's swap of the Mac's whole app, its undo, recovery,
 * rollback and confirmation (port_update_bundle.h, FORK-095 UPD-006). The
 * journal's lines are in port_update_bundle_plan.h: P is the install's path, S
 * the staged app and K where the old app is kept.
 *
 * Undoing does not count the lines. A rename keeps a folder's inode number, so
 * the numbers say which app is at P, K and S whichever move was the last, and
 * they do so again when an undo is itself cut short. An app at P that is neither
 * the old nor the new one is the player's and stays.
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

int portUpdateBundleJournal(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths)
{
    (void) env;
    (void) paths;
    return 0;
}

int portUpdateBundleRecover(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, char *msg,
                            size_t msgsize)
{
    (void) env;
    (void) paths;
    (void) msg;
    (void) msgsize;
    return 0;
}

long portUpdateBundleConfirm(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths)
{
    (void) env;
    (void) paths;
    return 0;
}

#else

/* ---- moving and discarding ------------------------------------------------ */

/* 1 when a test wants the process dead after STEP. */
static int diesAfter(int step)
{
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

/* Takes the file or folder at PATH, below Data/Updates/, out of the way and
 * deletes it, now or at a later start. 1 when nothing is at PATH. */
static int discardTree(const struct PortUpdatePaths *paths, const char *path)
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

static int placedHere(const struct PortUpdateEnv *env, const struct PortUpdatePlan *plan)
{
    return env->bundle != NULL && strcmp(env->bundle, plan->app) == 0;
}

enum Undo {
    UNDO_FAILED,   /* errno says why; nothing is lost and it can be tried again */
    UNDO_NONE,     /* P holds the player's own app, or the old one is gone: no old app at P */
    UNDO_WAS_OLD,  /* the old app was at P already */
    UNDO_MOVED     /* it is there again */
};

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
        return diesAfter(PORT_UPDATE_STEP_UNDO_EXCHANGED) ? UNDO_FAILED : UNDO_MOVED;
    }
    if (inStaged && (!moveApp(plan->staged, plan->previous) || diesAfter(PORT_UPDATE_STEP_UNDO_GATHERED))) {
        return UNDO_FAILED;
    }
    if (there != 0 && (!discardTree(paths, plan->staged) || !portUpdateMakeParents(plan->staged) ||
                       !moveApp(plan->app, plan->staged) || diesAfter(PORT_UPDATE_STEP_UNDO_NEW_ASIDE))) {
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
    return diesAfter(PORT_UPDATE_STEP_UNDO_OLD_BACK) ? UNDO_FAILED : UNDO_MOVED;
}

/* Undoes an unfinished install, with the lock held, and says so. The journal is
 * gone afterwards unless this has to be tried again. */
static int undoUnfinished(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, char *msg,
                          size_t msgsize)
{
    int undo = UNDO_WAS_OLD;

    if (plan->whole) {
        undo = putOldBack(paths, plan);
        if (undo == UNDO_FAILED) {
            snprintf(msg, msgsize, "cannot undo an interrupted install of build %ld: %s", plan->build,
                     strerror(errno));
            return UNDO_FAILED;
        }
    }
    if (plan->tagged) {
        discardTree(paths, plan->dir);
    }
    if (diesAfter(PORT_UPDATE_STEP_UNDO_SWEPT)) {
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

/* Completes a journalled rollback, whoever began it, with the lock held, and says
 * so. The journal is as undoUnfinished leaves it. */
static int finishRollBack(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, char *msg,
                          size_t msgsize)
{
    struct PortUpdateState state;
    char folder[PORT_UPDATE_PATH];
    const int undo = putOldBack(paths, plan);

    if (undo == UNDO_FAILED) {
        snprintf(msg, msgsize, "cannot roll back build %ld: %s", plan->build, strerror(errno));
        /* Refused before anything moved: the install stands as it did, and its
         * app may still reach the legal screen and confirm it. */
        if (portUpdateIdOf(plan->app) == plan->newId && portUpdateIdOf(plan->previous) == plan->oldId) {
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
        snprintf(state.result, sizeof(state.result), "rolled back build %ld", plan->build);
        if (!portUpdateStateWrite(paths->state, &state)) {
            snprintf(msg, msgsize, "cannot record the rollback of build %ld in %s", plan->build, paths->state);
            return undo;  /* the journal stays, so that the next start records it */
        }
        if (diesAfter(PORT_UPDATE_STEP_ROLLBACK_RECORDED)) {
            return UNDO_FAILED;
        }
        snprintf(msg, msgsize, "rolled back build %ld: it never reached the legal screen", plan->build);
    }
    discardTree(paths, plan->dir);
    if (diesAfter(PORT_UPDATE_STEP_UNDO_SWEPT)) {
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
    return !portUpdateJournalLine(word, path) ? MOVES_NO_JOURNAL : diesAfter(step) ? MOVES_DIED : MOVES_DONE;
}

/* One rename, told first. */
static int tellAndMove(const char *word, const char *from, const char *to, int toldStep, int movedStep)
{
    const int told = tell(word, from, toldStep);

    if (told != MOVES_DONE) {
        return told;
    }
    return !moveApp(from, to) ? MOVES_REFUSED : diesAfter(movedStep) ? MOVES_DIED : MOVES_DONE;
}

/* Puts S at P and the old app at K: by an exchange, during which there is
 * always an app at P, or by two renames where the system refuses that. */
static int makeMoves(const struct PortUpdatePlan *plan)
{
    int moves = tell("exchange", plan->app, PORT_UPDATE_STEP_EXCHANGE_TOLD);

    if (moves != MOVES_DONE) {
        return moves;
    }
    if (exchangeApps(plan->staged, plan->app)) {
        return diesAfter(PORT_UPDATE_STEP_EXCHANGED) ? MOVES_DIED :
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

/* The swap stopped: puts everything back and says why. */
static int failMoves(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, int moves, int error,
                     char *msg, size_t msgsize)
{
    char undone[256];

    portUpdateJournalClose();
    /* Should the undo fail as well, the journal stays for the next start. */
    undoUnfinished(paths, plan, undone, sizeof(undone));
    if (moves == MOVES_NO_JOURNAL) {
        snprintf(msg, msgsize, "cannot write the journal: %s", paths->journal);
    } else if (error == EXDEV) {
        snprintf(msg, msgsize, "the app is on another disk than its data");
    } else {
        snprintf(msg, msgsize, "the system refused the swap: %s", strerror(error));
        markNoSwap(paths, plan->app, plan->oldId);  /* the app that is still there */
    }
    return 0;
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
            discardTree(paths, path);
        } else if (portUpdateStartsWith(entry->d_name, "discard-")) {
            portUpdateRemoveTree(paths->dir, path);
        }
    }
    if (dir != NULL) {
        closedir(dir);
    }
}

int portUpdateSwapBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                         const char *staged, const char *tagdir, const char *tag, long build,
                         char *msg, size_t msgsize)
{
    struct PortUpdatePlan plan;
    const char *name = strrchr(staged, '/');
    char stagedDir[PORT_UPDATE_PATH];
    int moves;

    memset(&plan, 0, sizeof(plan));
    plan.build = build;
    plan.tagged = plan.whole = 1;
    if (name == NULL || !portUpdatePlanPlace(&plan, paths, tag, name + 1) || strcmp(plan.staged, staged) != 0 ||
        !portUpdateJoin(plan.app, sizeof(plan.app), env->bundle, "") ||
        !portUpdateJoin(stagedDir, sizeof(stagedDir), tagdir, "staged") ||
        (plan.oldId = portUpdateIdOf(plan.app)) == 0 || (plan.newId = portUpdateIdOf(plan.staged)) == 0) {
        snprintf(msg, msgsize, "cannot replace %s", env->bundle);
        portUpdateRemoveTree(paths->dir, tagdir);
        return 0;
    }
    if (!discardTree(paths, plan.previous)) {
        snprintf(msg, msgsize, "cannot clear %s", plan.previous);
        portUpdateRemoveTree(paths->dir, stagedDir);
        return 0;
    }
    moves = !portUpdatePlanWrite(paths, &plan, tag) ? MOVES_NO_JOURNAL :
            diesAfter(PORT_UPDATE_STEP_PLANNED) ? MOVES_DIED : makeMoves(&plan);
    if (moves == MOVES_DIED) {
        portUpdateJournalClose();  /* as the process's end would */
        snprintf(msg, msgsize, "died after step %d", portUpdateBundleDieAfter);
        return 0;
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
    forgetRefusalAndMove(paths, env->bundle);
    snprintf(msg, msgsize, "installed: %s", tag);
    return 1;
}

int portUpdateBundleReady(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, long build,
                          char *msg, size_t msgsize)
{
    struct PortUpdatePlan plan;

    if (!portUpdatePlanRead(paths, &plan)) {
        return 1;
    }
    if (!plan.installed) {
        /* Its process is dead, since the lock is held here. This copy's own is
         * left for its next start: undoing it now would delete the app this
         * process runs from. */
        if (placedHere(env, &plan)) {
            snprintf(msg, msgsize, plan.rollingBack ? "the rollback of build %ld is completed at the next start" :
                     "an interrupted install of build %ld is undone at the next start", plan.build);
            return 0;
        }
        if (plan.rollingBack) {
            finishRollBack(paths, &plan, msg, msgsize);
        } else {
            undoUnfinished(paths, &plan, msg, msgsize);
        }
        return !portUpdateExists(paths->journal);
    }
    /* The journal has room for one install. Another copy's waits for that copy
     * to confirm it, or it could no longer be rolled back; it is void when its
     * app or the kept one is gone. This copy's own gives way to a newer build.
     * Either stays until the swap writes its own over it. */
    if (portUpdateIdOf(plan.app) == plan.newId && portUpdateIdOf(plan.previous) != 0 &&
        (!placedHere(env, &plan) || plan.build == build)) {
        snprintf(msg, msgsize, "build %ld is not confirmed yet: %s", plan.build, plan.app);
        return placedHere(env, &plan) ? 0 : PORT_UPDATE_BUNDLE_BLOCKED;
    }
    return 1;
}

/* ---- recovery and confirmation ----------------------------------------------- */

int portUpdateBundleJournal(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths)
{
    size_t size;
    char *text;
    int bundle;

    /* A bundle's data root holds no other kind's journal, and one cut short may
     * not say what it is. */
    if (env->bundle != NULL) {
        return 1;
    }
    text = portUpdateReadFile(paths->journal, 1u << 20, &size);
    bundle = text != NULL && strstr(text, "\nstaged=") != NULL;
    free(text);
    return bundle;
}

/* The third start that did not reach the legal screen. It moves apps, so it
 * takes the lock; without it, the next start tries again. */
static int rollBackApp(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, char *msg,
                       size_t msgsize)
{
    struct PortUpdatePlan plan;
    int undo = UNDO_FAILED;

    if (!portUpdateLock(paths->lock)) {
        snprintf(msg, msgsize, "another copy is updating: the build is rolled back at a later start");
        return 0;
    }
    /* Read again: another process of this copy may have confirmed it. */
    if (!portUpdatePlanRead(paths, &plan) || !plan.installed || !placedHere(env, &plan)) {
        portUpdateUnlock();
        return 0;
    }
    if (!portUpdatePlanAdd(paths, "rolling-back", plan.app)) {
        snprintf(msg, msgsize, "cannot roll back build %ld: cannot write %s", plan.build, paths->journal);
    } else if (!diesAfter(PORT_UPDATE_STEP_ROLLBACK_TOLD)) {
        undo = finishRollBack(paths, &plan, msg, msgsize);
    }
    portUpdateUnlock();
    return undo == UNDO_MOVED;
}

int portUpdateBundleRecover(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, char *msg,
                            size_t msgsize)
{
    struct PortUpdatePlan plan;
    char text[24];  /* a 64-bit long and a line break */
    size_t size;
    char *count;
    long attempts;

    if (!portUpdatePlanRead(paths, &plan)) {
        return 0;
    }
    if (!plan.installed) {
        /* Unfinished because its process died, or because that copy is swapping
         * now and holds the lock; it may finish before the lock is had here. */
        int undo = UNDO_NONE;

        if (!portUpdateLock(paths->lock)) {
            return 0;
        }
        if (portUpdatePlanRead(paths, &plan) && !plan.installed) {
            undo = plan.rollingBack ? finishRollBack(paths, &plan, msg, msgsize) :
                   undoUnfinished(paths, &plan, msg, msgsize);
        }
        portUpdateUnlock();
        if (!plan.installed) {
            return undo == UNDO_MOVED && placedHere(env, &plan);
        }
    }
    if (!placedHere(env, &plan)) {
        return 0;
    }
    count = portUpdateReadFile(paths->attempts, 64, &size);
    attempts = count != NULL ? strtol(count, NULL, 10) + 1 : 1;
    free(count);
    if (attempts >= PORT_UPDATE_MAX_ATTEMPTS) {
        return rollBackApp(env, paths, msg, msgsize);
    }
    snprintf(text, sizeof(text), "%ld\n", attempts);
    portUpdateWriteFile(paths->attempts, text, strlen(text));
    snprintf(msg, msgsize, "start %ld of build %ld after its install", attempts, plan.build);
    return 0;
}

long portUpdateBundleConfirm(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths)
{
    struct PortUpdatePlan plan;

    /* The journal goes first: a kept app half deleted must never be one that a
     * rollback would still put back. */
    if (!portUpdatePlanRead(paths, &plan) || !plan.installed || !placedHere(env, &plan) || !portUpdatePlanEnd(paths)) {
        return 0;
    }
    if (diesAfter(PORT_UPDATE_STEP_CONFIRM_ENDED)) {
        return 0;
    }
    discardTree(paths, plan.previous);
    portUpdateRemoveDir(plan.dir);
    return plan.build;
}

#endif
