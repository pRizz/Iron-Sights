/* The Mac's app installed at a path that is not the running app's (FORK-095
 * UPD-007, portUpdatePlaceBundle): in an empty folder or over an older app, cut
 * short, refused, confirmed and rolled back. Run by test_update.sh, both ways,
 * as test_update_bundle_swap.c is. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "test_update.h"  /* here for Windows too, where the next one is empty */
#include "test_update_place.h"

#ifdef _WIN32

void runPlaceTests(void)
{
}

#else

void stageFor(struct Case *c, struct Case *placed)
{
    static const char tail[] = "/Apps/Iron Sights.app";
    char install[TEST_PATH], journal[TEST_PATH];

    freshMac(c);
    CHECK(dieAfter(c, PORT_UPDATE_STEP_PLANNED) && appAt(c, STAGED_APP, "new"));
    CHECK(portUpdateJoin(journal, sizeof(journal), c->dir, JOURNAL) && portUpdateRemove(journal));
    snprintf(install, sizeof(install), "%s", c->bundle);
    install[strlen(install) - (sizeof(tail) - 1)] = '\0';
    *placed = *c;
    CHECK(portUpdateJoin(placed->bundle, sizeof(placed->bundle), install, "/My Apps/Iron Sights.app"));
    CHECK(portUpdateMakeParents(placed->bundle));
    placed->env.bundle = placed->bundle;
    placed->env.build = 200;
}

void folderOf(const struct Case *placed, char folder[TEST_PATH])
{
    snprintf(folder, TEST_PATH, "%s", placed->bundle);
    *strrchr(folder, '/') = '\0';
}

int nothingPlaced(const struct Case *placed)
{
    char folder[TEST_PATH];

    folderOf(placed, folder);
    return portUpdateExists(folder) && countBelow(folder) == 0;
}

int runningUntouched(const struct Case *c)
{
    return installHolds(c, "old") && playerUntouched(c);
}

int place(struct Case *c, const struct Case *placed, int step, int *refused)
{
    struct PortUpdatePaths paths;
    char staged[TEST_PATH], tagdir[TEST_PATH];
    int done;

    CHECK(portUpdatePaths(&c->env, &paths) && portUpdateJoin(staged, sizeof(staged), c->dir, STAGED_APP) &&
          portUpdateJoin(tagdir, sizeof(tagdir), c->dir, TAG_DIR));
    portUpdateBundleDieAfter = step;
    done = refused == NULL ?
           portUpdateSwapBundle(&placed->env, &paths, staged, tagdir, TAG, 200, c->msg, sizeof(c->msg)) :
           portUpdatePlaceBundle(&c->env, &paths, placed->bundle, staged, tagdir, TAG, 200, refused, c->msg,
                                 sizeof(c->msg));
    portUpdateBundleDieAfter = 0;
    printf("test_update:   place -> %d (%s)\n", done, c->msg);
    return done;
}

void putAnotherApp(const struct Case *placed)
{
    struct Case other;

    freshMac(&other);
    CHECK(portUpdateRename(other.bundle, placed->bundle));
}

void stageAndPlace(struct Case *c, struct Case *placed)
{
    int refused;

    stageFor(c, placed);
    CHECK(place(c, placed, 0, &refused) == 1);
}

static void testPlaceIntoAnEmptyFolder(void)
{
    static struct PortUpdateState state;
    struct Case c, placed;
    char line[TEST_PATH + 32];
    int refused = 1;

    // Arrange
    stageFor(&c, &placed);
    recordAMove(&c);

    // Act
    CHECK(place(&c, &placed, 0, &refused) == 1);

    // Assert
    CHECK(!refused && strcmp(c.msg, "installed: " TAG) == 0);
    CHECK(installHolds(&placed, "new") && runningUntouched(&c));
    CHECK(!hasEntry(&c, PREVIOUS) && !hasEntry(&c, TAG_DIR "staged"));
    snprintf(line, sizeof(line), "\napp=%s\n", placed.bundle);
    CHECK(journalHas(&c, line) && journalHas(&c, "\nold_id=0\n") && journalHas(&c, "\ninstalled\n"));
    CHECK(!journalHas(&c, "\nexchange ") && !journalHas(&c, "\nmove-old "));
    state = stateOf(&c);
    CHECK(moveKept(&state) && state.no_swap[0] == '\0');
}

static void testPlaceOverAnOlderApp(void)
{
    struct Case c, placed;
    char kept[TEST_PATH];
    unsigned long long older;
    int refused = 1;

    // Arrange
    stageFor(&c, &placed);
    putAnotherApp(&placed);
    older = portUpdateIdOf(placed.bundle);

    // Act
    CHECK(place(&c, &placed, 0, &refused) == 1 && !refused);

    // Assert
    CHECK(installHolds(&placed, "new") && runningUntouched(&c) && appAt(&c, PREVIOUS, "old"));
    CHECK(portUpdateJoin(kept, sizeof(kept), c.dir, PREVIOUS) && portUpdateIdOf(kept) == older);
    CHECK(journalHas(&c, "\nexchange ") && journalHas(&c, "\nmove-old ") == portUpdateBundleNoExchange);
}

/* A place dies after each of its steps, any other step being none of its, and
 * the undo after UNDO unless it is 0. */
static void crashPlacing(int undo)
{
    int step;

    for (step = 1; step < PORT_UPDATE_STEPS; step++) {
        const int moved = step == PORT_UPDATE_STEP_NEW_MOVED;
        const int listed = moved || step == PORT_UPDATE_STEP_PLANNED || step == PORT_UPDATE_STEP_MOVE_NEW_TOLD;
        struct Case c, placed;
        int refused;

        if (undo != 0 && !listed) {
            continue;
        }

        // Arrange
        stageFor(&c, &placed);
        CHECK(place(&c, &placed, step, &refused) == !listed);
        if (!listed) {
            continue;
        }
        CHECK(moved ? installHolds(&placed, "new") && !hasEntry(&c, STAGED_APP) :
              nothingPlaced(&placed) && appAt(&c, STAGED_APP, "new"));
        portUpdateBundleDieAfter = undo;
        CHECK(undo == 0 || (recover(&c) == 0 && nothingPlaced(&placed)));
        portUpdateBundleDieAfter = 0;

        // Act: the app this process runs from is another, so no restart
        CHECK(recover(&c) == 0);

        // Assert
        CHECK(undo != 0 || strcmp(c.msg, "undid an interrupted install of build 200") == 0);
        CHECK(nothingPlaced(&placed) && noTrace(&c) && runningUntouched(&c));
    }
}

static void testCrashPlacingIntoAnEmptyFolder(void)
{
    crashPlacing(0);
    crashPlacing(PORT_UPDATE_STEP_UNDO_NEW_ASIDE);
    crashPlacing(PORT_UPDATE_STEP_UNDO_SWEPT);
}

static void failTwice(struct Case *placed)
{
    CHECK(recover(placed) == 0 && recover(placed) == 0);
    CHECK(strcmp(placed->msg, "start 2 of build 200 after its install") == 0);
}

/* PLACED's process says what became of its app, as the log and the box have it. */
static int saysRemoved(const struct Case *placed)
{
    char folder[TEST_PATH], line[TEST_PATH + 96];

    folderOf(placed, folder);
    snprintf(line, sizeof(line), "the app in %s did not start and was removed; open your other copy", folder);
    return strcmp(placed->msg, line) == 0;
}

static void testAPlacedAppIsRemovedAtItsThirdStart(void)
{
    struct Case c, placed;

    // Arrange: starts of the running copy are not counted
    stageAndPlace(&c, &placed);
    CHECK(recover(&c) == 0 && recover(&c) == 0 && recover(&c) == 0 && c.msg[0] == '\0');
    failTwice(&placed);

    // Act, Assert
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);
    CHECK(saysRemoved(&placed));
    CHECK(nothingPlaced(&placed) && stateOf(&c).bad_build == 200 && noTrace(&c) && runningUntouched(&c));
}

/* Refused before anything moved, it is a finished install again. */
static void testARefusedRemovalLeavesThePlacedApp(void)
{
    struct Case c, placed;

    // Arrange
    stageAndPlace(&c, &placed);
    failTwice(&placed);

    // Act
    portUpdateBundleFailWith = EACCES;
    CHECK(recover(&placed) == 0 && strcmp(placed.msg, "cannot roll back build 200: Permission denied") == 0);
    portUpdateBundleFailWith = 0;

    // Assert
    CHECK(recover(&c) == 0 && c.msg[0] == '\0' && installHolds(&placed, "new"));
    CHECK(stateOf(&c).bad_build == 0 && confirm(&placed) == 200 && noTrace(&c));
}

/* With no kept app to lose, the placed one could still no longer be removed if
 * another install wrote over the journal. */
static void testAPlacedAppIsConfirmedAndBlocksUntilThen(void)
{
    struct Case c, placed;
    char line[TEST_PATH + 64];

    // Arrange
    stageAndPlace(&c, &placed);

    // Act, Assert
    snprintf(line, sizeof(line), "build 200 is not confirmed yet: %s", placed.bundle);
    CHECK(run(&c, 1) == PORT_UPDATE_BLOCKED && strcmp(c.msg, line) == 0 && journalHas(&c, "\ninstalled\n"));
    CHECK(confirm(&c) == 0 && confirm(&placed) == 200);
    CHECK(installHolds(&placed, "new") && noTrace(&c) && runningUntouched(&c));
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED && installHolds(&c, "new") && installHolds(&placed, "new"));
}

static void testAnAppPutAtTheDestinationStays(void)
{
    static const int steps[] = { PORT_UPDATE_STEP_PLANNED, PORT_UPDATE_STEP_NEW_MOVED, 0 };
    const int *step;

    for (step = steps; *step != 0; step++) {
        struct Case c, placed;
        char aside[TEST_PATH];
        unsigned long long theirs;
        int refused;

        // Arrange: put there after the crash, the placed app trashed if it was there
        stageFor(&c, &placed);
        CHECK(place(&c, &placed, *step, &refused) == 0);
        CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed"));
        CHECK(!portUpdateExists(placed.bundle) || portUpdateRename(placed.bundle, aside));
        putAnotherApp(&placed);
        theirs = portUpdateIdOf(placed.bundle);

        // Act
        CHECK(recover(&c) == 0);

        // Assert
        CHECK(portUpdateStartsWith(c.msg, "dropped an interrupted install of build 200: "));
        CHECK(installHolds(&placed, "old") && portUpdateIdOf(placed.bundle) == theirs);
        CHECK(noTrace(&c) && runningUntouched(&c));
    }
}

static void testCrashPlacingOverAnOlderApp(void)
{
    const int *step;

    for (step = swapSteps(); *step != 0; step++) {
        struct Case c, placed;
        int refused;

        // Arrange
        stageFor(&c, &placed);
        putAnotherApp(&placed);
        CHECK(place(&c, &placed, *step, &refused) == 0 && hasEntry(&c, JOURNAL));

        // Act: the app this process runs from is another
        CHECK(recover(&c) == 0);

        // Assert
        CHECK(installHolds(&placed, "old") && noTrace(&c) && runningUntouched(&c));
    }
}

/* The player opens the placed app before any other copy: it takes itself away. */
static void testAnUnfinishedPlaceStartedItself(void)
{
    struct Case c, placed;
    int refused;

    // Arrange
    stageFor(&c, &placed);
    CHECK(place(&c, &placed, PORT_UPDATE_STEP_NEW_MOVED, &refused) == 0);

    // Act, Assert
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE && saysRemoved(&placed));
    CHECK(nothingPlaced(&placed) && noTrace(&c) && runningUntouched(&c) && stateOf(&c).bad_build == 0);
}

/* Its folder cannot be searched: that is not the same as nothing being there. */
static void testAnAppThatCannotBeSeenIsNotForgotten(void)
{
    struct Case c, placed;
    char folder[TEST_PATH];
    int refused;

    if (geteuid() == 0) {
        printf("test_update: note: run as root: a folder that cannot be searched is not tested\n");
        return;
    }

    // Arrange
    stageFor(&c, &placed);
    CHECK(place(&c, &placed, PORT_UPDATE_STEP_NEW_MOVED, &refused) == 0);
    folderOf(&placed, folder);
    CHECK(chmod(folder, 0) == 0);

    // Act, Assert
    CHECK(recover(&c) == 0 && portUpdateStartsWith(c.msg, "cannot undo an interrupted install of build 200: "));
    CHECK(hasEntry(&c, JOURNAL) && chmod(folder, 0755) == 0 && installHolds(&placed, "new"));
    CHECK(recover(&c) == 0 && nothingPlaced(&placed) && noTrace(&c));

    // Nor is anything placed there
    stageFor(&c, &placed);
    folderOf(&placed, folder);
    CHECK(chmod(folder, 0) == 0);
    CHECK(place(&c, &placed, 0, &refused) == 0 && portUpdateStartsWith(c.msg, "cannot replace "));
    CHECK(chmod(folder, 0755) == 0 && nothingPlaced(&placed) && noTrace(&c) && runningUntouched(&c));

    // Nor does a finished install stop holding other copies back: its rollback needs the journal
    stageAndPlace(&c, &placed);
    folderOf(&placed, folder);
    CHECK(chmod(folder, 0) == 0);
    CHECK(run(&c, 1) == PORT_UPDATE_BLOCKED && runningUntouched(&c));
    CHECK(chmod(folder, 0755) == 0 && journalHas(&c, placed.bundle) && confirm(&placed) == 200);
}

/* The third start dies at each step of the rollback; the running copy ends it. */
static void testCrashRemovingAPlacedApp(void)
{
    static const int steps[] = { PORT_UPDATE_STEP_ROLLBACK_TOLD, PORT_UPDATE_STEP_UNDO_NEW_ASIDE,
        PORT_UPDATE_STEP_ROLLBACK_RECORDED, PORT_UPDATE_STEP_UNDO_SWEPT, 0 };
    const int *step;

    for (step = steps; *step != 0; step++) {
        struct Case c, placed;

        // Arrange
        stageAndPlace(&c, &placed);
        failTwice(&placed);
        portUpdateBundleDieAfter = *step;
        CHECK(recover(&placed) == 0);
        portUpdateBundleDieAfter = 0;
        CHECK(hasEntry(&c, JOURNAL) && nothingPlaced(&placed) == (*step != PORT_UPDATE_STEP_ROLLBACK_TOLD));

        // Act
        CHECK(recover(&c) == 0);

        // Assert
        CHECK(nothingPlaced(&placed) && stateOf(&c).bad_build == 200 && noTrace(&c) && runningUntouched(&c));
    }
}

/* It died with the rollback told and nothing moved, and is opened again. */
static void testAPlacedAppCompletesItsOwnRemoval(void)
{
    struct Case c, placed;

    // Arrange
    stageAndPlace(&c, &placed);
    failTwice(&placed);
    portUpdateBundleDieAfter = PORT_UPDATE_STEP_ROLLBACK_TOLD;
    CHECK(recover(&placed) == 0);
    portUpdateBundleDieAfter = 0;

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);

    // Assert
    CHECK(saysRemoved(&placed) && nothingPlaced(&placed) && stateOf(&c).bad_build == 200 && noTrace(&c));
}

static void testARollbackLeavesAnAppPutAtTheDestination(void)
{
    struct Case c, placed;
    char aside[TEST_PATH];

    // Arrange
    stageAndPlace(&c, &placed);
    failTwice(&placed);
    CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed") && portUpdateRename(placed.bundle, aside));
    putAnotherApp(&placed);

    // Act, Assert: the placed app's process, begun before that
    CHECK(portUpdateRecover(&placed.env, placed.msg, sizeof(placed.msg)) == 0);
    CHECK(portUpdateStartsWith(placed.msg, "build 200 is not rolled back: "));
    CHECK(installHolds(&placed, "old") && noTrace(&c) && stateOf(&c).bad_build == 0 && runningUntouched(&c));
}

static void runAll(void)
{
    testPlaceIntoAnEmptyFolder();
    testPlaceOverAnOlderApp();
    testCrashPlacingIntoAnEmptyFolder();
    testAPlacedAppIsRemovedAtItsThirdStart();
    testARefusedRemovalLeavesThePlacedApp();
    testAPlacedAppIsConfirmedAndBlocksUntilThen();
    testAnAppPutAtTheDestinationStays();
    testCrashPlacingOverAnOlderApp();
    testAnUnfinishedPlaceStartedItself();
    testAnAppThatCannotBeSeenIsNotForgotten();
    testCrashRemovingAPlacedApp();
    testAPlacedAppCompletesItsOwnRemoval();
    testARollbackLeavesAnAppPutAtTheDestination();
    runPlaceRefusalTests();
    runPlaceUndoTests();
    runPlaceToldTests();
}

void runPlaceTests(void)
{
    bothWays(runAll);
}

#endif
