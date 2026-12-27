/* The Mac's whole app swapped, and a swap undone (FORK-095 UPD-006,
 * port_update_bundle_swap.c), against update_fixture.py's "mac swap N" installs;
 * test_update_bundle_recover.c has what follows a finished one. Every test runs with the system's exchange, where there is one,
 * and with it refused, which leaves the two renames. Run by test_update.sh. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "test_update.h"

#ifdef _WIN32

void runBundleSwapTests(const char *fixture)
{
    (void) fixture;
}

#else

int dieAfter(struct Case *c, int step)
{
    int result;

    portUpdateBundleDieAfter = step;
    result = run(c, 1);
    portUpdateBundleDieAfter = 0;
    CHECK(result == PORT_UPDATE_FAILED || result == PORT_UPDATE_INSTALLED);
    return result == PORT_UPDATE_FAILED;
}

int appAt(const struct Case *c, const char *name, const char *version)
{
    char path[TEST_PATH];

    return portUpdateJoin(path, sizeof(path), c->dir, name) && appIs(path, version);
}

int noTrace(const struct Case *c)
{
    return !hasEntry(c, "Data/Updates/build-200.1-0123456789ab") && !hasEntry(c, JOURNAL) &&
           !hasEntry(c, "Data/Updates/attempts.txt") && !hasEntry(c, "Data/Updates/cleanup.txt") &&
           !hasEntry(c, "Data/Updates/discard-1");
}

int undone(const struct Case *c)
{
    return installHolds(c, "old") && noTrace(c) && playerUntouched(c);
}

struct PortUpdateState stateOf(const struct Case *c)
{
    struct PortUpdateState state;
    char path[TEST_PATH];

    CHECK(portUpdateJoin(path, sizeof(path), c->dir, "Data/Updates/state.txt"));
    portUpdateStateRead(path, &state);
    return state;
}

int journalHas(const struct Case *c, const char *text)
{
    char path[TEST_PATH];
    size_t size;
    char *journal;
    int found;

    CHECK(portUpdateJoin(path, sizeof(path), c->dir, JOURNAL));
    journal = portUpdateReadFile(path, 1u << 20, &size);
    found = journal != NULL && strstr(journal, text) != NULL;
    free(journal);
    return found;
}

/* ---- installing ----------------------------------------------------------- */

static int sMaySwap;

static int maySwap(void *user)
{
    (void) user;
    return sMaySwap;
}

static void testNoSwapOutsideTheFrontEnd(void)
{
    struct Case c;
    struct PortUpdateState state;

    // Arrange: a check the day before
    freshMac(&c);
    c.env.check_only = 1;
    CHECK(run(&c, 0) == PORT_UPDATE_AVAILABLE);
    c.env.check_only = 0;
    c.env.now += 24 * 3600;
    c.env.may_swap = maySwap;
    sMaySwap = 0;

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_AVAILABLE && strcmp(c.msg, "build 200 waits for the next launch") == 0);
    state = stateOf(&c);
    CHECK(state.last_check == c.env.now - 24 * 3600 && state.outcome == PORT_UPDATE_AVAILABLE);
    CHECK(undone(&c));

    // The next launch is due at once
    sMaySwap = 1;
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED && installHolds(&c, "new"));
}

/* ---- dying ---------------------------------------------------------------- */

const int *swapSteps(void)
{
    static const int exchange[] = { PORT_UPDATE_STEP_PLANNED, PORT_UPDATE_STEP_EXCHANGE_TOLD,
        PORT_UPDATE_STEP_EXCHANGED, PORT_UPDATE_STEP_KEEP_TOLD, PORT_UPDATE_STEP_KEPT, 0 };
    static const int renames[] = { PORT_UPDATE_STEP_PLANNED, PORT_UPDATE_STEP_EXCHANGE_TOLD,
        PORT_UPDATE_STEP_MOVE_OLD_TOLD, PORT_UPDATE_STEP_OLD_MOVED, PORT_UPDATE_STEP_MOVE_NEW_TOLD,
        PORT_UPDATE_STEP_NEW_MOVED, 0 };

    return portUpdateBundleNoExchange ? renames : exchange;
}

/* 1 when the old app has left the install's path by STEP. */
static int oldIsAway(int step)
{
    return step != PORT_UPDATE_STEP_PLANNED && step != PORT_UPDATE_STEP_EXCHANGE_TOLD &&
           step != PORT_UPDATE_STEP_MOVE_OLD_TOLD;
}

/* What is on disk after a death at STEP, so that no step stands for another. */
static int diskIsAsAfter(const struct Case *c, int step)
{
    switch (step) {
        case PORT_UPDATE_STEP_EXCHANGED:
        case PORT_UPDATE_STEP_KEEP_TOLD:
            return installHolds(c, "new") && appAt(c, STAGED_APP, "old") && !hasEntry(c, PREVIOUS);
        case PORT_UPDATE_STEP_KEPT:
        case PORT_UPDATE_STEP_NEW_MOVED:
            return installHolds(c, "new") && appAt(c, PREVIOUS, "old") && !hasEntry(c, STAGED_APP);
        case PORT_UPDATE_STEP_OLD_MOVED:
        case PORT_UPDATE_STEP_MOVE_NEW_TOLD:
            return !portUpdateExists(c->bundle) && appAt(c, PREVIOUS, "old") && appAt(c, STAGED_APP, "new");
        default:
            return installHolds(c, "old") && appAt(c, STAGED_APP, "new") && !hasEntry(c, PREVIOUS);
    }
}

static void testBundleCrashPoints(void)
{
    const int *step;

    for (step = swapSteps(); *step != 0; step++) {
        struct Case c;

        // Arrange
        freshMac(&c);
        CHECK(dieAfter(&c, *step) && hasEntry(&c, JOURNAL) && !journalHas(&c, "\ninstalled\n"));
        if (portUpdateExists(c.bundle)) {  /* another process of this copy leaves it alone */
            CHECK(run(&c, 1) == PORT_UPDATE_FAILED && strstr(c.msg, "is undone at the next start") != NULL);
        }
        CHECK(diskIsAsAfter(&c, *step));

        // Act: a restart is asked for only when the app at the path changed
        CHECK(recover(&c) == oldIsAway(*step));

        // Assert
        CHECK(strcmp(c.msg, "undid an interrupted install of build 200") == 0);
        CHECK(undone(&c));
        CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED && installHolds(&c, "new"));
    }
}

/* The loop above misses no step: a run told to die at any other installs. */
static void testCrashPointsAreAllTheSteps(void)
{
    const int *steps = swapSteps();
    int step;

    for (step = 1; step < PORT_UPDATE_STEPS; step++) {
        struct Case c;
        int listed = 0, i;

        for (i = 0; steps[i] != 0; i++) {
            listed += steps[i] == step;
        }
        freshMac(&c);
        CHECK(dieAfter(&c, step) == listed);
    }
}

/* The undo itself is killed at each of its steps, after each of the swap's; and
 * with REFUSED the exchange that made the swap is refused to the undo. Returns
 * the undo's steps that were reached. */
static int crashUndoing(int refused)
{
    const int *step;
    int undo, reached = 0;

    for (step = swapSteps(); *step != 0; step++) {
        for (undo = PORT_UPDATE_STEP_UNDO_EXCHANGED; undo < PORT_UPDATE_STEPS; undo++) {
            struct Case c;

            // Arrange
            freshMac(&c);
            CHECK(dieAfter(&c, *step));
            portUpdateBundleNoExchange += refused;
            portUpdateBundleDieAfter = undo;
            recover(&c);
            portUpdateBundleDieAfter = 0;
            reached |= hasEntry(&c, JOURNAL) ? 1 << undo : 0;

            // Act
            recover(&c);
            portUpdateBundleNoExchange -= refused;

            // Assert
            CHECK(undone(&c));
        }
    }
    return reached;
}

static void testCrashWhileUndoing(void)
{
    const int exchanged = 1 << PORT_UPDATE_STEP_UNDO_EXCHANGED, gathered = 1 << PORT_UPDATE_STEP_UNDO_GATHERED,
              renamed = 1 << PORT_UPDATE_STEP_UNDO_NEW_ASIDE | 1 << PORT_UPDATE_STEP_UNDO_OLD_BACK,
              swept = 1 << PORT_UPDATE_STEP_UNDO_SWEPT;

    if (portUpdateBundleNoExchange) {
        CHECK(crashUndoing(0) == (renamed | swept));
        return;
    }
    CHECK(crashUndoing(0) == (exchanged | swept));
    CHECK(crashUndoing(1) == (gathered | renamed | swept));
}

/* A disk restored from a backup numbers its files anew: whatever the journal's
 * numbers say, a whole app is left at the install's path. */
static void testNumbersThatChanged(void)
{
    const int *step;

    for (step = swapSteps(); *step != 0; step++) {
        struct Case c;
        char text[TEST_PATH * 4];
        const int newThere = *step == PORT_UPDATE_STEP_EXCHANGED || *step == PORT_UPDATE_STEP_KEEP_TOLD ||
                             *step == PORT_UPDATE_STEP_KEPT || *step == PORT_UPDATE_STEP_NEW_MOVED;

        // Arrange
        freshMac(&c);
        CHECK(dieAfter(&c, *step));
        snprintf(text, sizeof(text), "tag=build-200.1-0123456789ab\nbuild=200\napp=%s\nstaged=%s%s\n"
                 "old_id=1\nnew_id=2\nplanned\n", c.bundle, c.dir, STAGED_APP);
        put(&c, JOURNAL, text);

        // Act
        recover(&c);

        // Assert
        CHECK(installHolds(&c, newThere ? "new" : "old") && noTrace(&c));
    }
}

/* A journal cut short holds no move: they start after all of it is written. */
static void testJournalCutShort(void)
{
    static const char *const cut[] = { "", "tag=build-200.1-0123456789ab\n",
        "tag=build-200.1-0123456789ab\nbuild=200\napp=/nowhere/Iron Sights.app\nstaged=/nowhere/x\nold_id=1\n" };
    size_t i;

    for (i = 0; i < sizeof(cut) / sizeof(cut[0]); i++) {
        struct Case c;

        // Arrange
        freshMac(&c);
        put(&c, JOURNAL, cut[i]);
        if (i > 0) {
            put(&c, STAGED_APP "/Contents/Info.plist", "left");
        }

        // Act, Assert
        CHECK(recover(&c) == 0 && undone(&c));
    }
}

/* The player found no app and put a fresh one there before starting it. */
static void testAppThePlayerPutThereStays(void)
{
    struct Case c, other;

    // Arrange: dead between the two renames, or just after an exchange
    freshMac(&c);
    CHECK(dieAfter(&c, portUpdateBundleNoExchange ? PORT_UPDATE_STEP_OLD_MOVED : PORT_UPDATE_STEP_EXCHANGED));
    freshMac(&other);
    CHECK(run(&other, 1) == PORT_UPDATE_INSTALLED);  /* a new app that no journal of c's names */
    if (portUpdateExists(c.bundle)) {
        char aside[TEST_PATH];

        CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed") && portUpdateRename(c.bundle, aside));
    }
    CHECK(portUpdateRename(other.bundle, c.bundle));

    // Act, Assert
    CHECK(recover(&c) == 0 && strstr(c.msg, "dropped an interrupted install of build 200") == c.msg);
    CHECK(installHolds(&c, "new") && noTrace(&c));
}

static void testUndoThatFailsKeepsEverything(void)
{
    struct Case c;

    // Arrange
    freshMac(&c);
    CHECK(dieAfter(&c, portUpdateBundleNoExchange ? PORT_UPDATE_STEP_NEW_MOVED : PORT_UPDATE_STEP_KEPT));

    // Act, Assert: nothing is lost, and the next start tries again
    portUpdateBundleFailWith = EACCES;
    CHECK(recover(&c) == 0 && strstr(c.msg, "cannot undo an interrupted install of build 200: ") == c.msg);
    portUpdateBundleFailWith = 0;
    CHECK(installHolds(&c, "new") && appAt(&c, PREVIOUS, "old") && hasEntry(&c, JOURNAL));
    CHECK(recover(&c) == 1 && undone(&c));
}

static void testRecoveryWaitsForTheLock(void)
{
    struct Case c;
    int fd;
    const int step = portUpdateBundleNoExchange ? PORT_UPDATE_STEP_OLD_MOVED : PORT_UPDATE_STEP_EXCHANGED;

    // Arrange
    freshMac(&c);
    CHECK(dieAfter(&c, step));
    fd = holdLock(&c);

    // Act, Assert
    CHECK(recover(&c) == 0 && c.msg[0] == '\0' && diskIsAsAfter(&c, step) && hasEntry(&c, JOURNAL));
    close(fd);
    CHECK(recover(&c) == 1 && undone(&c));
    fd = holdLock(&c);  /* it was let go */
    close(fd);
}

/* ---- refusals --------------------------------------------------------------- */

static void testRefusedSwapMarksTheCopy(void)
{
    struct Case c;
    char apps[TEST_PATH];
    const int root = geteuid() == 0;

    // Arrange: root may write in a read-only folder, so there the move is made to fail
    freshMac(&c);
    snprintf(apps, sizeof(apps), "%s", c.bundle);
    *strrchr(apps, '/') = '\0';
    CHECK(chmod(apps, 0555) == 0);
    portUpdateBundleFailWith = root ? EACCES : 0;

    // Act
    CHECK(run(&c, 0) == PORT_UPDATE_FAILED);

    // Assert
    portUpdateBundleFailWith = 0;
    CHECK(chmod(apps, 0755) == 0);
    CHECK(strcmp(c.msg, "the system refused the swap: Permission denied") == 0);
    CHECK(undone(&c) && strcmp(stateOf(&c).no_swap, c.bundle) == 0);

    // The mark outlives a check, and goes once a swap of this copy succeeds
    c.env.check_only = 1;
    CHECK(run(&c, 1) == PORT_UPDATE_AVAILABLE && strcmp(stateOf(&c).no_swap, c.bundle) == 0);
    c.env.check_only = 0;
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED && stateOf(&c).no_swap[0] == '\0');
}

/* The system refuses the swap's second move, with the first one made. */
static void testRefusalPartWayIsUndone(void)
{
    struct Case c;
    char locked[TEST_PATH];

    // Arrange: a folder that gives up no entry, or takes none, made so after the staging
    if (geteuid() == 0) {
        printf("test_update: note: run as root: a refusal part-way through a swap is not tested\n");
        return;
    }
    freshMac(&c);
    sVerifyLocks = portUpdateBundleNoExchange ? "/.." : "/../..";

    // Act: the old app moved and the new one refused, or the two exchanged and the old one's keeping refused
    CHECK(run(&c, 0) == PORT_UPDATE_FAILED);

    // Assert
    sVerifyLocks = NULL;
    CHECK(strcmp(c.msg, "the system refused the swap: Permission denied") == 0);
    CHECK(installHolds(&c, "old") && playerUntouched(&c) && !hasEntry(&c, JOURNAL) && !hasEntry(&c, TAG_DIR));
    CHECK(strcmp(stateOf(&c).no_swap, c.bundle) == 0);

    // What the locked folder kept from being deleted goes at a later start
    CHECK(portUpdateJoin(locked, sizeof(locked), c.dir, portUpdateBundleNoExchange ?
                         "Data/Updates/discard-1/staged" : "Data/Updates/discard-1") && chmod(locked, 0755) == 0);
    CHECK(recover(&c) == 0 && undone(&c));
}

/* Neither app is where the undo looks for the old one: the new one is better
 * than none. */
static void testLastAppIsNotDeleted(void)
{
    struct Case c;
    char previous[TEST_PATH], aside[TEST_PATH];

    // Arrange: dead with the old app kept, which is then lost, and nothing at the path
    freshMac(&c);
    CHECK(portUpdateJoin(previous, sizeof(previous), c.dir, PREVIOUS) &&
          portUpdateJoin(aside, sizeof(aside), c.dir, "lost"));
    if (portUpdateBundleNoExchange) {
        CHECK(dieAfter(&c, PORT_UPDATE_STEP_OLD_MOVED) && portUpdateRename(previous, aside));
    } else {
        CHECK(dieAfter(&c, PORT_UPDATE_STEP_PLANNED) && portUpdateRename(c.bundle, aside));
    }

    // Act, Assert: not while the move is refused, and then
    portUpdateBundleFailWith = EACCES;
    CHECK(recover(&c) == 0 && appAt(&c, STAGED_APP, "new") && hasEntry(&c, JOURNAL));
    portUpdateBundleFailWith = 0;
    CHECK(recover(&c) == 0 && installHolds(&c, "new") && noTrace(&c));
}

/* As above, but the staged app is not the one the journal names, whose signature
 * was checked: it never goes to the install's path. */
static void testAnAppTheJournalDoesNotNameStaysStaged(void)
{
    struct Case c;
    char previous[TEST_PATH], staged[TEST_PATH], lost[TEST_PATH], aside[TEST_PATH];

    // Arrange: dead with nothing at the path and no kept app, then another app staged
    freshMac(&c);
    CHECK(portUpdateJoin(previous, sizeof(previous), c.dir, PREVIOUS) &&
          portUpdateJoin(staged, sizeof(staged), c.dir, STAGED_APP) &&
          portUpdateJoin(lost, sizeof(lost), c.dir, "lost") && portUpdateJoin(aside, sizeof(aside), c.dir, "aside"));
    if (portUpdateBundleNoExchange) {
        CHECK(dieAfter(&c, PORT_UPDATE_STEP_OLD_MOVED) && portUpdateRename(previous, lost));
    } else {
        CHECK(dieAfter(&c, PORT_UPDATE_STEP_PLANNED) && portUpdateRename(c.bundle, lost));
    }
    CHECK(portUpdateRename(staged, aside));  /* not deleted, so that its number is not used again */
    put(&c, STAGED_APP "/Contents/Info.plist", "another");

    // Act
    CHECK(recover(&c) == 0);

    // Assert
    CHECK(strstr(c.msg, "cannot undo an interrupted install of build 200: ") == c.msg);
    CHECK(!portUpdateExists(c.bundle) && holds(&c, STAGED_APP "/Contents/Info.plist", "another"));
    CHECK(hasEntry(&c, JOURNAL));
}

/* A path the journal's lines cannot hold: nothing moves. */
static void testDataRootWithALineBreak(void)
{
    struct Case c;
    char to[TEST_PATH];

    // Arrange
    freshMac(&c);
    snprintf(to, sizeof(to), "%.*s Two\nLines/", (int) strlen(c.dir) - 1, c.dir);
    CHECK(portUpdateRename(c.dir, to));
    snprintf(c.dir, sizeof(c.dir), "%.*s", (int) sizeof(c.dir) - 1, to);

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_FAILED && strstr(c.msg, "cannot write the journal") == c.msg);
    CHECK(undone(&c));
}

static void testAppNameEndingInABlank(void)
{
    struct Case c;
    char to[TEST_PATH];

    // Arrange
    freshMac(&c);
    snprintf(to, sizeof(to), "%.*s ", (int) sizeof(to) - 2, c.bundle);
    CHECK(portUpdateRename(c.bundle, to));
    snprintf(c.bundle, sizeof(c.bundle), "%s", to);

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_FAILED && strstr(c.msg, "cannot write the journal") == c.msg);
    CHECK(undone(&c));
}

static void testOtherDiskIsRefused(void)
{
    struct Case c;

    // Arrange
    freshMac(&c);
    portUpdateBundleFailWith = EXDEV;

    // Act
    CHECK(run(&c, 0) == PORT_UPDATE_FAILED);

    // Assert
    portUpdateBundleFailWith = 0;
    CHECK(strcmp(c.msg, "the app is on another disk than its data") == 0);
    CHECK(undone(&c) && stateOf(&c).no_swap[0] == '\0');
}

static void testJournalThatCannotBeWritten(void)
{
    struct Case c;

    // Arrange: a folder with a file in it where the journal goes
    freshMac(&c);
    put(&c, JOURNAL "/keep", "");

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_FAILED && installHolds(&c, "old") && playerUntouched(&c));
    CHECK(stateOf(&c).no_swap[0] == '\0');
}

static void runAll(void)
{
    testNoSwapOutsideTheFrontEnd();
    testBundleCrashPoints();
    testCrashPointsAreAllTheSteps();
    testCrashWhileUndoing();
    testNumbersThatChanged();
    testJournalCutShort();
    testAppThePlayerPutThereStays();
    testUndoThatFailsKeepsEverything();
    testRecoveryWaitsForTheLock();
    testRefusedSwapMarksTheCopy();
    testRefusalPartWayIsUndone();
    testLastAppIsNotDeleted();
    testAnAppTheJournalDoesNotNameStaysStaged();
    testDataRootWithALineBreak();
    testAppNameEndingInABlank();
    testOtherDiskIsRefused();
    testJournalThatCannotBeWritten();
}

void bothWays(void (*tests)(void))
{
#ifdef __APPLE__
    portUpdateBundleNoExchange = 0;
    tests();
#endif
    portUpdateBundleNoExchange = 1;
    tests();
    portUpdateBundleNoExchange = 0;
}

void runBundleSwapTests(const char *fixture)
{
    sFixture = fixture;
#ifdef __APPLE__
    printf("test_update: note: a bundle's swap: the exchange, then the two renames\n");
#else
    printf("test_update: note: a bundle's swap: the two renames only (this system has no exchange)\n");
#endif
    bothWays(runAll);
}

#endif
