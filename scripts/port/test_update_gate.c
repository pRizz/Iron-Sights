/* The Mac updater's pure rules (port_update_gate.c, FORK-095 UPD-006): every
 * state of the handshake with every event, both orders of its race, and every
 * answer about replacing this copy. Run by test_update.sh. */
#include <string.h>

#include "port_update_gate.h"
#include "test_update.h"

#define AWAY PORT_UPDATE_GATE_AWAY
#define FRONT PORT_UPDATE_GATE_FRONT
#define SWAPPING PORT_UPDATE_GATE_SWAPPING
#define SWAPPING_AWAY PORT_UPDATE_GATE_SWAPPING_AWAY

static void testEveryStateWithEveryEvent(void)
{
    static const int next[PORT_UPDATE_GATES][PORT_UPDATE_GATE_EVENTS] = {
        /*                  title frame  ask            leave          collect */
        [AWAY]          = { FRONT,       AWAY,          AWAY,          AWAY },
        [FRONT]         = { FRONT,       SWAPPING,      AWAY,          FRONT },
        [SWAPPING]      = { SWAPPING,    SWAPPING,      SWAPPING_AWAY, FRONT },
        [SWAPPING_AWAY] = { SWAPPING,    SWAPPING_AWAY, SWAPPING_AWAY, AWAY },
    };
    int state, event;

    for (state = 0; state < PORT_UPDATE_GATES; state++) {
        for (event = 0; event < PORT_UPDATE_GATE_EVENTS; event++) {
            CHECK(portUpdateGateNext(state, event) == next[state][event]);
        }
    }
}

static void testWorkerFirst(void)
{
    // Arrange
    int state = portUpdateGateNext(AWAY, PORT_UPDATE_GATE_TITLE_FRAME);

    // Act: the swap is granted, so the game finds it and waits
    state = portUpdateGateNext(state, PORT_UPDATE_GATE_ASK);
    CHECK(state == SWAPPING);
    state = portUpdateGateNext(state, PORT_UPDATE_GATE_LEAVE);
    CHECK(state == SWAPPING_AWAY);

    // Assert: a swap that failed lets the mission load, and grants nothing there
    state = portUpdateGateNext(state, PORT_UPDATE_GATE_COLLECT);
    CHECK(state == AWAY && portUpdateGateNext(state, PORT_UPDATE_GATE_ASK) == AWAY);
}

static void testGameFirst(void)
{
    // Arrange
    int state = portUpdateGateNext(AWAY, PORT_UPDATE_GATE_TITLE_FRAME);

    // Act: the game leaves, so the worker is refused and its run is collected
    state = portUpdateGateNext(state, PORT_UPDATE_GATE_LEAVE);
    state = portUpdateGateNext(state, PORT_UPDATE_GATE_ASK);
    CHECK(state == AWAY);
    state = portUpdateGateNext(state, PORT_UPDATE_GATE_COLLECT);

    // Assert: granted again only once the front end is back
    CHECK(state == AWAY);
    state = portUpdateGateNext(state, PORT_UPDATE_GATE_TITLE_FRAME);
    CHECK(portUpdateGateNext(state, PORT_UPDATE_GATE_ASK) == SWAPPING);
}

static void testReplaceRuleForEveryAnswer(void)
{
    int bits;

    for (bits = 0; bits < 16; bits++) {
        const int eligible = bits >> 3 & 1, replaceable = bits >> 2 & 1, sameDisk = bits >> 1 & 1, marked = bits & 1;
        const int rule = portUpdateReplaceRule(eligible, replaceable, sameDisk, marked);
        const char *reason = portUpdateReplaceReason(rule);

        CHECK(rule == (bits < 8 ? PORT_UPDATE_REPLACE_INELIGIBLE : bits < 12 ? PORT_UPDATE_REPLACE_LOCKED :
                       bits < 14 ? PORT_UPDATE_REPLACE_OTHER_DISK : bits == 15 ? PORT_UPDATE_REPLACE_MARKED :
                       PORT_UPDATE_REPLACE_OK));
        CHECK((reason == NULL) == (bits < 8 || bits == 14));
        CHECK(portUpdateLaunchMayInstall(rule, 0) == (bits == 14));
        CHECK(portUpdateLaunchMayInstall(rule, 1) == (bits >= 14));
    }
}

static void testReasonsAreTheNotesWords(void)
{
    CHECK(strcmp(portUpdateReplaceReason(PORT_UPDATE_REPLACE_LOCKED), "its folder cannot be written") == 0);
    CHECK(strcmp(portUpdateReplaceReason(PORT_UPDATE_REPLACE_OTHER_DISK),
                 "the app is on another disk than its data") == 0);
    CHECK(strcmp(portUpdateReplaceReason(PORT_UPDATE_REPLACE_MARKED), "the system refused an earlier swap") == 0);
}

static void testADiskThatCannotBeRead(void)
{
    // Act
    const int unread = portUpdateReplaceRule(1, 1, -1, 0);
    const int other = portUpdateReplaceRule(1, 1, 0, 0);
    const char *reason = portUpdateReplaceReason(unread);

    // Assert: it has its own reason, comes before the mark, and no force passes it
    CHECK(unread == PORT_UPDATE_REPLACE_NO_DISK && other == PORT_UPDATE_REPLACE_OTHER_DISK);
    CHECK(reason != NULL && strcmp(reason, "its disk cannot be read") == 0);
    CHECK(portUpdateReplaceRule(1, 1, -1, 1) == PORT_UPDATE_REPLACE_NO_DISK);
    CHECK(!portUpdateLaunchMayInstall(unread, 0) && !portUpdateLaunchMayInstall(unread, 1));
}

void runGateTests(void)
{
    testEveryStateWithEveryEvent();
    testWorkerFirst();
    testGameFirst();
    testReplaceRuleForEveryAnswer();
    testReasonsAreTheNotesWords();
    testADiskThatCannotBeRead();
}
