/* What follows a swap of the Mac's whole app (port_update_bundle.h, FORK-095
 * UPD-006): starts counted, an install that died undone, a rollback after the
 * third start, and the confirmation. The moves themselves, and the rules they
 * keep, are in port_update_bundle_swap.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"

#ifdef _WIN32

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

/* 1 when this process runs the very app that PLAN's install placed. The path
 * alone does not say so: a process of the old app that began before the swap
 * has that path too, and would spend or end the new app's starts. */
static int isThePlacedApp(const struct PortUpdateEnv *env, const struct PortUpdatePlan *plan)
{
    return portUpdatePlacedHere(env, plan) && env->bundle_id == plan->newId;
}

/* What a process at PLAN's path does once its app was taken away, with the old
 * one put back or, where nothing was before, with none: a restart would then
 * find no app, and MSG says so in place of the rollback. What the rollback said
 * is noted first: it may be the only word of a record that was not written. */
static int afterTaking(const struct PortUpdateEnv *env, const struct PortUpdatePlan *plan, char *msg,
                       size_t msgsize)
{
    const char *slash = strrchr(plan->app, '/');

    if (plan->oldId != 0 || slash == NULL) {
        return PORT_UPDATE_RECOVER_RESTART;
    }
    if (env->note != NULL && msg[0] != '\0') {
        env->note(msg);
    }
    snprintf(msg, msgsize, "the app in %.*s did not start and was removed; open your other copy",
             slash == plan->app ? 1 : (int) (slash - plan->app), plan->app);
    return PORT_UPDATE_RECOVER_GONE;
}

/* Tells the player that PLAN's app is about to be taken away with nothing in its
 * place, while it is still there, and waits for the answer; 1 when it did. Only
 * of what is about to happen: this process must be at the app's path, the app
 * there must be the placed one, and its folder must take the change. */
static int tellOfRemoval(const struct PortUpdateEnv *env, const struct PortUpdatePlan *plan)
{
    char folder[PORT_UPDATE_PATH], *slash;

    if (env->removing == NULL || plan->oldId != 0 || !portUpdatePlacedHere(env, plan) ||
        portUpdateIdOf(plan->app) != plan->newId || !portUpdateJoin(folder, sizeof(folder), plan->app, "")) {
        return 0;
    }
    slash = strrchr(folder, '/');
    if (slash == NULL) {
        return 0;
    }
    slash[1] = '\0';
    if (!portUpdateFolderWritable(folder)) {
        return 0;
    }
    env->removing(plan->app);
    return 1;
}

/* What the rollback came to, for a player who was TOLD: an app they deleted
 * themselves meanwhile is as gone as one this removed. */
static int undoAfterTelling(int told, int undo)
{
    return told && undo == UNDO_WAS_OLD ? UNDO_MOVED : undo;
}

/* The third start that did not reach the legal screen. It moves apps, so it
 * takes the lock; without it, the next start tries again. */
static int rollBackApp(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, char *msg,
                       size_t msgsize)
{
    struct PortUpdatePlan plan;
    int undo = UNDO_FAILED, told;

    if (!portUpdateLock(paths->lock)) {
        snprintf(msg, msgsize, "another copy is updating: the build is rolled back at a later start");
        return 0;
    }
    /* Read again: another process of this copy may have confirmed it, and even
     * installed a newer build at this path, whose starts these were not. */
    if (!portUpdatePlanRead(paths, &plan) || !plan.installed || !isThePlacedApp(env, &plan)) {
        portUpdateUnlock();
        return 0;
    }
    /* Nothing is begun until the player has answered, so a game ended with the box
     * up asks again at its next start. The lock is kept: what was read above then
     * still holds. */
    told = tellOfRemoval(env, &plan);
    if (!portUpdatePlanAdd(paths, "rolling-back", plan.app)) {
        snprintf(msg, msgsize, "cannot roll back build %ld: cannot write %s", plan.build, paths->journal);
    } else if (!portUpdateDiesAfter(PORT_UPDATE_STEP_ROLLBACK_TOLD)) {
        undo = undoAfterTelling(told, portUpdateFinishRollBack(paths, &plan, msg, msgsize));
    }
    portUpdateUnlock();
    return undo == UNDO_MOVED ? afterTaking(env, &plan, msg, msgsize) : PORT_UPDATE_RECOVER_GO_ON;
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
            if (plan.rollingBack) {
                const int told = tellOfRemoval(env, &plan);

                undo = undoAfterTelling(told, portUpdateFinishRollBack(paths, &plan, msg, msgsize));
            } else {
                undo = portUpdateUndoUnfinished(paths, &plan, msg, msgsize);
            }
        }
        portUpdateUnlock();
        if (!plan.installed) {
            /* The path alone: whichever app this is, it is not at its path now. */
            if (undo != UNDO_MOVED || !portUpdatePlacedHere(env, &plan)) {
                return PORT_UPDATE_RECOVER_GO_ON;
            }
            return plan.rollingBack ? afterTaking(env, &plan, msg, msgsize) : PORT_UPDATE_RECOVER_RESTART;
        }
    }
    if (!isThePlacedApp(env, &plan)) {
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
    if (!portUpdatePlanRead(paths, &plan) || !plan.installed || !isThePlacedApp(env, &plan) ||
        !portUpdatePlanEnd(paths)) {
        return 0;
    }
    if (portUpdateDiesAfter(PORT_UPDATE_STEP_CONFIRM_ENDED)) {
        return 0;
    }
    portUpdateDiscard(paths, plan.previous);
    portUpdateRemoveDir(plan.dir);
    return plan.build;
}

#endif
