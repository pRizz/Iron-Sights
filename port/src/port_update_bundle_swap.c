/* The in-game updater's swap of the Mac's whole app, its undo, recovery,
 * rollback and confirmation (port_update_bundle.h, FORK-095 UPD-006).
 *
 * Data/Updates/journal.txt is written before anything moves:
 *
 *   tag=T  build=N    the release, one key a line, as every line here
 *   app=P             the install's path
 *   staged=S          the new app, <tag>/staged/NAME.app
 *   previous=K        where the old app is kept, <tag>/previous
 *   old_id=I new_id=J the inode numbers of the old app and the new one
 *   planned           the lines above are whole; moves may follow
 *   exchange P        about to exchange S and P (the system may refuse)
 *   keep S            about to rename S, now the old app, to K
 *   move-old P        about to rename P to K
 *   move-new S        about to rename S to P
 *   installed         every step finished
 *
 * Undoing does not count the lines. A rename keeps a folder's inode number, so
 * the numbers say which app is at P, K and S whichever move was the last, and
 * they do so again when an undo is itself cut short. The device number is left
 * out: it can change at a restart of the Mac, and a rename stays on one disk.
 * An app at P that is neither the old nor the new one is the player's and stays.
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

/* The inode number of what is at PATH; 0 for nothing. */
static unsigned long long idOf(const char *path)
{
    struct stat st;

    return lstat(path, &st) == 0 ? (unsigned long long) st.st_ino : 0;
}

/* Takes the file or folder at PATH, below Data/Updates/, out of the way and
 * deletes it, now or at a later start. 1 when nothing is at PATH. */
static int discardTree(const struct PortUpdatePaths *paths, const char *path)
{
    char trash[PORT_UPDATE_PATH + 32];
    int number = 0;

    if (idOf(path) == 0) {
        return 1;
    }
    if (!portUpdateStartsWith(path, paths->dir)) {
        return 0;
    }
    do {
        snprintf(trash, sizeof(trash), "%sdiscard-%d", paths->dir, ++number);
    } while (idOf(trash) != 0);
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

/* ---- the plan, as the journal keeps it -------------------------------------- */

struct Plan {
    long build;
    char dir[PORT_UPDATE_PATH];       /* the release's folder, no separator at its end */
    char app[PORT_UPDATE_PATH];       /* P */
    char staged[PORT_UPDATE_PATH];    /* S */
    char previous[PORT_UPDATE_PATH];  /* K */
    unsigned long long oldId, newId;
    int tagged;     /* dir is known */
    int whole;      /* all of it is, so moves may have been made */
    int installed;  /* and all of them were */
};

/* Fills PLAN's places from TAG and the staged app's NAME. Data/Updates/ is this
 * process's, so nothing a journal says leads outside it. */
static int placePlan(struct Plan *plan, const struct PortUpdatePaths *paths, const char *tag, const char *name)
{
    return portUpdateJoin(plan->dir, sizeof(plan->dir), paths->dir, tag) &&
           portUpdateJoin(plan->previous, sizeof(plan->previous), plan->dir, "/previous") &&
           snprintf(plan->staged, sizeof(plan->staged), "%s/staged/%s", plan->dir, name) <
               (int) sizeof(plan->staged) &&
           portUpdatePathSafe(plan->staged + strlen(paths->dir));
}

static int readId(const char *text, const char *key, unsigned long long *id)
{
    char value[32];

    *id = portUpdateKeyValue(text, key, value, sizeof(value)) ? strtoull(value, NULL, 10) : 0;
    return *id != 0;
}

/* 0 when there is no journal. */
static int readPlan(const struct PortUpdatePaths *paths, struct Plan *plan)
{
    static const char end[] = "\ninstalled\n";
    char tag[64], number[32], staged[PORT_UPDATE_PATH];
    const char *name;
    size_t size;
    char *text = portUpdateReadFile(paths->journal, 1u << 20, &size);

    memset(plan, 0, sizeof(*plan));
    if (text == NULL) {
        return 0;
    }
    plan->build = portUpdateKeyValue(text, "build", number, sizeof(number)) ? strtol(number, NULL, 10) : 0;
    plan->tagged = portUpdateKeyValue(text, "tag", tag, sizeof(tag)) && portUpdateTagValid(tag) &&
                   placePlan(plan, paths, tag, "x");
    plan->whole = plan->tagged && strstr(text, "\nplanned\n") != NULL &&
                  portUpdateKeyValue(text, "app", plan->app, sizeof(plan->app)) &&
                  portUpdateKeyValue(text, "staged", staged, sizeof(staged)) &&
                  (name = strrchr(staged, '/')) != NULL && placePlan(plan, paths, tag, name + 1) &&
                  readId(text, "old_id", &plan->oldId) && readId(text, "new_id", &plan->newId);
    plan->installed = plan->whole && size >= sizeof(end) - 1 && strcmp(text + size - (sizeof(end) - 1), end) == 0;
    free(text);
    return 1;
}

static int writePlan(const struct PortUpdatePaths *paths, const struct Plan *plan, const char *tag)
{
    char header[PORT_UPDATE_PATH * 3 + 256];
    const int n = snprintf(header, sizeof(header),
                           "tag=%s\nbuild=%ld\napp=%s\nstaged=%s\nprevious=%s\nold_id=%llu\nnew_id=%llu\nplanned", tag,
                           plan->build, plan->app, plan->staged, plan->previous, plan->oldId, plan->newId);

    /* A line break in the path would make two lines of one. */
    return plan->app[strcspn(plan->app, "\r\n")] == '\0' && n > 0 && (size_t) n < sizeof(header) &&
           portUpdateMakeParents(paths->journal) && portUpdateJournalOpen(paths->journal, header);
}

/* 1 when the journal is gone. */
static int endPlan(const struct PortUpdatePaths *paths)
{
    portUpdateRemove(paths->attempts);
    return portUpdateRemove(paths->journal);
}

static int placedHere(const struct PortUpdateEnv *env, const struct Plan *plan)
{
    return env->bundle != NULL && strcmp(env->bundle, plan->app) == 0;
}

/* ---- undoing --------------------------------------------------------------- */

enum Undo {
    UNDO_FAILED,   /* errno says why; nothing is lost and it can be tried again */
    UNDO_NONE,     /* P is not the update's, or the old app is gone: P stays as it is */
    UNDO_WAS_OLD,  /* the old app was at P already */
    UNDO_MOVED     /* it is there again */
};

/* Puts the old app back at P. Each move leaves a state this function knows. */
static int putOldBack(const struct PortUpdatePaths *paths, const struct Plan *plan)
{
    const unsigned long long there = idOf(plan->app), kept = idOf(plan->previous);
    const int inStaged = idOf(plan->staged) == plan->oldId;

    if (there == plan->oldId) {
        return UNDO_WAS_OLD;
    }
    if (there != 0 && there != plan->newId) {
        return UNDO_NONE;
    }
    /* With nothing at P, the app at K is the old one whatever its number: a
     * player's disk restored from a backup has numbered it anew. */
    if (!inStaged && kept != plan->oldId && (there != 0 || kept == 0)) {
        return UNDO_NONE;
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

/* Undoes an unfinished install, with the lock held, and says so. */
static int undoUnfinished(const struct PortUpdatePaths *paths, const struct Plan *plan, char *msg, size_t msgsize)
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
    if (!endPlan(paths)) {
        snprintf(msg, msgsize, "cannot remove %s", paths->journal);
        return UNDO_FAILED;
    }
    snprintf(msg, msgsize, undo == UNDO_NONE ?
             "dropped an interrupted install of build %ld: another app is in its place, or the old one is gone" :
             "undid an interrupted install of build %ld", plan->build);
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
static int makeMoves(const struct Plan *plan)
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

/* Records that the system would not let the app at PATH be replaced ("" for
 * none). */
static void markNoSwap(const struct PortUpdatePaths *paths, const char *path)
{
    struct PortUpdateState state;

    portUpdateStateRead(paths->state, &state);
    snprintf(state.no_swap, sizeof(state.no_swap), "%s", path);
    portUpdateStateWrite(paths->state, &state);
}

/* The swap stopped: puts everything back and says why. */
static int failMoves(const struct PortUpdatePaths *paths, const struct Plan *plan, int moves, int error, char *msg,
                     size_t msgsize)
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
        markNoSwap(paths, plan->app);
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
    struct PortUpdateState state;
    struct Plan plan;
    const char *name = strrchr(staged, '/');
    char stagedDir[PORT_UPDATE_PATH];
    int moves;

    memset(&plan, 0, sizeof(plan));
    plan.build = build;
    plan.tagged = plan.whole = 1;
    if (name == NULL || !placePlan(&plan, paths, tag, name + 1) || strcmp(plan.staged, staged) != 0 ||
        !portUpdateJoin(plan.app, sizeof(plan.app), env->bundle, "") ||
        !portUpdateJoin(stagedDir, sizeof(stagedDir), tagdir, "staged") ||
        (plan.oldId = idOf(plan.app)) == 0 || (plan.newId = idOf(plan.staged)) == 0) {
        snprintf(msg, msgsize, "cannot replace %s", env->bundle);
        portUpdateRemoveTree(paths->dir, tagdir);
        return 0;
    }
    if (!discardTree(paths, plan.previous)) {
        snprintf(msg, msgsize, "cannot clear %s", plan.previous);
        portUpdateRemoveTree(paths->dir, stagedDir);
        return 0;
    }
    moves = !writePlan(paths, &plan, tag) ? MOVES_NO_JOURNAL :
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
    if (!portUpdateJournalLine("installed", "") || !portUpdateJournalClose()) {
        return failMoves(paths, &plan, MOVES_NO_JOURNAL, 0, msg, msgsize);
    }
    sweepOthers(paths, tag);
    portUpdateStateRead(paths->state, &state);
    if (strcmp(state.no_swap, env->bundle) == 0) {
        markNoSwap(paths, "");
    }
    snprintf(msg, msgsize, "installed: %s", tag);
    return 1;
}

int portUpdateBundleReady(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, long build,
                          char *msg, size_t msgsize)
{
    struct Plan plan;

    if (!readPlan(paths, &plan)) {
        return 1;
    }
    if (!plan.installed) {
        /* Its process is dead, since the lock is held here. This copy's own is
         * left for its next start: undoing it now would delete the app this
         * process runs from. */
        if (placedHere(env, &plan)) {
            snprintf(msg, msgsize, "an interrupted install of build %ld is undone at the next start", plan.build);
            return 0;
        }
        return undoUnfinished(paths, &plan, msg, msgsize) != UNDO_FAILED;
    }
    /* The journal has room for one install. Another copy's waits for that copy
     * to confirm it, or it could no longer be rolled back; it is void when its
     * app or the kept one is gone. This copy's own gives way to a newer build. */
    if (idOf(plan.app) != 0 && idOf(plan.previous) != 0 && (!placedHere(env, &plan) || plan.build == build)) {
        snprintf(msg, msgsize, "build %ld is not confirmed yet: %s", plan.build, plan.app);
        return 0;
    }
    if (!endPlan(paths)) {
        snprintf(msg, msgsize, "cannot remove %s", paths->journal);
        return 0;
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
    struct PortUpdateState state;
    struct Plan plan;
    int undo;

    if (!portUpdateLock(paths->lock)) {
        snprintf(msg, msgsize, "another copy is updating: the build is rolled back at a later start");
        return 0;
    }
    /* Read again: another process of this copy may have confirmed it. */
    if (!readPlan(paths, &plan) || !plan.installed || !placedHere(env, &plan)) {
        portUpdateUnlock();
        return 0;
    }
    undo = putOldBack(paths, &plan);
    if (undo == UNDO_FAILED) {
        snprintf(msg, msgsize, "cannot roll back build %ld: %s", plan.build, strerror(errno));
        portUpdateUnlock();
        return 0;
    }
    if (undo == UNDO_NONE) {
        snprintf(msg, msgsize, "build %ld is not rolled back: another app is in its place, or the old one is gone",
                 plan.build);
    } else {
        portUpdateStateRead(paths->state, &state);
        state.bad_build = plan.build;
        snprintf(state.result, sizeof(state.result), "rolled back build %ld", plan.build);
        portUpdateStateWrite(paths->state, &state);
        snprintf(msg, msgsize, "rolled back build %ld: it never reached the legal screen", plan.build);
    }
    discardTree(paths, plan.dir);
    if (!diesAfter(PORT_UPDATE_STEP_UNDO_SWEPT)) {
        endPlan(paths);
    }
    portUpdateUnlock();
    return undo == UNDO_MOVED;
}

int portUpdateBundleRecover(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, char *msg,
                            size_t msgsize)
{
    struct Plan plan;
    char text[24];  /* a 64-bit long and a line break */
    size_t size;
    char *count;
    long attempts;

    if (!readPlan(paths, &plan)) {
        return 0;
    }
    if (!plan.installed) {
        /* Unfinished because its process died, or because that copy is swapping
         * now and holds the lock; it may finish before the lock is had here. */
        int undo = UNDO_NONE;

        if (!portUpdateLock(paths->lock)) {
            return 0;
        }
        if (readPlan(paths, &plan) && !plan.installed) {
            undo = undoUnfinished(paths, &plan, msg, msgsize);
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
    struct Plan plan;

    /* The journal goes first: a kept app half deleted must never be one that a
     * rollback would still put back. */
    if (!readPlan(paths, &plan) || !plan.installed || !placedHere(env, &plan) || !endPlan(paths)) {
        return 0;
    }
    discardTree(paths, plan.previous);
    portUpdateRemoveDir(plan.dir);
    return plan.build;
}

#endif
