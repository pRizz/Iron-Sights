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
        { PORT_UPDATE_OFFER_B, PORT_UPDATE_ANSWER_NEVER },
        { PORT_UPDATE_OFFER_B | R_BUTTON, PORT_UPDATE_ANSWER_NEVER },  /* a right click */
        { PORT_UPDATE_OFFER_B | PORT_UPDATE_OFFER_A, PORT_UPDATE_ANSWER_NEVER },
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

static int textIs(const char *text, const char *wanted)
{
    return text != NULL && strcmp(text, wanted) == 0;
}

static void testTheAnswersAreThreeAndLaterIsLit(void)
{
    /* Arrange */
    static const char *const wanted[PORT_UPDATE_OFFER_ANSWERS] = {
        "Move and Update\n", "Later\n", "Don't Ask Again\n",
    };
    int i;

    /* Act, Assert */
    for (i = 0; i < PORT_UPDATE_OFFER_ANSWERS; i++) {
        CHECK(textIs(portUpdateOfferAnswerText(i), wanted[i]));
    }
    CHECK(portUpdateOfferAnswerText(-1) == NULL);
    CHECK(portUpdateOfferAnswerText(3) == NULL);
    CHECK(PORT_UPDATE_OFFER_ANSWERS == 3);
    CHECK(PORT_UPDATE_OFFER_LIT == 1);
}

static void testTheQuestionNamesTheBuild(void)
{
    /* Arrange */
    char whole[160], cut[9];

    memset(cut, 'x', sizeof(cut));

    /* Act */
    portUpdateOfferQuestion(whole, sizeof(whole), 452);
    portUpdateOfferQuestion(cut, sizeof(cut) - 1, 452);

    /* Assert */
    CHECK(textIs(whole, "Build 452 is out. This copy cannot\nupdate itself where it is.\n"
                        "Move it to Applications and update?\n"));
    CHECK(textIs(cut, "Build 4"));
    CHECK(cut[8] == 'x');
}

static void testEveryPickHasItsAnswer(void)
{
    static const struct { int pick, answer; } cases[] = {
        { 0, PORT_UPDATE_ANSWER_YES },   { 1, PORT_UPDATE_ANSWER_LATER },
        { 2, PORT_UPDATE_ANSWER_NEVER }, { -1, PORT_UPDATE_ANSWER_LATER },  /* a cancel */
        { 3, PORT_UPDATE_ANSWER_LATER }, { -2, PORT_UPDATE_ANSWER_LATER },
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        CHECK(portUpdateOfferResult(cases[i].pick) == cases[i].answer);
    }
}

static void testOnlyNeverIsKept(void)
{
    CHECK(!portUpdateOfferKeeps(PORT_UPDATE_ANSWER_NONE));
    CHECK(!portUpdateOfferKeeps(PORT_UPDATE_ANSWER_YES));
    CHECK(!portUpdateOfferKeeps(PORT_UPDATE_ANSWER_LATER));
    CHECK(portUpdateOfferKeeps(PORT_UPDATE_ANSWER_NEVER));
}

static void testNothingIsTakenBeforeTheSettleTime(void)
{
    CHECK(!portUpdateOfferTakes(0));
    CHECK(!portUpdateOfferTakes(29));
    CHECK(portUpdateOfferTakes(30));
    CHECK(portUpdateOfferTakes(31));
}

static void testTheTestSwitchNamesEachAnswer(void)
{
    static const struct { const char *value; int answer; } cases[] = {
        { "yes", PORT_UPDATE_ANSWER_YES },     { "later", PORT_UPDATE_ANSWER_LATER },
        { "never", PORT_UPDATE_ANSWER_NEVER }, { "no", PORT_UPDATE_ANSWER_NEVER },
        { NULL, PORT_UPDATE_ANSWER_NONE },     { "", PORT_UPDATE_ANSWER_NONE },
        { "Yes", PORT_UPDATE_ANSWER_NONE },
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        CHECK(portUpdateOfferTestAnswer(cases[i].value) == cases[i].answer);
    }
}

void runOfferTests(void)
{
    testHoldsForEveryLaunch();
    testAsksForEveryResult();
    testNothingCountsBeforeTheSettleTime();
    testEachButtonsAnswer();
    testPageMovesForEveryCase();
    testAcceptNamesTheKeyThatIsBound();
    testTheAnswersAreThreeAndLaterIsLit();
    testTheQuestionNamesTheBuild();
    testEveryPickHasItsAnswer();
    testOnlyNeverIsKept();
    testNothingIsTakenBeforeTheSettleTime();
    testTheTestSwitchNamesEachAnswer();
}
