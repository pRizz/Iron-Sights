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
#include "test_update.h"

#ifdef _WIN32

void runPlaceTests(void)
{
}

#else

#define TAG "build-200.1-0123456789ab"

/* C runs, with the new app staged and no journal; PLACED is the copy to be put
 * in the empty folder "My Apps" beside C's, from C's data root. */
static void stageFor(struct Case *c, struct Case *placed)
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

/* The folder "My Apps", without a separator at its end. */
static void folderOf(const struct Case *placed, char folder[TEST_PATH])
{
    snprintf(folder, TEST_PATH, "%s", placed->bundle);
    *strrchr(folder, '/') = '\0';
}

static int nothingPlaced(const struct Case *placed)
{
    char folder[TEST_PATH];

    folderOf(placed, folder);
    return portUpdateExists(folder) && countBelow(folder) == 0;
}

static int runningUntouched(const struct Case *c)
{
    return installHolds(c, "old") && playerUntouched(c);
}

/* Puts C's staged app at PLACED's path, dying after STEP unless it is 0; with no
 * REFUSED, as PLACED's own swap in place. */
static int place(struct Case *c, const struct Case *placed, int step, int *refused)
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

/* Another install's app, an old one, put at PLACED's path. */
static void putAnotherApp(const struct Case *placed)
{
    struct Case other;

    freshMac(&other);
    CHECK(portUpdateRename(other.bundle, placed->bundle));
}

static void stageAndPlace(struct Case *c, struct Case *placed)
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

static void testAPlacedAppIsRemovedAtItsThirdStart(void)
{
    struct Case c, placed;

    // Arrange: starts of the running copy are not counted
    stageAndPlace(&c, &placed);
    CHECK(recover(&c) == 0 && recover(&c) == 0 && recover(&c) == 0 && c.msg[0] == '\0');
    failTwice(&placed);

    // Act, Assert
    CHECK(recover(&placed) == 1);
    CHECK(strcmp(placed.msg, "rolled back build 200: it never reached the legal screen") == 0);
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
    CHECK(stateOf(&c).bad_build == 0 && portUpdateConfirm(&placed.env) == 200 && noTrace(&c));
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
    CHECK(portUpdateConfirm(&c.env) == 0 && portUpdateConfirm(&placed.env) == 200);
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
    CHECK(recover(&placed) == 1);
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
    CHECK(chmod(folder, 0755) == 0 && journalHas(&c, placed.bundle) && portUpdateConfirm(&placed.env) == 200);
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

static void testARollbackLeavesAnAppPutAtTheDestination(void)
{
    struct Case c, placed;
    char aside[TEST_PATH];

    // Arrange
    stageAndPlace(&c, &placed);
    failTwice(&placed);
    CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed") && portUpdateRename(placed.bundle, aside));
    putAnotherApp(&placed);

    // Act, Assert
    CHECK(recover(&placed) == 0 && portUpdateStartsWith(placed.msg, "build 200 is not rolled back: "));
    CHECK(installHolds(&placed, "old") && noTrace(&c) && stateOf(&c).bad_build == 0 && runningUntouched(&c));
}

/* ---- refusals ---------------------------------------------------------------- */

static unsigned long long stagedId(const struct Case *c)
{
    char path[TEST_PATH];

    CHECK(portUpdateJoin(path, sizeof(path), c->dir, STAGED_APP));
    return portUpdateIdOf(path);
}

/* A place that was refused left everything as it was; the same staged app, inode
 * number STAGED, then goes to another folder. THERE is what is at PLACED's path. */
static void stagedAppIsStillGood(struct Case *c, const struct Case *placed, unsigned long long staged,
                                 unsigned long long there)
{
    struct Case next = *placed;
    char folder[TEST_PATH];
    int refused = 1;

    CHECK(portUpdateIdOf(placed->bundle) == there);
    CHECK(there != 0 ? installHolds(placed, "old") : nothingPlaced(placed));
    CHECK(stagedId(c) == staged && appAt(c, STAGED_APP, "new") && !hasEntry(c, JOURNAL) &&
          !hasEntry(c, PREVIOUS) && runningUntouched(c));

    folderOf(placed, folder);
    CHECK(portUpdateJoin(next.bundle, sizeof(next.bundle), folder, " too/Iron Sights.app"));
    CHECK(portUpdateMakeParents(next.bundle));
    CHECK(place(c, &next, 0, &refused) == 1 && !refused && installHolds(&next, "new"));
    CHECK(portUpdateIdOf(next.bundle) == staged && portUpdateIdOf(placed->bundle) == there && runningUntouched(c));
}

static void testARefusedPlaceKeepsTheStagedApp(void)
{
    static struct PortUpdateState state;
    int older;

    for (older = 0; older <= 1; older++) {
        struct Case c, placed;
        unsigned long long staged, there;
        int refused = 0;

        // Arrange
        stageFor(&c, &placed);
        recordAMove(&c);
        if (older) {
            putAnotherApp(&placed);
        }
        staged = stagedId(&c);
        there = portUpdateIdOf(placed.bundle);

        // Act
        portUpdateBundleFailWith = EPERM;
        CHECK(place(&c, &placed, 0, &refused) == 0);
        portUpdateBundleFailWith = 0;

        // Assert: and no mark is written
        CHECK(refused && strcmp(c.msg, "the system refused the swap: Operation not permitted") == 0);
        state = stateOf(&c);
        CHECK(state.no_swap[0] == '\0' && state.no_swap_id == 0 && moveKept(&state));
        stagedAppIsStillGood(&c, &placed, staged, there);
    }
}

/* The first move was made and the second is refused: the new app cannot leave
 * its folder, or after an exchange the old one cannot be kept. */
static void testAPlaceRefusedPartWayKeepsTheStagedApp(void)
{
    struct Case c, placed;
    char locked[TEST_PATH];
    unsigned long long staged, there;
    int refused = 0;

    if (geteuid() == 0) {
        printf("test_update: note: run as root: a refusal part-way through a place is not tested\n");
        return;
    }

    // Arrange
    stageFor(&c, &placed);
    putAnotherApp(&placed);
    staged = stagedId(&c);
    there = portUpdateIdOf(placed.bundle);
    CHECK(portUpdateJoin(locked, sizeof(locked), c.dir, portUpdateBundleNoExchange ? TAG_DIR "staged" : TAG_DIR) &&
          chmod(locked, 0555) == 0);

    // Act
    CHECK(place(&c, &placed, 0, &refused) == 0);

    // Assert
    CHECK(chmod(locked, 0755) == 0);
    CHECK(refused && strcmp(c.msg, "the system refused the swap: Permission denied") == 0);
    stagedAppIsStillGood(&c, &placed, staged, there);
}

static const struct Case *sAppears;

/* Between the two renames, an app appears at the path the old one just left. */
static void appearAtStep(int step)
{
    if (step == PORT_UPDATE_STEP_OLD_MOVED) {
        putAnotherApp(sAppears);
    }
}

/* The second rename is then refused with the older app still kept: no refusal
 * that another place may follow, since that would delete the kept app. The next
 * start puts it back when the path is free again, and else drops it. */
static void testAKeptAppIsNotLeftBehindByARefusal(void)
{
    int freed;

    for (freed = 0; portUpdateBundleNoExchange && freed <= 1; freed++) {
        struct Case c, placed;
        char kept[TEST_PATH], aside[TEST_PATH];
        unsigned long long older, theirs;
        int refused = 1;

        // Arrange
        stageFor(&c, &placed);
        putAnotherApp(&placed);
        older = portUpdateIdOf(placed.bundle);
        CHECK(portUpdateJoin(kept, sizeof(kept), c.dir, PREVIOUS) &&
              portUpdateJoin(aside, sizeof(aside), c.dir, "aside"));

        // Act
        sAppears = &placed;
        portUpdateBundleAtStep = appearAtStep;
        CHECK(place(&c, &placed, 0, &refused) == 0 && !refused);
        portUpdateBundleAtStep = NULL;

        // Assert
        theirs = portUpdateIdOf(placed.bundle);
        CHECK(theirs != older && installHolds(&placed, "old") && portUpdateIdOf(kept) == older);
        CHECK(journalHas(&c, "\nplanned\n") && !journalHas(&c, "\ninstalled\n") && appAt(&c, STAGED_APP, "new"));
        CHECK(!freed || portUpdateRename(placed.bundle, aside));
        CHECK(recover(&c) == 0 && portUpdateIdOf(placed.bundle) == (freed ? older : theirs));
        CHECK(installHolds(&placed, "old") && noTrace(&c) && runningUntouched(&c));
    }
}

/* Another disk is no refusal: the release's folder goes, as in a swap. */
static void testAPlaceOnAnotherDiskDiscards(void)
{
    struct Case c, placed;
    int refused = 1;

    // Arrange
    stageFor(&c, &placed);

    // Act
    portUpdateBundleFailWith = EXDEV;
    CHECK(place(&c, &placed, 0, &refused) == 0);
    portUpdateBundleFailWith = 0;

    // Assert
    CHECK(!refused && strcmp(c.msg, "the app is on another disk than its data") == 0);
    CHECK(nothingPlaced(&placed) && noTrace(&c) && runningUntouched(&c));
}

/* 1 when a journal whose old app's line is LINE reads as whole. */
static int wholeWith(const struct Case *c, const char *line)
{
    struct PortUpdatePaths paths;
    struct PortUpdatePlan plan;
    char text[TEST_PATH * 4];

    snprintf(text, sizeof(text), "tag=" TAG "\nbuild=200\napp=%s\nstaged=%s%s\n%snew_id=2\nplanned\n", c->bundle,
             c->dir, STAGED_APP, line);
    put(c, JOURNAL, text);
    CHECK(portUpdatePaths(&c->env, &paths) && portUpdatePlanRead(&paths, &plan));
    CHECK(!plan.whole || plan.newId == 2);
    return plan.whole;
}

static void testAJournalWithNoOldApp(void)
{
    struct Case c;

    // Arrange
    freshMac(&c);

    // Act, Assert: only a plain 0 says that nothing was there
    CHECK(wholeWith(&c, "old_id=0\n") && wholeWith(&c, "old_id=1\n"));
    CHECK(!wholeWith(&c, "") && !wholeWith(&c, "old_id=\n") && !wholeWith(&c, "old_id=x\n"));
}

/* The app is gone before the swap in place: no install without one. */
static void testASwapInPlaceNeedsAnApp(void)
{
    struct Case c, placed;

    // Arrange
    stageFor(&c, &placed);

    // Act, Assert
    CHECK(place(&c, &placed, 0, NULL) == 0 && portUpdateStartsWith(c.msg, "cannot replace "));
    CHECK(nothingPlaced(&placed) && noTrace(&c));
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
    testARollbackLeavesAnAppPutAtTheDestination();
    testARefusedPlaceKeepsTheStagedApp();
    testAPlaceRefusedPartWayKeepsTheStagedApp();
    testAKeptAppIsNotLeftBehindByARefusal();
    testAPlaceOnAnotherDiskDiscards();
    testAJournalWithNoOldApp();
    testASwapInPlaceNeedsAnApp();
}

void runPlaceTests(void)
{
    bothWays(runAll);
}

#endif
