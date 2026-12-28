/* The Mac's whole app after its swap (FORK-095 UPD-006): starts counted, the
 * install confirmed or rolled back, and two copies that share Data/Updates/, one
 * of which may have to finish what the other's death left. Run by
 * test_update.sh, both ways, as test_update_bundle_swap.c is. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "test_update.h"

#ifdef _WIN32

void runBundleRecoverTests(const char *fixture)
{
    (void) fixture;
}

#else

/* B updates from A's data root, as every Mac copy of one player does. */
static void shareData(struct Case *b, const struct Case *a)
{
    freshMac(b);
    snprintf(b->dir, sizeof(b->dir), "%s", a->dir);
}

static void testBundleInstallAndConfirm(void)
{
    struct Case c;
    char line[TEST_PATH + 32];

    // Arrange
    freshMac(&c);

    // Act, Assert: installed, the old app kept, nothing else anywhere
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED);
    CHECK(installHolds(&c, "new") && appAt(&c, PREVIOUS, "old") && playerUntouched(&c));
    CHECK(!hasEntry(&c, TAG_DIR "staged") && !hasEntry(&c, TAG_DIR "Iron-Sights-macos-arm64-update.tar.gz"));
    snprintf(line, sizeof(line), "\napp=%s\n", c.bundle);
    CHECK(journalHas(&c, line));
    snprintf(line, sizeof(line), "\nprevious=%s%s\n", c.dir, PREVIOUS);
    CHECK(journalHas(&c, line) && journalHas(&c, "\ninstalled\n"));

    // The new build starts, and reaches the legal screen
    c.env.build = 200;
    CHECK(recover(&c) == 0 && strcmp(c.msg, "start 1 of build 200 after its install") == 0);
    CHECK(appAt(&c, PREVIOUS, "old"));
    CHECK(confirm(&c) == 200);
    CHECK(installHolds(&c, "new") && noTrace(&c) && playerUntouched(&c));
    CHECK(recover(&c) == 0 && c.msg[0] == '\0');
}

static void testEarlierTagIsSwept(void)
{
    struct Case c;

    // Arrange: what dead runs left, and what is not a release's folder
    freshMac(&c);
    put(&c, "Data/Updates/build-150.1-0123456789ab/staged/Iron Sights.app/Contents/Info.plist", "dead");
    put(&c, "Data/Updates/discard-3/Contents/Info.plist", "dead");
    put(&c, "Data/Updates/notes/mine.txt", "kept");

    // Act
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED && confirm(&c) == 200);

    // Assert
    CHECK(!hasEntry(&c, "Data/Updates/build-150.1-0123456789ab") && !hasEntry(&c, "Data/Updates/discard-3"));
    CHECK(!hasEntry(&c, "Data/Updates/build-200.1-0123456789ab") && holds(&c, "Data/Updates/notes/mine.txt", "kept"));
}

static int mayNotSwap(void *user)
{
    (void) user;
    return 0;
}

/* A copy's own install, never confirmed, gives way to a newer build. */
static void testNewerBuildReplacesAnUnconfirmedOne(void)
{
    static const char kept[] = "Data/Updates/build-150.1-0123456789ab/previous/Contents/Info.plist";
    struct Case c;
    struct stat st;
    char text[TEST_PATH * 2];

    // Arrange
    freshMac(&c);
    put(&c, kept, "kept");
    put(&c, "Data/Updates/attempts.txt", "2\n");
    CHECK(lstat(c.bundle, &st) == 0);
    snprintf(text, sizeof(text), "tag=build-150.1-0123456789ab\nbuild=150\napp=%s\nstaged=/x/Iron Sights.app\n"
             "old_id=1\nnew_id=%llu\nplanned\ninstalled\n", c.bundle, (unsigned long long) st.st_ino);
    put(&c, "Data/Updates/journal.txt", text);

    // Act, Assert: an install that stops before the swap leaves the other's journal
    c.env.may_swap = mayNotSwap;
    CHECK(run(&c, 1) == PORT_UPDATE_AVAILABLE && journalHas(&c, "\nbuild=150\n"));
    sVerifyRefuses = 1;
    CHECK(run(&c, 1) == PORT_UPDATE_FAILED && journalHas(&c, "\nbuild=150\n"));
    CHECK(holds(&c, "Data/Updates/attempts.txt", "2\n") && holds(&c, kept, "kept"));

    // One that swaps replaces it, and its count of starts
    sVerifyRefuses = 0;
    c.env.may_swap = NULL;
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED && installHolds(&c, "new"));
    CHECK(!hasEntry(&c, "Data/Updates/build-150.1-0123456789ab"));
    CHECK(recover(&c) == 0 && strcmp(c.msg, "start 1 of build 200 after its install") == 0);
}

/* ---- starts that never reach the legal screen ------------------------------ */

static void installAndFailTwice(struct Case *c)
{
    freshMac(c);
    CHECK(run(c, 0) == PORT_UPDATE_INSTALLED);
    c->env.build = 200;
    CHECK(recover(c) == 0 && recover(c) == 0);
    CHECK(strcmp(c->msg, "start 2 of build 200 after its install") == 0);
}

static int rolledBack(struct Case *c)
{
    c->env.build = 100;
    return undone(c) && stateOf(c).bad_build == 200 && run(c, 1) == PORT_UPDATE_UP_TO_DATE &&
           strcmp(c->msg, "skipping the rolled-back build: 200") == 0;
}

static void testBundleRollbackAfterThreeStarts(void)
{
    struct Case c;

    // Arrange
    installAndFailTwice(&c);

    // Act, Assert
    CHECK(recover(&c) == 1);
    CHECK(strcmp(c.msg, "rolled back build 200: it never reached the legal screen") == 0);
    CHECK(rolledBack(&c));
}

/* The steps a rollback takes, in order; 0 ends them. */
static const int *rollBackSteps(void)
{
    static const int exchange[] = { PORT_UPDATE_STEP_ROLLBACK_TOLD, PORT_UPDATE_STEP_UNDO_EXCHANGED,
        PORT_UPDATE_STEP_ROLLBACK_RECORDED, PORT_UPDATE_STEP_UNDO_SWEPT, 0 };
    static const int renames[] = { PORT_UPDATE_STEP_ROLLBACK_TOLD, PORT_UPDATE_STEP_UNDO_NEW_ASIDE,
        PORT_UPDATE_STEP_UNDO_OLD_BACK, PORT_UPDATE_STEP_ROLLBACK_RECORDED, PORT_UPDATE_STEP_UNDO_SWEPT, 0 };

    return portUpdateBundleNoExchange ? renames : exchange;
}

/* What is on disk after a rollback's death at STEP. */
static int rollBackLeft(const struct Case *c, int step)
{
    switch (step) {
        case PORT_UPDATE_STEP_ROLLBACK_TOLD:
            return installHolds(c, "new") && appAt(c, PREVIOUS, "old") && !hasEntry(c, STAGED_APP);
        case PORT_UPDATE_STEP_UNDO_EXCHANGED:
            return installHolds(c, "old") && appAt(c, PREVIOUS, "new") && !hasEntry(c, STAGED_APP);
        case PORT_UPDATE_STEP_UNDO_NEW_ASIDE:
            return !portUpdateExists(c->bundle) && appAt(c, PREVIOUS, "old") && appAt(c, STAGED_APP, "new");
        case PORT_UPDATE_STEP_UNDO_OLD_BACK:
            return installHolds(c, "old") && !hasEntry(c, PREVIOUS) && appAt(c, STAGED_APP, "new");
        case PORT_UPDATE_STEP_ROLLBACK_RECORDED:
            return installHolds(c, "old") && stateOf(c).bad_build == 200 && hasEntry(c, TAG_DIR);
        default:
            return installHolds(c, "old") && stateOf(c).bad_build == 200 && !hasEntry(c, TAG_DIR);
    }
}

/* A's third start, dead after STEP of its rollback. */
static void dieRollingBack(struct Case *a, int step)
{
    installAndFailTwice(a);
    portUpdateBundleDieAfter = step;
    CHECK(recover(a) == 0);
    portUpdateBundleDieAfter = 0;
    CHECK(rollBackLeft(a, step) && hasEntry(a, JOURNAL) && journalHas(a, "\ninstalled\nrolling-back /"));
}

/* Each step of a rollback leaves its journal behind; every other step is none
 * of a rollback's, which then runs to its end. */
static void testRollbackStepsAreAllTheSteps(void)
{
    const int *steps = rollBackSteps();
    int step;

    for (step = 1; step < PORT_UPDATE_STEPS; step++) {
        struct Case c;
        int listed = 0, i;

        for (i = 0; steps[i] != 0; i++) {
            listed += steps[i] == step;
        }
        installAndFailTwice(&c);
        portUpdateBundleDieAfter = step;
        recover(&c);
        portUpdateBundleDieAfter = 0;
        CHECK(hasEntry(&c, JOURNAL) == listed);
    }
}

static void testCrashWhileRollingBack(void)
{
    const int *step;

    for (step = rollBackSteps(); *step != 0; step++) {
        struct Case c;

        // Arrange
        dieRollingBack(&c, *step);
        if (!portUpdateExists(c.bundle)) {
            continue;  /* nothing here to start: the next test's case */
        }

        // Act: a restart is asked for only when the app at the path changed
        CHECK(recover(&c) == (*step == PORT_UPDATE_STEP_ROLLBACK_TOLD));

        // Assert
        CHECK(strcmp(c.msg, "rolled back build 200: it never reached the legal screen") == 0);
        CHECK(rolledBack(&c));
    }
}

/* state.txt cannot be written, a folder being in its place: the old app is back
 * at once, and the journal stays until a start can record the bad build. */
static void testRollbackIsRecordedOnceStateCanBeWritten(void)
{
    static const char unrecorded[] = "cannot record the rollback of build 200 in ";
    struct Case c, other;
    char state[TEST_PATH];
    int i;

    // Arrange
    installAndFailTwice(&c);
    CHECK(portUpdateJoin(state, sizeof(state), c.dir, "Data/Updates/state.txt") && portUpdateRemove(state));
    put(&c, "Data/Updates/state.txt/in the way", "a folder");
    shareData(&other, &c);

    // Act, Assert: rolled back, not recorded, and the journal kept
    CHECK(recover(&c) == 1 && portUpdateStartsWith(c.msg, unrecorded));
    CHECK(installHolds(&c, "old") && journalHas(&c, "\nrolling-back /"));

    // Further starts of either copy lose nothing and ask for no other restart
    c.env.build = 100;
    for (i = 0; i < PORT_UPDATE_MAX_ATTEMPTS; i++) {
        CHECK(recover(&c) == 0 && portUpdateStartsWith(c.msg, unrecorded));
        CHECK(recover(&other) == 0 && portUpdateStartsWith(other.msg, unrecorded));
        CHECK(installHolds(&c, "old") && installHolds(&other, "old") && journalHas(&c, "\nrolling-back /"));
    }

    // Once it can be written, a start finishes the rollback
    CHECK(portUpdateJoin(state, sizeof(state), c.dir, "Data/Updates/state.txt/in the way") &&
          portUpdateRemove(state));
    CHECK(portUpdateJoin(state, sizeof(state), c.dir, "Data/Updates/state.txt") && rmdir(state) == 0);
    CHECK(recover(&c) == 0);
    CHECK(strcmp(c.msg, "rolled back build 200: it never reached the legal screen") == 0);
    CHECK(rolledBack(&c));
}

/* No older app takes the place of one the player put there since. */
static void testRollbackLeavesAnotherApp(void)
{
    struct Case c, other;
    char aside[TEST_PATH];

    // Arrange
    installAndFailTwice(&c);
    freshMac(&other);
    CHECK(run(&other, 1) == PORT_UPDATE_INSTALLED);
    CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed") && portUpdateRename(c.bundle, aside));
    CHECK(portUpdateRename(other.bundle, c.bundle));

    // Act, Assert: the placed app's process, begun before that
    CHECK(portUpdateRecover(&c.env, c.msg, sizeof(c.msg)) == 0);
    CHECK(strstr(c.msg, "build 200 is not rolled back") == c.msg);
    CHECK(installHolds(&c, "new") && noTrace(&c) && stateOf(&c).bad_build == 0);
}

/* ---- two copies, one Data/Updates/ ------------------------------------------ */

static void testAnotherCopyLeavesTheJournal(void)
{
    struct Case a, b;
    int i;

    // Arrange
    freshMac(&a);
    CHECK(run(&a, 0) == PORT_UPDATE_INSTALLED);
    shareData(&b, &a);

    // Act, Assert
    for (i = 0; i < PORT_UPDATE_MAX_ATTEMPTS; i++) {
        CHECK(recover(&b) == 0 && b.msg[0] == '\0' && confirm(&b) == 0);
    }
    b.env.bundle = NULL;
    CHECK(recover(&b) == 0 && b.msg[0] == '\0' && confirm(&b) == 0);
    CHECK(!hasEntry(&a, "Data/Updates/attempts.txt") && appAt(&a, PREVIOUS, "old") && installHolds(&a, "new"));
    CHECK(recover(&a) == 0 && strcmp(a.msg, "start 1 of build 200 after its install") == 0);
}

static void testInstallWaitsForAnotherCopysConfirmation(void)
{
    struct Case a, b;

    // Arrange
    freshMac(&a);
    CHECK(run(&a, 0) == PORT_UPDATE_INSTALLED);
    shareData(&b, &a);

    // Act, Assert: A's kept app is not overwritten, and no package was fetched
    sHttpCalls = 0;
    CHECK(run(&b, 1) == PORT_UPDATE_BLOCKED && strstr(b.msg, "build 200 is not confirmed yet: ") == b.msg);
    CHECK(sHttpCalls == 2);  /* the build info and the sums */
    CHECK(installHolds(&b, "old") && appAt(&a, PREVIOUS, "old") && journalHas(&a, "\ninstalled\n"));
    CHECK(confirm(&a) == 200);
    CHECK(run(&b, 1) == PORT_UPDATE_INSTALLED && installHolds(&b, "new") && installHolds(&a, "new"));
}

/* B started while A was swapping, so its recovery did nothing; then A died. */
static void testInstallUndoesAnotherCopysDeadOne(void)
{
    const int *step;

    for (step = swapSteps(); *step != 0; step++) {
        struct Case a, b;

        // Arrange
        freshMac(&a);
        CHECK(dieAfter(&a, *step));
        shareData(&b, &a);

        // Act, Assert
        CHECK(run(&b, 1) == PORT_UPDATE_INSTALLED);
        CHECK(installHolds(&a, "old") && installHolds(&b, "new") && appAt(&b, PREVIOUS, "old"));
    }
}

/* A died in its rollback, and only another copy can be started: that one puts
 * A's old app back, and may die at any step of it too. */
static void testAnotherCopyCompletesTheRollback(void)
{
    const int *first, *second;

    for (first = rollBackSteps(); *first != 0; first++) {
        for (second = rollBackSteps(); *second != 0; second++) {
            struct Case a, b;

            // Arrange
            dieRollingBack(&a, *first);
            shareData(&b, &a);
            portUpdateBundleDieAfter = *second;
            CHECK(recover(&b) == 0);
            portUpdateBundleDieAfter = 0;

            // Act
            CHECK(recover(&b) == 0);

            // Assert
            CHECK(rolledBack(&a) && installHolds(&b, "old"));
        }
    }
}

/* The same when that copy could not take the lock at its start, and comes to
 * install: it completes the rollback first, and does not take the bad build. */
static void testInstallCompletesAnotherCopysRollback(void)
{
    const int *step;

    for (step = rollBackSteps(); *step != 0; step++) {
        struct Case a, b;

        // Arrange
        dieRollingBack(&a, *step);
        shareData(&b, &a);

        // Act
        CHECK(run(&b, 1) == PORT_UPDATE_UP_TO_DATE);

        // Assert
        CHECK(strcmp(b.msg, "skipping the rolled-back build: 200") == 0);
        CHECK(installHolds(&b, "old") && installHolds(&a, "old") && stateOf(&a).bad_build == 200);

        // With the bad build recorded already, only the sweeping was left, for the next start
        CHECK(recover(&b) == 0 && rolledBack(&a));
    }
}

/* A was put at its path by a move. B's run read the state before it completed A's
 * rollback, and writes the state at its end. */
static void testInstallKeepsAnotherCopysMoveForgotten(void)
{
    struct PortUpdateState state;
    struct Case a, b;
    char path[TEST_PATH];

    // Arrange
    dieRollingBack(&a, PORT_UPDATE_STEP_ROLLBACK_TOLD);
    shareData(&b, &a);
    state = stateOf(&a);
    snprintf(state.moved_to, sizeof(state.moved_to), "%s", a.env.bundle);
    snprintf(state.moved_from, sizeof(state.moved_from), "%s", b.env.bundle);
    CHECK(portUpdateJoin(path, sizeof(path), a.dir, "Data/Updates/state.txt") && portUpdateStateWrite(path, &state));

    // Act
    CHECK(run(&b, 1) == PORT_UPDATE_UP_TO_DATE);

    // Assert
    CHECK(stateOf(&a).moved_to[0] == '\0' && stateOf(&a).moved_from[0] == '\0');
}

/* What another process of the copy at the path leaves to its next start. */
static void testOwnRollbackWaitsForTheNextStart(void)
{
    struct Case c;

    // Arrange
    dieRollingBack(&c, PORT_UPDATE_STEP_ROLLBACK_TOLD);
    c.env.build = 100;

    // Act, Assert
    CHECK(run(&c, 1) == PORT_UPDATE_FAILED);
    CHECK(strcmp(c.msg, "the rollback of build 200 is completed at the next start") == 0);
    CHECK(rollBackLeft(&c, PORT_UPDATE_STEP_ROLLBACK_TOLD));
}

static void testRollbackWaitsForTheLock(void)
{
    struct Case c;
    int fd;

    // Arrange
    installAndFailTwice(&c);
    fd = holdLock(&c);

    // Act, Assert
    CHECK(recover(&c) == 0 && strstr(c.msg, "another copy is updating") == c.msg);
    CHECK(rollBackLeft(&c, PORT_UPDATE_STEP_ROLLBACK_TOLD) && !journalHas(&c, "rolling-back"));
    close(fd);
    CHECK(recover(&c) == 1 && rolledBack(&c));
    close(holdLock(&c));  /* it was let go */
}

/* Refused before anything moved, it is a finished install again: another copy
 * leaves it alone, and its own app may still be confirmed. */
static void testRefusedRollbackLeavesTheInstall(void)
{
    struct Case a, b;

    // Arrange
    installAndFailTwice(&a);
    shareData(&b, &a);

    // Act
    portUpdateBundleFailWith = EACCES;
    CHECK(recover(&a) == 0 && strcmp(a.msg, "cannot roll back build 200: Permission denied") == 0);
    portUpdateBundleFailWith = 0;

    // Assert
    CHECK(recover(&b) == 0 && b.msg[0] == '\0' && rollBackLeft(&a, PORT_UPDATE_STEP_ROLLBACK_TOLD));
    CHECK(stateOf(&a).bad_build == 0 && confirm(&a) == 200);
    CHECK(installHolds(&a, "new") && noTrace(&a));
}

/* ---- confirming -------------------------------------------------------------- */

/* The inode number of the app the journal placed. */
static unsigned long long placedId(const struct Case *c)
{
    struct PortUpdatePaths paths;
    struct PortUpdatePlan plan;

    if (!portUpdatePaths(&c->env, &paths) || !portUpdatePlanRead(&paths, &plan)) {
        return 0;
    }
    return plan.newId;
}

/* A second process of the old build, begun before the swap: it is at the
 * journal's path, and is not the app that was placed there. */
static void testAProcessOfTheOldAppLeavesTheInstall(void)
{
    struct Case c;
    char path[TEST_PATH];
    size_t size;
    char *before;
    int i;

    // Arrange
    freshMac(&c);
    begin(&c);
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED);
    CHECK(portUpdateJoin(path, sizeof(path), c.dir, JOURNAL));
    before = portUpdateReadFile(path, 1u << 20, &size);

    // Act, Assert: often enough for a rollback, were they counted
    for (i = 0; i < PORT_UPDATE_MAX_ATTEMPTS; i++) {
        CHECK(portUpdateRecover(&c.env, c.msg, sizeof(c.msg)) == 0 && c.msg[0] == '\0');
        CHECK(portUpdateConfirm(&c.env) == 0);
    }
    CHECK(before != NULL && holds(&c, JOURNAL, before));
    CHECK(!hasEntry(&c, "Data/Updates/attempts.txt") && installHolds(&c, "new") && appAt(&c, PREVIOUS, "old"));
    free(before);
}

static void testThePlacedAppCountsAndConfirms(void)
{
    struct Case c;

    // Arrange
    freshMac(&c);
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED);
    c.env.bundle_id = placedId(&c);

    // Act, Assert
    CHECK(portUpdateRecover(&c.env, c.msg, sizeof(c.msg)) == 0);
    CHECK(strcmp(c.msg, "start 1 of build 200 after its install") == 0);
    CHECK(portUpdateConfirm(&c.env) == 200 && noTrace(&c));
}

/* Dead with the journal removed and the kept app not. */
static void testCrashWhileConfirming(void)
{
    struct Case c;

    // Arrange
    freshMac(&c);
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED);
    portUpdateBundleDieAfter = PORT_UPDATE_STEP_CONFIRM_ENDED;
    confirm(&c);
    portUpdateBundleDieAfter = 0;
    CHECK(!hasEntry(&c, JOURNAL) && appAt(&c, PREVIOUS, "old"));

    // Act, Assert: the new app stays, however often it starts
    CHECK(recover(&c) == 0 && recover(&c) == 0 && recover(&c) == 0 && c.msg[0] == '\0');
    CHECK(installHolds(&c, "new") && appAt(&c, PREVIOUS, "old"));

    // A later install takes the orphan's place, and leaves nothing of it
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED && appAt(&c, PREVIOUS, "new"));
    CHECK(confirm(&c) == 200 && installHolds(&c, "new") && noTrace(&c));
}

/* The app at the journal's path is no longer the one it placed. */
static void testAnotherAppThereBlocksNobody(void)
{
    struct Case a, b, other;
    char aside[TEST_PATH];

    // Arrange
    freshMac(&a);
    CHECK(run(&a, 0) == PORT_UPDATE_INSTALLED);
    shareData(&b, &a);
    freshMac(&other);
    CHECK(portUpdateJoin(aside, sizeof(aside), a.dir, "trashed") && portUpdateRename(a.bundle, aside) &&
          portUpdateRename(other.bundle, a.bundle));

    // Act, Assert
    CHECK(run(&b, 1) == PORT_UPDATE_INSTALLED && installHolds(&b, "new") && appAt(&b, PREVIOUS, "old"));
    CHECK(installHolds(&a, "old"));
}

static void runAll(void)
{
    testBundleInstallAndConfirm();
    testAProcessOfTheOldAppLeavesTheInstall();
    testThePlacedAppCountsAndConfirms();
    testCrashWhileConfirming();
    testEarlierTagIsSwept();
    testNewerBuildReplacesAnUnconfirmedOne();
    testBundleRollbackAfterThreeStarts();
    testRollbackStepsAreAllTheSteps();
    testCrashWhileRollingBack();
    testRollbackIsRecordedOnceStateCanBeWritten();
    testRollbackLeavesAnotherApp();
    testRollbackWaitsForTheLock();
    testRefusedRollbackLeavesTheInstall();
    testOwnRollbackWaitsForTheNextStart();
    testAnotherCopyLeavesTheJournal();
    testInstallWaitsForAnotherCopysConfirmation();
    testInstallUndoesAnotherCopysDeadOne();
    testAnotherCopyCompletesTheRollback();
    testInstallCompletesAnotherCopysRollback();
    testInstallKeepsAnotherCopysMoveForgotten();
    testAnotherAppThereBlocksNobody();
}

void runBundleRecoverTests(const char *fixture)
{
    sFixture = fixture;
    bothWays(runAll);
}

#endif
