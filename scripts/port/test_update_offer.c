/* The rules of the Mac updater's question (port_update_offer.c, FORK-095
 * UPD-007): when a launch is held for it, when it is asked, what an answer is,
 * and when the Updates page's button moves the app. Run by test_update.sh. */
#include <string.h>

#include "port_update_app.h"
#include "port_update_gate.h"
#include "port_update_offer.h"
#include "test_update.h"

#define RULES (PORT_UPDATE_REPLACE_MARKED + 1)
#define R_BUTTON 0x0010

/* The rules a move is for, written out rather than asked of the code. */
static const int kCannotReplaceItself[RULES] = {
    [PORT_UPDATE_REPLACE_OK] = 0,         [PORT_UPDATE_REPLACE_INELIGIBLE] = 0,
    [PORT_UPDATE_REPLACE_LOCKED] = 1,     [PORT_UPDATE_REPLACE_OTHER_DISK] = 1,
    [PORT_UPDATE_REPLACE_NO_DISK] = 1,    [PORT_UPDATE_REPLACE_MARKED] = 1,
};

static void testHoldsForEveryLaunch(void)
{
    int launch, rule, bits;

    for (launch = PORT_UPDATE_LAUNCH_NONE; launch <= PORT_UPDATE_LAUNCH_INSTALL; launch++) {
        for (rule = 0; rule < RULES; rule++) {
            for (bits = 0; bits < 4; bits++) {
                const int hasDest = bits >> 1, declined = bits & 1;
                const int wanted = launch == PORT_UPDATE_LAUNCH_INSTALL && kCannotReplaceItself[rule] && hasDest &&
                                   !declined;

                CHECK(portUpdateOfferHolds(launch, rule, hasDest, declined) == wanted);
            }
        }
    }
}

static void testAsksForEveryResult(void)
{
    int result, rule, bits;

    for (result = 0; result < PORT_UPDATE_RESULTS; result++) {
        for (rule = 0; rule < RULES; rule++) {
            for (bits = 0; bits < 8; bits++) {
                const int held = bits >> 2, hasDest = bits >> 1 & 1, declined = bits & 1;
                const int wanted = held && result == PORT_UPDATE_AVAILABLE && kCannotReplaceItself[rule] && hasDest &&
                                   !declined;

                CHECK(portUpdateOfferAsks(held, result, rule, hasDest, declined) == wanted);
            }
        }
    }
}

static void testNothingCountsBeforeTheSettleTime(void)
{
    unsigned buttons;

    for (buttons = 0; buttons <= 0xFFFF; buttons++) {
        CHECK(portUpdateOfferAnswer(buttons, 0) == PORT_UPDATE_ANSWER_NONE);
        CHECK(portUpdateOfferAnswer(buttons, 29) == PORT_UPDATE_ANSWER_NONE);
    }
}

static void testEachButtonsAnswer(void)
{
    static const struct { unsigned buttons; int answer; } cases[] = {
        { PORT_UPDATE_OFFER_A, PORT_UPDATE_ANSWER_YES },
        { PORT_UPDATE_OFFER_Z, PORT_UPDATE_ANSWER_YES },
        { PORT_UPDATE_OFFER_START, PORT_UPDATE_ANSWER_YES },
        { PORT_UPDATE_OFFER_B, PORT_UPDATE_ANSWER_NO },
        { PORT_UPDATE_OFFER_B | R_BUTTON, PORT_UPDATE_ANSWER_NO },  /* a right click */
        { PORT_UPDATE_OFFER_B | PORT_UPDATE_OFFER_A, PORT_UPDATE_ANSWER_NO },
        { R_BUTTON, PORT_UPDATE_ANSWER_NONE },
        { 0, PORT_UPDATE_ANSWER_NONE },
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        CHECK(portUpdateOfferAnswer(cases[i].buttons, 30) == cases[i].answer);
        CHECK(portUpdateOfferAnswer(cases[i].buttons, 3000) == cases[i].answer);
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

static int acceptIs(const char *bound, const char *wanted)
{
    char name[40];

    portUpdateOfferAcceptKeys(name, sizeof(name), bound);
    return strcmp(name, wanted) == 0;
}

static void testAcceptNamesTheKeyThatIsBound(void)
{
    CHECK(acceptIs("Return", "Enter or click"));
    CHECK(acceptIs("Return,P", "Enter or click"));
    CHECK(acceptIs("P,Return", "P or click"));
    CHECK(acceptIs("Keypad Enter", "Keypad Enter or click"));
    CHECK(acceptIs("(unbound)", "Click"));
    CHECK(acceptIs("", "Click"));
}

void runOfferTests(void)
{
    testHoldsForEveryLaunch();
    testAsksForEveryResult();
    testNothingCountsBeforeTheSettleTime();
    testEachButtonsAnswer();
    testPageMovesForEveryCase();
    testAcceptNamesTheKeyThatIsBound();
}
