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
    if (!portUpdatePlanRead(paths, &plan) || !plan.installed || !portUpdatePlacedHere(env, &plan)) {
        portUpdateUnlock();
        return 0;
    }
    if (!portUpdatePlanAdd(paths, "rolling-back", plan.app)) {
        snprintf(msg, msgsize, "cannot roll back build %ld: cannot write %s", plan.build, paths->journal);
    } else if (!portUpdateDiesAfter(PORT_UPDATE_STEP_ROLLBACK_TOLD)) {
        undo = portUpdateFinishRollBack(paths, &plan, msg, msgsize);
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
            undo = plan.rollingBack ? portUpdateFinishRollBack(paths, &plan, msg, msgsize) :
                   portUpdateUndoUnfinished(paths, &plan, msg, msgsize);
        }
        portUpdateUnlock();
        if (!plan.installed) {
            return undo == UNDO_MOVED && portUpdatePlacedHere(env, &plan);
        }
    }
    if (!portUpdatePlacedHere(env, &plan)) {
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
    if (!portUpdatePlanRead(paths, &plan) || !plan.installed || !portUpdatePlacedHere(env, &plan) ||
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
