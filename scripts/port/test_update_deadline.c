/* A mission's load that waited 10 seconds for a Mac's install and went on without
 * it (FORK-095 UPD-006, portUpdateLeaveStage in port_update_ui.c): the install
 * ends under the mission, this process goes on as the old build, and the next
 * start is the new build's first, counted and confirmed. The wait itself is the
 * game's, and is not compiled here; what it leaves is told to the same gate the
 * game uses. Run by test_update.sh, both ways, as test_update_bundle_swap.c is. */
#include <string.h>

#include "port_update_bundle.h"
#include "port_update_gate.h"
#include "port_update_move.h"
#include "test_update.h"
#include "test_update_dest.h"

#ifdef _WIN32

void runDeadlineTests(void)
{
}

#else

static int sGate, sLeft;

static int tellGate(int event)
{
    const int was = sGate;

    sGate = portUpdateGateNext(was, event);
    return was;
}

/* env->may_swap, as the game's. */
static int askGate(void *user)
{
    (void) user;
    return tellGate(PORT_UPDATE_GATE_ASK) == PORT_UPDATE_GATE_FRONT;
}

/* With the install in hand a mission loads. The game waits for the run to end;
 * here it has given that up by the time the first move is made. */
static void leaveDuringTheInstall(int step)
{
    if (step == PORT_UPDATE_STEP_PLANNED) {
        CHECK(tellGate(PORT_UPDATE_GATE_LEAVE) == PORT_UPDATE_GATE_SWAPPING);
        sLeft++;
    }
}

/* C's process, begun in the front end, runs an install past the deadline and
 * collects it in the mission, where nothing may be installed. */
static void installPastTheDeadline(struct Case *c)
{
    begin(c);
    c->env.may_swap = askGate;
    sGate = PORT_UPDATE_GATE_AWAY;
    sLeft = 0;
    tellGate(PORT_UPDATE_GATE_TITLE_FRAME);
    portUpdateBundleAtStep = leaveDuringTheInstall;
    CHECK(run(c, 1) == PORT_UPDATE_INSTALLED && sLeft == 1);
    portUpdateBundleAtStep = NULL;
    CHECK(tellGate(PORT_UPDATE_GATE_COLLECT) == PORT_UPDATE_GATE_SWAPPING_AWAY && !askGate(NULL));
}

/* The next start is the new build's first. */
static void nextStartIsCountedAndConfirmed(struct Case *next)
{
    next->env.build = 200;
    CHECK(recover(next) == PORT_UPDATE_RECOVER_GO_ON);
    CHECK(strcmp(next->msg, "start 1 of build 200 after its install") == 0);
    CHECK(holds(next, "Data/Updates/attempts.txt", "1\n"));
    CHECK(portUpdateConfirm(&next->env) == 200 && noTrace(next));
}

static void testASwapPastTheDeadlineIsConfirmedByTheNextStart(void)
{
    struct Case c;

    // Arrange
    freshMac(&c);

    // Act: this process, still the old build, then confirms nothing
    installPastTheDeadline(&c);
    CHECK(portUpdateConfirm(&c.env) == 0 && journalHas(&c, "\ninstalled\n") && appAt(&c, PREVIOUS, "old"));

    // Assert
    nextStartIsCountedAndConfirmed(&c);
    CHECK(installHolds(&c, "new") && playerUntouched(&c));
}

/* After the mission this copy starts the app that the move placed. */
static void testAMovePastTheDeadlineIsConfirmedByTheAppItPlaced(void)
{
    struct Move m;
    struct Case placed;

    // Arrange
    arrange(&m);

    // Act
    installPastTheDeadline(&m.c);
    CHECK(moveIs(&m, m.firstApp) && portUpdateMoveStillPlaced(&m.move));

    // Assert
    startPlaced(&m, &placed);
    nextStartIsCountedAndConfirmed(&placed);
    CHECK(appIs(m.firstApp, "new") && runningUntouched(&m));
}

static void runAll(void)
{
    testASwapPastTheDeadlineIsConfirmedByTheNextStart();
    testAMovePastTheDeadlineIsConfirmedByTheAppItPlaced();
}

void runDeadlineTests(void)
{
    bothWays(runAll);
}

#endif
