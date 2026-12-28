/* The rules of the Mac updater's move (port_update_offer.c, FORK-095 UPD-007):
 * when a launch is held for it, when that launch moves the app without asking,
 * and when the Updates page's button does. Run by test_update.sh. */
#include <string.h>

#include "port_update_app.h"
#include "port_update_gate.h"
#include "port_update_offer.h"
#include "test_update.h"

#define RULES (PORT_UPDATE_REPLACE_MARKED + 1)

/* The rules a move is for, written out rather than asked of the code. */
static const int kCannotReplaceItself[RULES] = {
    [PORT_UPDATE_REPLACE_OK] = 0,         [PORT_UPDATE_REPLACE_INELIGIBLE] = 0,
    [PORT_UPDATE_REPLACE_LOCKED] = 1,     [PORT_UPDATE_REPLACE_OTHER_DISK] = 1,
    [PORT_UPDATE_REPLACE_NO_DISK] = 1,    [PORT_UPDATE_REPLACE_MARKED] = 1,
};

static void testAnInstallLaunchIsHeldForACopyThatFits(void)
{
    int rule;

    for (rule = 0; rule < RULES; rule++) {
        if (kCannotReplaceItself[rule]) {
            CHECK(portUpdateOfferHolds(PORT_UPDATE_LAUNCH_INSTALL, rule, 1) == 1);
        }
    }
}

static void testNoLaunchIsHeldWithoutADestination(void)
{
    int rule;

    for (rule = 0; rule < RULES; rule++) {
        CHECK(portUpdateOfferHolds(PORT_UPDATE_LAUNCH_INSTALL, rule, 0) == 0);
    }
}

static void testNoLaunchIsHeldForACopyThatDoesNotFit(void)
{
    int rule;

    for (rule = 0; rule < RULES; rule++) {
        if (!kCannotReplaceItself[rule]) {
            CHECK(portUpdateOfferHolds(PORT_UPDATE_LAUNCH_INSTALL, rule, 1) == 0);
        }
    }
}

/* Notify's launch checks and Off's does nothing: neither waits for a move. */
static void testOnlyAnInstallLaunchIsHeld(void)
{
    int rule;

    for (rule = 0; rule < RULES; rule++) {
        CHECK(portUpdateOfferHolds(PORT_UPDATE_LAUNCH_NONE, rule, 1) == 0);
        CHECK(portUpdateOfferHolds(PORT_UPDATE_LAUNCH_CHECK, rule, 1) == 0);
    }
}

static void testMovesOnlyWhenHeldAndABuildWasFound(void)
{
    int held, result;

    for (held = 0; held < 2; held++) {
        for (result = 0; result < PORT_UPDATE_RESULTS; result++) {
            const int wanted = held && result == PORT_UPDATE_AVAILABLE;

            CHECK(portUpdateOfferMoves(held, result, PORT_UPDATE_REPLACE_LOCKED, 1) == wanted);
        }
    }
}

static void testMovesOnlyACopyThatFitsWithADestination(void)
{
    int rule;

    for (rule = 0; rule < RULES; rule++) {
        CHECK(portUpdateOfferMoves(1, PORT_UPDATE_AVAILABLE, rule, 1) == kCannotReplaceItself[rule]);
        CHECK(portUpdateOfferMoves(1, PORT_UPDATE_AVAILABLE, rule, 0) == 0);
    }
}

static void testPageMovesForEveryCase(void)
{
    int mode, rule, bits;

    for (mode = PORT_UPDATE_OFF; mode <= PORT_UPDATE_AUTOMATIC; mode++) {
        for (rule = 0; rule < RULES; rule++) {
            for (bits = 0; bits < 8; bits++) {
                const int hasDest = bits >> 2, frontEnd = bits >> 1 & 1, watch = bits & 1;
                const int wanted = mode != PORT_UPDATE_OFF && kCannotReplaceItself[rule] && hasDest && frontEnd &&
                                   !watch;

                CHECK(portUpdateOfferPageMoves(mode, rule, hasDest, frontEnd, watch) == wanted);
            }
        }
    }
}

#define OTHER "/Applications/Iron Sights.app"
#define THIS "/Users/x/Downloads/Iron Sights.app"

static void testOtherCopyFirstWhileItsInstallIsUnconfirmed(void)
{
    CHECK(portUpdateOfferOtherFirst(PORT_UPDATE_BLOCKED, OTHER, 1, THIS) == 1);
}

/* Confirming ends the journal, so it names no app. */
static void testNoOtherCopyOnceItsInstallIsConfirmed(void)
{
    CHECK(portUpdateOfferOtherFirst(PORT_UPDATE_BLOCKED, "", 0, THIS) == 0);
}

/* Deleted before it was confirmed, it cannot be started, and its journal stays
 * until a next run finds it void. */
static void testNoOtherCopyOnceItIsDeleted(void)
{
    CHECK(portUpdateOfferOtherFirst(PORT_UPDATE_BLOCKED, OTHER, 0, THIS) == 0);
}

/* The moved copy shares the data of the one that was blocked, and its state. */
static void testNoOtherCopyInTheAppTheJournalNames(void)
{
    CHECK(portUpdateOfferOtherFirst(PORT_UPDATE_BLOCKED, OTHER, 1, OTHER) == 0);
}

static void testNoOtherCopyUnlessTheLastRunWasBlocked(void)
{
    int result;

    for (result = 0; result < PORT_UPDATE_RESULTS; result++) {
        if (result != PORT_UPDATE_BLOCKED) {
            CHECK(portUpdateOfferOtherFirst(result, OTHER, 1, THIS) == 0);
        }
    }
}

/* A move's run ends "available" only when a mission's load refused its place. */
static void testAPageMoveAMissionOvertookIsDropped(void)
{
    int result;

    for (result = 0; result < PORT_UPDATE_RESULTS; result++) {
        CHECK(portUpdateOfferDropped(1, 0, result) == (result == PORT_UPDATE_AVAILABLE));
    }
}

/* Nobody pressed for the launch's move, and no other run moves. */
static void testOnlyAPageMoveIsSaidToBeDropped(void)
{
    CHECK(portUpdateOfferDropped(1, 1, PORT_UPDATE_AVAILABLE) == 0);
    CHECK(portUpdateOfferDropped(0, 0, PORT_UPDATE_AVAILABLE) == 0);
}

static void testTheDroppedMovesTwoLines(void)
{
    CHECK(strcmp(portUpdateOfferDroppedLine(0), "Not moved: a mission began.\n") == 0);
    CHECK(strcmp(portUpdateOfferDroppedLine(1), "Try again after the mission.\n") == 0);
}

/* The watch holds 29 characters a line. */
static void testTheDroppedMovesLinesFitTheWatch(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        CHECK(strcspn(portUpdateOfferDroppedLine(i), "\n") <= 29);
    }
}

void runOfferTests(void)
{
    testAnInstallLaunchIsHeldForACopyThatFits();
    testNoLaunchIsHeldWithoutADestination();
    testNoLaunchIsHeldForACopyThatDoesNotFit();
    testOnlyAnInstallLaunchIsHeld();
    testMovesOnlyWhenHeldAndABuildWasFound();
    testMovesOnlyACopyThatFitsWithADestination();
    testPageMovesForEveryCase();
    testOtherCopyFirstWhileItsInstallIsUnconfirmed();
    testNoOtherCopyOnceItsInstallIsConfirmed();
    testNoOtherCopyOnceItIsDeleted();
    testNoOtherCopyInTheAppTheJournalNames();
    testNoOtherCopyUnlessTheLastRunWasBlocked();
    testAPageMoveAMissionOvertookIsDropped();
    testOnlyAPageMoveIsSaidToBeDropped();
    testTheDroppedMovesTwoLines();
    testTheDroppedMovesLinesFitTheWatch();
}
