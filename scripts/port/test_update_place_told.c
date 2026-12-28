/* The player is told that a placed app is removed while it is still there
 * (env->removing, FORK-095 UPD-008): macOS ends a process that asks for a message
 * box once its own app is gone. Run by test_update_place.c. */
#ifndef _WIN32

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "test_update_place.h"

static const struct Case *sPlaced;
static int sTold;        /* how often the player was told */
static int sAppWasThere; /* and the app was whole, and no rollback begun, each time */
static int sPlayerDeletes;
static int sDiskFills;

/* The journal takes no byte more, as on a full disk. */
static void fillTheDisk(void)
{
    char path[TEST_PATH];
    struct stat journal;
    struct rlimit limit;

    CHECK(portUpdateJoin(path, sizeof(path), sPlaced->dir, JOURNAL) && stat(path, &journal) == 0);
    CHECK(getrlimit(RLIMIT_FSIZE, &limit) == 0);
    limit.rlim_cur = (rlim_t) journal.st_size;
    CHECK(setrlimit(RLIMIT_FSIZE, &limit) == 0);
}

static void removing(const char *app)
{
    sTold++;
    sAppWasThere = sAppWasThere && strcmp(app, sPlaced->bundle) == 0 && installHolds(sPlaced, "new") &&
                   !journalHas(sPlaced, "\nrolling-back /");
    if (sPlayerDeletes) {
        char aside[TEST_PATH];

        CHECK(portUpdateJoin(aside, sizeof(aside), sPlaced->dir, "trashed") && portUpdateRename(app, aside));
    }
    if (sDiskFills) {
        fillTheDisk();
    }
}

/* PLACED's next start asks REMOVING. */
static void watch(struct Case *placed)
{
    placed->env.removing = removing;
    sPlaced = placed;
    sTold = 0;
    sAppWasThere = 1;
    sPlayerDeletes = 0;
    sDiskFills = 0;
}

/* PLACED has failed twice, and its next start asks REMOVING. */
static void arrangeThirdStart(struct Case *c, struct Case *placed)
{
    stageAndPlace(c, placed);
    CHECK(recover(placed) == 0 && recover(placed) == 0);
    watch(placed);
}

/* The copy that placed PLACED died before the journal's "installed", and PLACED is
 * opened next. */
static void arrangeUnfinishedPlace(struct Case *c, struct Case *placed)
{
    int refused;

    stageFor(c, placed);
    CHECK(place(c, placed, PORT_UPDATE_STEP_NEW_MOVED, &refused) == 0 && installHolds(placed, "new"));
    watch(placed);
}

static void testThePlayerIsToldBeforeTheAppIsRemoved(void)
{
    struct Case c, placed;

    // Arrange
    arrangeThirdStart(&c, &placed);

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);

    // Assert
    CHECK(sTold == 1 && sAppWasThere);
    CHECK(nothingPlaced(&placed) && stateOf(&c).bad_build == 200 && noTrace(&c));
}

/* It died with the rollback told and nothing moved, and is opened again. */
static void testThePlayerIsToldWhenTheRemovalIsCompleted(void)
{
    struct Case c, placed;

    // Arrange
    arrangeThirdStart(&c, &placed);
    portUpdateBundleDieAfter = PORT_UPDATE_STEP_ROLLBACK_TOLD;
    CHECK(recover(&placed) == 0);
    portUpdateBundleDieAfter = 0;
    sTold = 0;

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);

    // Assert
    CHECK(sTold == 1 && nothingPlaced(&placed) && noTrace(&c));
}

/* What the log then says is that nothing was removed. */
static void testARemovalRefusedAfterThePlayerWasToldIsNotClaimed(void)
{
    struct Case c, placed;

    // Arrange
    arrangeThirdStart(&c, &placed);
    portUpdateBundleFailWith = EACCES;

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GO_ON);
    portUpdateBundleFailWith = 0;

    // Assert
    CHECK(sTold == 1 && strcmp(placed.msg, "cannot roll back build 200: Permission denied") == 0);
    CHECK(installHolds(&placed, "new") && stateOf(&c).bad_build == 0);
}

/* Nothing is taken away that the journal does not say first. */
static void testARemovalTheJournalCannotRecordIsNotBegun(void)
{
    struct Case c, placed;
    struct rlimit before;
    void (*const handler)(int) = signal(SIGXFSZ, SIG_IGN);  /* the write is to fail, not to kill */
    char journal[TEST_PATH], line[TEST_PATH + 64];
    int recovery;

    // Arrange
    arrangeThirdStart(&c, &placed);
    CHECK(handler != SIG_ERR && getrlimit(RLIMIT_FSIZE, &before) == 0);
    CHECK(portUpdateJoin(journal, sizeof(journal), c.dir, JOURNAL));
    snprintf(line, sizeof(line), "cannot roll back build 200: cannot write %s", journal);
    fflush(stdout);  /* the harness's log is a file too */
    sDiskFills = 1;

    // Act
    recovery = recover(&placed);
    CHECK(setrlimit(RLIMIT_FSIZE, &before) == 0 && signal(SIGXFSZ, handler) != SIG_ERR);

    // Assert
    CHECK(recovery == PORT_UPDATE_RECOVER_GO_ON && sTold == 1 && strcmp(placed.msg, line) == 0);
    CHECK(installHolds(&placed, "new") && !journalHas(&placed, "rolling-back") && stateOf(&c).bad_build == 0);
}

/* The box may be up for minutes. The app is gone then too, and nothing is left
 * to go on as. */
static void testAnAppThePlayerDeletesMeanwhileIsGoneToo(void)
{
    struct Case c, placed;

    // Arrange
    arrangeThirdStart(&c, &placed);
    sPlayerDeletes = 1;

    // Act, Assert
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);
    CHECK(sTold == 1 && nothingPlaced(&placed) && stateOf(&c).bad_build == 200 && noTrace(&c));
}

static void testNobodyIsToldWhileTheFolderTakesNoChange(void)
{
    struct Case c, placed;
    char folder[TEST_PATH];

    if (geteuid() == 0) {
        printf("test_update: note: run as root: a folder that takes no change is not tested\n");
        return;
    }

    // Arrange
    arrangeThirdStart(&c, &placed);
    folderOf(&placed, folder);
    CHECK(chmod(folder, 0555) == 0);

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GO_ON);
    CHECK(chmod(folder, 0755) == 0);

    // Assert
    CHECK(sTold == 0 && portUpdateStartsWith(placed.msg, "cannot roll back build 200: "));
    CHECK(installHolds(&placed, "new"));
}

static void testNobodyIsToldOfAnotherAppInItsPlace(void)
{
    struct Case c, placed;
    char aside[TEST_PATH];

    // Arrange
    arrangeThirdStart(&c, &placed);
    begin(&placed);
    CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed") && portUpdateRename(placed.bundle, aside));
    putAnotherApp(&placed);

    // Act: the placed app's process, begun before that
    CHECK(portUpdateRecover(&placed.env, placed.msg, sizeof(placed.msg)) == PORT_UPDATE_RECOVER_GO_ON);

    // Assert
    CHECK(sTold == 0 && installHolds(&placed, "old"));
}

static void testNobodyIsToldWhenAnotherCopyCompletesTheRemoval(void)
{
    struct Case c, placed;

    // Arrange
    arrangeThirdStart(&c, &placed);
    portUpdateBundleDieAfter = PORT_UPDATE_STEP_ROLLBACK_TOLD;
    CHECK(recover(&placed) == 0);
    portUpdateBundleDieAfter = 0;
    sTold = 0;
    c.env.removing = removing;

    // Act
    CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON);

    // Assert
    CHECK(sTold == 0 && nothingPlaced(&placed));
}

static void testNobodyIsToldWhenAnOlderAppIsPutBack(void)
{
    struct Case c;

    // Arrange: an update in place
    freshMac(&c);
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED);
    CHECK(recover(&c) == 0 && recover(&c) == 0);
    c.env.removing = removing;
    sPlaced = &c;
    sTold = 0;

    // Act
    CHECK(recover(&c) == PORT_UPDATE_RECOVER_RESTART);

    // Assert
    CHECK(sTold == 0 && installHolds(&c, "old"));
}

/* ---- a place that its copy did not finish ------------------------------------- */

static int sNotes;
static char sNote[TEST_PATH];

static void keepNote(const char *text)
{
    sNotes++;
    snprintf(sNote, sizeof(sNote), "%s", text);
}

static void testThePlayerIsToldBeforeAnUnfinishedPlaceIsUndone(void)
{
    struct Case c, placed;

    // Arrange
    arrangeUnfinishedPlace(&c, &placed);

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);

    // Assert: undone, not rolled back, so the build is not a bad one
    CHECK(sTold == 1 && sAppWasThere);
    CHECK(nothingPlaced(&placed) && stateOf(&c).bad_build == 0 && noTrace(&c) && runningUntouched(&c));
}

static void testAnUnfinishedPlaceThatIsUndoneSaysSoInTheLog(void)
{
    struct Case c, placed;
    char folder[TEST_PATH], line[TEST_PATH + 96];

    // Arrange
    arrangeUnfinishedPlace(&c, &placed);
    placed.env.note = keepNote;
    sNotes = 0;

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);

    // Assert
    CHECK(sNotes == 1 && strcmp(sNote, "undid an interrupted install of build 200") == 0);
    folderOf(&placed, folder);
    snprintf(line, sizeof(line), "the app in %s did not start and was removed; open your other copy", folder);
    CHECK(strcmp(placed.msg, line) == 0);
}

static void testAnUnfinishedPlaceThePlayerDeletesMeanwhileIsGoneToo(void)
{
    struct Case c, placed;

    // Arrange
    arrangeUnfinishedPlace(&c, &placed);
    sPlayerDeletes = 1;

    // Act, Assert
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);
    CHECK(sTold == 1 && nothingPlaced(&placed) && noTrace(&c));
}

static void testARefusedUndoAfterThePlayerWasToldIsNotClaimed(void)
{
    struct Case c, placed;

    // Arrange
    arrangeUnfinishedPlace(&c, &placed);
    portUpdateBundleFailWith = EACCES;

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GO_ON);
    portUpdateBundleFailWith = 0;

    // Assert
    CHECK(sTold == 1 &&
          strcmp(placed.msg, "cannot undo an interrupted install of build 200: Permission denied") == 0);
    CHECK(installHolds(&placed, "new"));
}

/* That copy goes on, so nobody has lost the game they opened. */
static void testNobodyIsToldWhenAnotherCopyUndoesAnUnfinishedPlace(void)
{
    struct Case c, placed;

    // Arrange
    arrangeUnfinishedPlace(&c, &placed);
    c.env.removing = removing;

    // Act
    CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON);

    // Assert
    CHECK(sTold == 0 && nothingPlaced(&placed) && runningUntouched(&c));
    CHECK(strcmp(c.msg, "undid an interrupted install of build 200") == 0);
}

static void testNobodyIsToldOfAnotherAppInAnUnfinishedPlace(void)
{
    struct Case c, placed;
    char aside[TEST_PATH];

    // Arrange
    arrangeUnfinishedPlace(&c, &placed);
    CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed") && portUpdateRename(placed.bundle, aside));
    putAnotherApp(&placed);

    // Act: the app that is there now, not the one that was placed
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GO_ON);

    // Assert
    CHECK(sTold == 0 && installHolds(&placed, "old"));
    CHECK(portUpdateStartsWith(placed.msg, "dropped an interrupted install of build 200: "));
}

static void testNobodyIsToldWhenAnUnfinishedPlacePutsAnOlderAppBack(void)
{
    struct Case c, placed;
    int refused;

    // Arrange
    stageFor(&c, &placed);
    putAnotherApp(&placed);
    CHECK(place(&c, &placed, portUpdateBundleNoExchange ? PORT_UPDATE_STEP_NEW_MOVED : PORT_UPDATE_STEP_KEPT,
                &refused) == 0 && installHolds(&placed, "new"));
    watch(&placed);

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_RESTART);

    // Assert
    CHECK(sTold == 0 && installHolds(&placed, "old") && noTrace(&c));
    CHECK(strcmp(placed.msg, "undid an interrupted install of build 200") == 0);
}

void runPlaceToldTests(void)
{
    testThePlayerIsToldBeforeTheAppIsRemoved();
    testThePlayerIsToldWhenTheRemovalIsCompleted();
    testARemovalRefusedAfterThePlayerWasToldIsNotClaimed();
    testARemovalTheJournalCannotRecordIsNotBegun();
    testAnAppThePlayerDeletesMeanwhileIsGoneToo();
    testNobodyIsToldWhileTheFolderTakesNoChange();
    testNobodyIsToldOfAnotherAppInItsPlace();
    testNobodyIsToldWhenAnotherCopyCompletesTheRemoval();
    testNobodyIsToldWhenAnOlderAppIsPutBack();
    testThePlayerIsToldBeforeAnUnfinishedPlaceIsUndone();
    testAnUnfinishedPlaceThatIsUndoneSaysSoInTheLog();
    testAnUnfinishedPlaceThePlayerDeletesMeanwhileIsGoneToo();
    testARefusedUndoAfterThePlayerWasToldIsNotClaimed();
    testNobodyIsToldWhenAnotherCopyUndoesAnUnfinishedPlace();
    testNobodyIsToldOfAnotherAppInAnUnfinishedPlace();
    testNobodyIsToldWhenAnUnfinishedPlacePutsAnOlderAppBack();
}

#endif
