/* test_update_place.c's installs at another path that are refused: by the
 * system, by another disk, by a journal or with no app to swap. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "test_update_place.h"

#ifndef _WIN32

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

void runPlaceRefusalTests(void)
{
    testARefusedPlaceKeepsTheStagedApp();
    testAPlaceRefusedPartWayKeepsTheStagedApp();
    testAKeptAppIsNotLeftBehindByARefusal();
    testAPlaceOnAnotherDiskDiscards();
    testAJournalWithNoOldApp();
    testASwapInPlaceNeedsAnApp();
}

#endif
