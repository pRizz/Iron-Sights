/* test_update_place.c's installs at another path that go wrong twice: a move is
 * refused, or a line of the journal cannot be written, and the undo is refused
 * too. The journal then stays, and a later start settles it: the install is
 * undone, tried again at the next start while the system still refuses, or
 * dropped when another app is in its place. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "test_update_place.h"

#ifndef _WIN32

/* ---- what fails, and from when on ------------------------------------------- */

#define FROM_THE_FIRST_LINE 0  /* in place of a step */
#define JOURNAL_WORKS (-1)     /* in place of a room */

static char sJournalPath[TEST_PATH];
static int sFromStep, sRoom, sRefuses;
static struct rlimit sLimitBefore;

/* The journal takes ROOM more bytes, as on a disk that is almost full: the
 * system then writes no file of this process past that size. */
static void leaveRoom(int room)
{
    struct rlimit limit = sLimitBefore;
    struct stat journal;

    limit.rlim_cur = (rlim_t) (stat(sJournalPath, &journal) == 0 ? journal.st_size : 0) + (rlim_t) room;
    CHECK(setrlimit(RLIMIT_FSIZE, &limit) == 0);
}

static void failFromStep(int step)
{
    if (step != sFromStep) {
        return;
    }
    if (sRoom != JOURNAL_WORKS) {
        leaveRoom(sRoom);
    }
    portUpdateBundleFailWith = sRefuses ? EPERM : 0;
}

/* The place, whose journal has room for ROOM more bytes from STEP on, and whose
 * moves are all refused from there on with REFUSES. All of it works again after. */
static void placeFailing(struct Case *c, const struct Case *placed, int step, int room, int refuses)
{
    void (*const before)(int) = signal(SIGXFSZ, SIG_IGN);  /* the write is to fail, not to kill */
    int refused = 1, done;

    CHECK(before != SIG_ERR && getrlimit(RLIMIT_FSIZE, &sLimitBefore) == 0);
    CHECK(portUpdateJoin(sJournalPath, sizeof(sJournalPath), c->dir, JOURNAL));
    fflush(stdout);  /* the harness's log is a file too: what place() says waits in the buffer */
    sFromStep = step;
    sRoom = room;
    sRefuses = refuses;
    portUpdateBundleAtStep = failFromStep;
    if (step == FROM_THE_FIRST_LINE) {
        leaveRoom(room);
    }
    done = place(c, placed, 0, &refused);
    portUpdateBundleAtStep = NULL;
    portUpdateBundleFailWith = 0;
    CHECK(setrlimit(RLIMIT_FSIZE, &sLimitBefore) == 0 && signal(SIGXFSZ, before) != SIG_ERR);
    CHECK(!done && !refused);  /* asked only now, since a failed check has to be written too */
}

/* ---- a refused place whose undo is refused ------------------------------------- */

/* The older app at PLACED was moved, and neither the second move nor the undo was
 * let happen; returns the older app's inode number. The exchange leaves the new
 * app there, and two renames leave none. */
static unsigned long long refuseTheUndo(struct Case *c, struct Case *placed)
{
    unsigned long long older;

    stageFor(c, placed);
    putAnotherApp(placed);
    older = portUpdateIdOf(placed->bundle);
    placeFailing(c, placed, portUpdateBundleNoExchange ? PORT_UPDATE_STEP_MOVE_NEW_TOLD : PORT_UPDATE_STEP_KEEP_TOLD,
                 JOURNAL_WORKS, 1);
    return older;
}

/* What refuseTheUndo left is all still there, with its journal. */
static int nothingIsLost(const struct Case *c, const struct Case *placed)
{
    return journalHas(c, "\nplanned\n") && !journalHas(c, "\ninstalled\n") && runningUntouched(c) &&
           (portUpdateBundleNoExchange ?
            nothingPlaced(placed) && appAt(c, PREVIOUS, "old") && appAt(c, STAGED_APP, "new") :
            installHolds(placed, "new") && appAt(c, STAGED_APP, "old") && !hasEntry(c, PREVIOUS));
}

/* The place was undone by a start: OLDER is back, or with 0 nothing is there. */
static int settled(const struct Case *c, const struct Case *placed, unsigned long long older)
{
    return portUpdateIdOf(placed->bundle) == older && noTrace(c) && runningUntouched(c) &&
           (older != 0 ? installHolds(placed, "old") : nothingPlaced(placed));
}

static void testARefusedUndoIsDoneAtTheNextStart(void)
{
    struct Case c, placed;
    unsigned long long older;

    // Arrange
    older = refuseTheUndo(&c, &placed);
    CHECK(strcmp(c.msg, "the system refused the swap: Operation not permitted") == 0);
    CHECK(nothingIsLost(&c, &placed));

    // Act: the app this process runs from is another, so no restart
    CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON);

    // Assert
    CHECK(strcmp(c.msg, "undid an interrupted install of build 200") == 0 && settled(&c, &placed, older));
}

static void testAnUndoStillRefusedIsTriedAtEachStart(void)
{
    struct Case c, placed;
    unsigned long long older;
    int i;

    // Arrange
    older = refuseTheUndo(&c, &placed);

    // Act, Assert: starts of the running copy, more than a rollback would need
    portUpdateBundleFailWith = EPERM;
    for (i = 0; i <= PORT_UPDATE_MAX_ATTEMPTS; i++) {
        CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON);
        CHECK(strcmp(c.msg, "cannot undo an interrupted install of build 200: Operation not permitted") == 0);
        CHECK(nothingIsLost(&c, &placed));
    }
    portUpdateBundleFailWith = 0;
    CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON && settled(&c, &placed, older));
}

/* The player put an app there before that start: it stays, and the journal goes. */
static void testARefusedUndoIsDroppedForAnotherApp(void)
{
    struct Case c, placed;
    char aside[TEST_PATH];
    unsigned long long theirs;

    // Arrange
    refuseTheUndo(&c, &placed);
    CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "trashed"));
    CHECK(!portUpdateExists(placed.bundle) || portUpdateRename(placed.bundle, aside));
    putAnotherApp(&placed);
    theirs = portUpdateIdOf(placed.bundle);

    // Act
    CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON);

    // Assert
    CHECK(portUpdateStartsWith(c.msg, "dropped an interrupted install of build 200: "));
    CHECK(settled(&c, &placed, theirs));
}

/* After an exchange the new app is at the path, and may be the one opened next: it
 * puts the older one back and restarts into it. */
static void testARefusedUndoIsDoneByTheAppItLeft(void)
{
    struct Case c, placed;
    unsigned long long older;

    if (portUpdateBundleNoExchange) {
        return;  /* two renames leave no app there to open */
    }

    // Arrange
    older = refuseTheUndo(&c, &placed);

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_RESTART);

    // Assert
    CHECK(settled(&c, &placed, older) && stateOf(&c).bad_build == 0);
}

/* ---- a journal that cannot be written ------------------------------------------- */

/* A place's steps that a line of the journal follows, the first line's included;
 * -1 ends them. With no OLDER app there is one move. */
static const int *stepsBeforeALine(int older)
{
    static const int empty[] = { FROM_THE_FIRST_LINE, PORT_UPDATE_STEP_PLANNED, PORT_UPDATE_STEP_NEW_MOVED, -1 };
    static const int exchange[] = { FROM_THE_FIRST_LINE, PORT_UPDATE_STEP_PLANNED, PORT_UPDATE_STEP_EXCHANGED,
        PORT_UPDATE_STEP_KEPT, -1 };
    static const int renames[] = { FROM_THE_FIRST_LINE, PORT_UPDATE_STEP_PLANNED, PORT_UPDATE_STEP_EXCHANGE_TOLD,
        PORT_UPDATE_STEP_OLD_MOVED, PORT_UPDATE_STEP_NEW_MOVED, -1 };

    return !older ? empty : portUpdateBundleNoExchange ? renames : exchange;
}

/* 1 when a move was made by STEP, so that there is something to undo. */
static int hasMoved(int step)
{
    return step == PORT_UPDATE_STEP_EXCHANGED || step == PORT_UPDATE_STEP_KEPT ||
           step == PORT_UPDATE_STEP_OLD_MOVED || step == PORT_UPDATE_STEP_NEW_MOVED;
}

/* A place into an empty folder, or over an OLDER app, whose journal fails from
 * STEP on; returns the older app's inode number. */
static unsigned long long failTheJournal(struct Case *c, struct Case *placed, int older, int step, int room,
                                         int refuses)
{
    unsigned long long there;

    stageFor(c, placed);
    if (older) {
        putAnotherApp(placed);
    }
    there = portUpdateIdOf(placed->bundle);
    placeFailing(c, placed, step, room, refuses);
    CHECK(portUpdateStartsWith(c->msg, "cannot write the journal: "));
    return there;
}

/* Its undo works, so it is undone at once and the next start finds nothing to do. */
static void testAPlaceWhoseJournalFailsIsUndoneAtOnce(void)
{
    int older;
    const int *step;

    for (older = 0; older <= 1; older++) {
        for (step = stepsBeforeALine(older); *step >= 0; step++) {
            struct Case c, placed;

            // Arrange, Act
            const unsigned long long there = failTheJournal(&c, &placed, older, *step, 0, 0);

            // Assert
            CHECK(settled(&c, &placed, there));
            CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON && c.msg[0] == '\0');
            CHECK(settled(&c, &placed, there) && stateOf(&c).no_swap[0] == '\0');
        }
    }
}

/* Its undo is refused too. The journal stays, its last line missing or cut short:
 * even all of "installed" but its line break is no finished install. */
static void testAPlaceWhoseJournalAndUndoFailIsUndoneAtTheNextStart(void)
{
    static const int rooms[] = { 0, sizeof("installed") - 1 };
    size_t i;
    int older;
    const int *step;

    for (older = 0; older <= 1; older++) {
        for (step = stepsBeforeALine(older); *step >= 0; step++) {
            for (i = 0; hasMoved(*step) && i < sizeof(rooms) / sizeof(rooms[0]); i++) {
                struct Case c, placed;

                // Arrange
                const unsigned long long there = failTheJournal(&c, &placed, older, *step, rooms[i], 1);

                CHECK(journalHas(&c, "\nplanned\n") && !journalHas(&c, "\ninstalled\n"));
                CHECK(portUpdateIdOf(placed.bundle) != there && runningUntouched(&c));

                // Act
                CHECK(recover(&c) == PORT_UPDATE_RECOVER_GO_ON);

                // Assert
                CHECK(strcmp(c.msg, "undid an interrupted install of build 200") == 0 && settled(&c, &placed, there));
            }
        }
    }
}

void runPlaceUndoTests(void)
{
    testARefusedUndoIsDoneAtTheNextStart();
    testAnUndoStillRefusedIsTriedAtEachStart();
    testARefusedUndoIsDroppedForAnotherApp();
    testARefusedUndoIsDoneByTheAppItLeft();
    testAPlaceWhoseJournalFailsIsUndoneAtOnce();
    testAPlaceWhoseJournalAndUndoFailIsUndoneAtTheNextStart();
}

#endif
