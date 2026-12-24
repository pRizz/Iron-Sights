/* RetroAchievements fair play and pop-ups (FORK-136, RA-003): the pure
 * pieces, port_ra_fairplay.c and port_ra_toast.c, with no game, no rcheevos
 * and a made-up clock. scripts/port/test_ra_client.sh covers what
 * port_ra_play.c does with them beside rcheevos. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_ra_fairplay.h"
#include "port_ra_levels.h"
#include "port_ra_toast.h"
void testRaHold(void); /* test_ra_hold.c */

/* A description that names no mission and no difficulty. */
static const PortRaWhere sAnywhere = { 0, -1 };

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

/* ---- fair play ------------------------------------------------------------- */

static const char *sSet[4];

static const char *envSet(const char *name)
{
    size_t i;

    for (i = 0; i < sizeof(sSet) / sizeof(sSet[0]); i++) {
        if (sSet[i] != NULL && strcmp(sSet[i], name) == 0) {
            return "1";
        }
    }
    return NULL;
}

static int reasonOfAll(int noclip, int unlock, int boxes, int xray, int rounds, int sprint, int reinforcements)
{
    PortRaFairInput input;

    memset(&input, 0, sizeof(input));
    input.allow_noclip = noclip;
    input.unlock_all = unlock;
    input.enemy_boxes = boxes;
    input.enemy_xray = xray;
    input.explosive_rounds = rounds;
    input.ludicrous_sprint = sprint;
    input.reinforcements = reinforcements;
    return portRaFairPlay(&input, NULL);
}

static int reasonOf(int noclip, int unlock, int boxes, int xray, int rounds, int sprint)
{
    return reasonOfAll(noclip, unlock, boxes, xray, rounds, sprint, 0);
}

static void caseFairPlay(void)
{
    /* every name a player could set that changes play, and some that only draw, log or drive a harness */
    static const char *const pauses[] = { "GE_CHEATS", "GE_INVIS", "GE_SPAWNXYZ", "GE_SPAWNWEAPON", "GE_GOTO",
                                          "GE_SEED",   "GE_NOAIGOV", "GE_FORCEROOM", "GE_ALLROOMS",   "GE_STAGE",
                                          "GE_MP",     "GE_FIXEDTICK", "GE_KILLBOND", "GE_WALLFIX_OFF" };
    static const char *const harmless[] = { "GE_SHOWFPS", "GE_HDR_FORCE", "GE_PROFILE", "GE_CONSOLE", "GE_CONCMD",
                                            "GE_NOMSGBOX", "GE_ROM",      "GE_LANG",    "GE_RA_TEST_HOST",
                                            "GE_TICKHZ",  "GE_WINDOW",   "GE_FRAMES" };
    PortRaFairInput none;
    char title[PORT_RA_TOAST_TITLE], text[PORT_RA_TOAST_TEXT], small[8];
    size_t i;
    int reason;

    /* what the owner decided stays active is not an input at all: aiming down sights, sprint,
     * leaning, Suspend Points and the original cheat menu cannot pause anything */
    memset(&none, 0, sizeof(none));
    CHECK(portRaFairPlay(&none, NULL) == PORT_RA_FAIR_ACTIVE);
    CHECK(portRaFairPlay(NULL, NULL) == PORT_RA_FAIR_ACTIVE);
    CHECK(portRaFairPlay(&none, "") == PORT_RA_FAIR_ACTIVE);

    CHECK(reasonOf(1, 0, 0, 0, 0, 0) == PORT_RA_FAIR_NOCLIP);
    CHECK(reasonOf(0, 1, 0, 0, 0, 0) == PORT_RA_FAIR_UNLOCK_ALL);
    CHECK(reasonOf(0, 0, 1, 0, 0, 0) == PORT_RA_FAIR_ENEMY_BOXES);
    CHECK(reasonOf(0, 0, 0, 1, 0, 0) == PORT_RA_FAIR_ENEMY_XRAY);
    CHECK(reasonOf(0, 0, 0, 0, 2, 0) == PORT_RA_FAIR_EXPLOSIVE_ROUNDS);
    CHECK(reasonOf(0, 0, 0, 0, 0, 1) == PORT_RA_FAIR_LUDICROUS_SPRINT);
    /* Reinforcements above Original (owner decision, 2026-12-23), named last */
    CHECK(reasonOfAll(0, 0, 0, 0, 0, 0, 1) == PORT_RA_FAIR_REINFORCEMENTS);
    CHECK(reasonOfAll(0, 0, 0, 0, 1, 0, 1) == PORT_RA_FAIR_REINFORCEMENTS);
    CHECK(reasonOfAll(0, 0, 0, 0, 0, 1, 1) == PORT_RA_FAIR_LUDICROUS_SPRINT);
    /* Explosive Rounds at Visual only draws */
    CHECK(reasonOf(0, 0, 0, 0, 1, 0) == PORT_RA_FAIR_ACTIVE);
    /* with several on, the first in the list is the one named, and lifting it names the next */
    CHECK(reasonOf(1, 1, 1, 1, 2, 1) == PORT_RA_FAIR_NOCLIP);
    CHECK(reasonOf(0, 0, 1, 1, 2, 1) == PORT_RA_FAIR_ENEMY_BOXES);
    /* a debug switch comes before any setting: no menu lifts it */
    CHECK(portRaFairPlay(&none, "GE_INVIS") == PORT_RA_FAIR_DEBUG_SWITCH);

    CHECK(portRaFairDebugSwitch(NULL) == NULL);
    CHECK(portRaFairDebugSwitch(envSet) == NULL);
    for (i = 0; i < sizeof(pauses) / sizeof(pauses[0]); i++) {
        sSet[0] = pauses[i];
        CHECK(portRaFairDebugSwitch(envSet) != NULL && strcmp(portRaFairDebugSwitch(envSet), pauses[i]) == 0);
    }
    for (i = 0; i < sizeof(harmless) / sizeof(harmless[0]); i++) {
        sSet[0] = harmless[i];
        CHECK(portRaFairDebugSwitch(envSet) == NULL);
    }
    sSet[0] = "GE_SHOWFPS";
    sSet[1] = "GE_SEED";
    CHECK(strcmp(portRaFairDebugSwitch(envSet), "GE_SEED") == 0);
    sSet[0] = sSet[1] = NULL;

    /* the notice names the setting as the menus do, and says what lifts it */
    for (reason = PORT_RA_FAIR_UNLOCK_ALL; reason <= PORT_RA_FAIR_LUDICROUS_SPRINT; reason++) {
        CHECK(portRaFairNotice(reason, NULL, title, sizeof(title), text, sizeof(text)));
        CHECK(strstr(title, portRaFairName(reason, NULL)) == title && strstr(title, " is on") != NULL);
        CHECK(strcmp(text, "Turn it off to earn achievements.") == 0);
    }
    /* Reinforcements changes from the next mission, and its notice says so */
    CHECK(portRaFairNotice(PORT_RA_FAIR_REINFORCEMENTS, NULL, title, sizeof(title), text, sizeof(text)));
    CHECK(strcmp(title, "Reinforcements is on") == 0);
    CHECK(strstr(text, "Original") != NULL && strstr(text, "start a mission") != NULL);
    CHECK(strcmp(portRaFairName(PORT_RA_FAIR_NOCLIP, NULL), "Allow Noclip") == 0);
    CHECK(strcmp(portRaFairName(PORT_RA_FAIR_ENEMY_XRAY, NULL), "Enemy X-Ray") == 0);
    CHECK(portRaFairNotice(PORT_RA_FAIR_DEBUG_SWITCH, "GE_INVIS", title, sizeof(title), text, sizeof(text)));
    CHECK(strcmp(title, "GE_INVIS is set") == 0 && strstr(text, "without it") != NULL);
    CHECK(!portRaFairNotice(PORT_RA_FAIR_ACTIVE, NULL, title, sizeof(title), text, sizeof(text)) && title[0] == '\0');
    CHECK(!portRaFairNotice(PORT_RA_FAIR_REASONS, NULL, title, sizeof(title), text, sizeof(text)));
    CHECK(!portRaFairNotice(PORT_RA_FAIR_DEBUG_SWITCH, NULL, title, sizeof(title), text, sizeof(text)));
    CHECK(!portRaFairNotice(PORT_RA_FAIR_NOCLIP, NULL, small, sizeof(small), text, sizeof(text)) && small[0] == '\0');
    CHECK(portRaFairName(-1, NULL)[0] == '\0' && portRaFairName(PORT_RA_FAIR_REASONS, NULL)[0] == '\0');
}

/* ---- pop-ups --------------------------------------------------------------- */

static void caseAscii(void)
{
    char out[64], small[6];

    CHECK(portRaToastAscii(out, sizeof(out), "Plain text 123!") == 15 && strcmp(out, "Plain text 123!") == 0);
    CHECK(portRaToastAscii(out, sizeof(out), NULL) == 0 && out[0] == '\0');
    /* typographic quotes, dashes and the ellipsis, written plainly */
    portRaToastAscii(out, sizeof(out), "Bond\xe2\x80\x99s \xe2\x80\x9cgun\xe2\x80\x9d \xe2\x80\x93 now\xe2\x80\xa6");
    CHECK(strcmp(out, "Bond's \"gun\" - now...") == 0);
    /* any other character is one '?', whatever its length; breaks and tabs are spaces */
    portRaToastAscii(out, sizeof(out), "caf\xc3\xa9 \xe6\x97\xa5 \xf0\x9f\x8f\x86\nnext\tline");
    CHECK(strcmp(out, "caf? ? ? next line") == 0);
    /* a control, a stray continuation byte and a character cut short */
    portRaToastAscii(out, sizeof(out), "a\x01" "b\x80" "c\xe2\x80");
    CHECK(strcmp(out, "a?b?c?") == 0);
    /* never past the buffer, never half a replacement */
    CHECK(portRaToastAscii(small, sizeof(small), "abcdefgh") == 5 && strcmp(small, "abcde") == 0);
    CHECK(portRaToastAscii(small, sizeof(small), "abcd\xe2\x80\xa6") == 4 && strcmp(small, "abcd") == 0);
    CHECK(portRaToastAscii(NULL, 4, "x") == 0 && portRaToastAscii(out, 0, "x") == 0);
}

static void caseQueue(void)
{
    PortRaToastView view;
    char title[16];
    unsigned now = 4294967000u; /* the clock wraps during the case */
    int i;

    portRaToastReset();
    CHECK(!portRaToastAny());
    portRaToastView(now, &view);
    CHECK(!view.popup && !view.progress && view.challenges == 0 && view.title[0] == '\0');

    CHECK(portRaToastMillis(PORT_RA_TOAST_UNLOCK) == 7000u && portRaToastMillis(-1) == 0u);
    CHECK(portRaToastMillis(PORT_RA_TOAST_CHALLENGE) == 7000u && portRaToastMillis(PORT_RA_TOAST_LOGIN) == 5000u);
    CHECK(strcmp(portRaToastLabel(PORT_RA_TOAST_CHALLENGE), "CHALLENGE STARTED") == 0);
    CHECK(!portRaToastRings(PORT_RA_TOAST_CHALLENGE));
    CHECK(strcmp(portRaToastLabel(PORT_RA_TOAST_CHALLENGE_ENDED), "CHALLENGE ENDED") == 0);
    CHECK(portRaToastMillis(PORT_RA_TOAST_CHALLENGE_ENDED) == 3000u && !portRaToastRings(PORT_RA_TOAST_CHALLENGE_ENDED));
    /* long text is given the time to read it: 60 ms a character past 60, up to twice the kind's time */
    CHECK(portRaToastTime(PORT_RA_TOAST_UNLOCK, 0) == 7000u && portRaToastTime(PORT_RA_TOAST_UNLOCK, 60) == 7000u);
    CHECK(portRaToastTime(PORT_RA_TOAST_UNLOCK, 61) == 7060u && portRaToastTime(PORT_RA_TOAST_UNLOCK, 140) == 11800u);
    CHECK(portRaToastTime(PORT_RA_TOAST_UNLOCK, 177) == 14000u && portRaToastTime(PORT_RA_TOAST_UNLOCK, 5000) == 14000u);
    CHECK(portRaToastTime(PORT_RA_TOAST_RESUMED, 200) == 6000u && portRaToastTime(-1, 200) == 0u);
    /* the draw hook's clock counts what was drawn: a stall, a level load, is a quarter second at most */
    {
        const unsigned base = portRaToastDrawnMs(1000u);

        CHECK(portRaToastDrawnMs(1016u) == base + 16u && portRaToastDrawnMs(1016u) == base + 16u);
        CHECK(portRaToastDrawnMs(1266u) == base + 266u && portRaToastDrawnMs(9266u) == base + 516u);
        CHECK(portRaToastDrawnMs(10u) == base + 766u); /* a host clock that wrapped, or went back */
        CHECK(portRaToastDrawnMs(20u) == base + 776u);
    }
    /* under the notice's row, and under an objective card or subtitle bar that reaches lower */
    CHECK(portRaToastTop(10, 0) == 34 && portRaToastTop(10, 20) == 34 && portRaToastTop(10, 31) == 34);
    CHECK(portRaToastTop(10, 32) == 35 && portRaToastTop(10, 58) == 61 && portRaToastTop(0, 0) == 24);
    /* an unlock and completion ring; a notice does not */
    CHECK(portRaToastRings(PORT_RA_TOAST_UNLOCK) && portRaToastRings(PORT_RA_TOAST_COMPLETE));
    CHECK(!portRaToastRings(PORT_RA_TOAST_NOT_AWARDED) && !portRaToastRings(PORT_RA_TOAST_ERROR));
    CHECK(!portRaToastRings(PORT_RA_TOAST_PAUSED) && !portRaToastRings(PORT_RA_TOAST_LOGIN));
    CHECK(!portRaToastRings(PORT_RA_TOAST_RESUMED) && !portRaToastRings(-1) && !portRaToastRings(PORT_RA_TOAST_KINDS));
    CHECK(strcmp(portRaToastLabel(PORT_RA_TOAST_UNLOCK), "ACHIEVEMENT UNLOCKED") == 0);
    CHECK(strcmp(portRaToastLabel(PORT_RA_TOAST_PAUSED), "ACHIEVEMENTS PAUSED") == 0);
    CHECK(portRaToastLabel(PORT_RA_TOAST_KINDS)[0] == '\0');
    CHECK(!portRaToastPush(PORT_RA_TOAST_KINDS, "x", NULL) && !portRaToastPush(-1, "x", NULL));

    /* one at a time, in order, each for its kind's time, fading in and out */
    CHECK(portRaToastPush(PORT_RA_TOAST_UNLOCK, "First", "5 points - d"));
    CHECK(portRaToastPush(PORT_RA_TOAST_PAUSED, "Enemy X-Ray is on", NULL));
    CHECK(!portRaToastPush(PORT_RA_TOAST_UNLOCK, "First", "again")); /* already waiting */
    CHECK(portRaToastAny());
    portRaToastView(now, &view);
    CHECK(view.popup && view.kind == PORT_RA_TOAST_UNLOCK && view.alpha == 0 && view.began);
    CHECK(strcmp(view.title, "First") == 0 && strcmp(view.text, "5 points - d") == 0);
    CHECK(strcmp(view.label, "ACHIEVEMENT UNLOCKED") == 0);
    portRaToastView(now + 100, &view);
    CHECK(view.alpha == 127 && !view.began); /* a pop-up begins once */
    portRaToastView(now + 200, &view);
    CHECK(view.alpha == 255);
    portRaToastView(now + 6599, &view); /* past the wrap */
    CHECK(view.alpha == 255);
    portRaToastView(now + 6800, &view);
    CHECK(view.alpha == 127 && view.kind == PORT_RA_TOAST_UNLOCK);
    portRaToastView(now + 7000, &view);
    CHECK(view.popup && view.kind == PORT_RA_TOAST_PAUSED && view.alpha == 0 && view.text[0] == '\0' && view.began);
    /* the second one's time starts when it is first shown, not when it was queued */
    portRaToastView(now + 7000 + 5999, &view);
    CHECK(view.popup && view.kind == PORT_RA_TOAST_PAUSED);
    portRaToastView(now + 7000 + 6000, &view);
    CHECK(!view.popup && !portRaToastAny());

    /* a full queue gives up its oldest waiting pop-up that is not an unlock */
    now += 20000;
    CHECK(portRaToastPush(PORT_RA_TOAST_LOGIN, "Shown", NULL));
    portRaToastView(now, &view);
    CHECK(portRaToastPush(PORT_RA_TOAST_ERROR, "Oldest waiting", NULL));
    for (i = 0; i < PORT_RA_TOAST_QUEUE - 2; i++) {
        snprintf(title, sizeof(title), "Unlock %d", i);
        CHECK(portRaToastPush(PORT_RA_TOAST_UNLOCK, title, NULL));
    }
    CHECK(portRaToastPush(PORT_RA_TOAST_UNLOCK, "One more", NULL)); /* the error gave up its place */
    /* the one shown stays, and every waiting one is now an unlock: nothing more fits */
    portRaToastView(now + 1, &view);
    CHECK(strcmp(view.title, "Shown") == 0);
    CHECK(!portRaToastPush(PORT_RA_TOAST_ERROR, "Oldest waiting", NULL));
    CHECK(!portRaToastPush(PORT_RA_TOAST_UNLOCK, "No room", NULL));
    now += 5000;
    for (i = 0; i < PORT_RA_TOAST_QUEUE - 2; i++) {
        snprintf(title, sizeof(title), "Unlock %d", i);
        portRaToastView(now, &view);
        CHECK(view.kind == PORT_RA_TOAST_UNLOCK && strcmp(view.title, title) == 0);
        now += 7000;
    }
    portRaToastView(now, &view);
    CHECK(strcmp(view.title, "One more") == 0);
    portRaToastView(now + 7000, &view);
    CHECK(!view.popup);
    now += 7000;

    /* text arrives as the fonts can draw it, cut to the line's length */
    CHECK(portRaToastPush(PORT_RA_TOAST_UNLOCK, "Caf\xc3\xa9\xe2\x80\xa6", "a\nb"));
    portRaToastView(now, &view);
    CHECK(strcmp(view.title, "Caf?...") == 0 && strcmp(view.text, "a b") == 0);
    portRaToastReset();
    CHECK(portRaToastPush(PORT_RA_TOAST_UNLOCK,
                          "0123456789012345678901234567890123456789012345678901234567890123456789", NULL));
    portRaToastView(now, &view);
    CHECK(strlen(view.title) == PORT_RA_TOAST_TITLE - 1);
    portRaToastReset();
    CHECK(!portRaToastAny());

    /* a description is kept whole, and its pop-up stays for as long as it takes to read */
    {
        char text[400];

        memset(text, 'a', sizeof(text));
        text[100] = '\0';
        CHECK(portRaToastPush(PORT_RA_TOAST_UNLOCK, "Long", text));
        portRaToastView(now, &view);
        CHECK(view.began && strlen(view.text) == 100);
        portRaToastView(now + 9639, &view); /* 104 characters: 7 s and 44 more characters' time */
        CHECK(view.popup);
        portRaToastView(now + 9640, &view);
        CHECK(!view.popup);
        text[100] = 'a';
        text[399] = '\0';
        CHECK(portRaToastPush(PORT_RA_TOAST_CHALLENGE, "Longer", text));
        portRaToastView(now, &view);
        CHECK(strlen(view.text) == PORT_RA_TOAST_TEXT - 1);
        portRaToastReset();
    }
}

/* Six units a character, and nothing past 20 characters: as the game's measure, which has a limit. */
static int measureSix(const char *text, size_t length, void *context)
{
    (void) text;
    *(int *) context += 1;
    return length > 20 ? 0 : (int) length * 6;
}

static int lineIs(const PortRaToastLine *line, const char *want)
{
    return line->length == strlen(want) && strncmp(line->start, want, line->length) == 0;
}

static void caseWrap(void)
{
    PortRaToastLine lines[PORT_RA_TOAST_LINES];
    int calls = 0;

    /* whole words to a line, 7 characters wide */
    CHECK(portRaToastWrap("aaa bbb ccc ddd eee", 42, measureSix, &calls, lines, 4) == 3);
    CHECK(lineIs(&lines[0], "aaa bbb") && lineIs(&lines[1], "ccc ddd") && lineIs(&lines[2], "eee"));
    /* the last line allowed takes the rest, however long */
    CHECK(portRaToastWrap("aaa bbb ccc ddd eee", 42, measureSix, &calls, lines, 2) == 2);
    CHECK(lineIs(&lines[0], "aaa bbb") && lineIs(&lines[1], "ccc ddd eee"));
    CHECK(portRaToastWrap("aaa bbb", 42, measureSix, &calls, lines, 1) == 1 && lineIs(&lines[0], "aaa bbb"));
    /* text that fits is one line; spaces at the ends and between lines are dropped */
    CHECK(portRaToastWrap("aaa bbb", 42, measureSix, &calls, lines, 4) == 1 && lineIs(&lines[0], "aaa bbb"));
    CHECK(portRaToastWrap("  aaa bbb   ccc", 42, measureSix, &calls, lines, 4) == 2);
    CHECK(lineIs(&lines[0], "aaa bbb") && lineIs(&lines[1], "ccc"));
    /* a word wider than the line ends the splitting: it and the rest are one line */
    CHECK(portRaToastWrap("aaa abcdefghij kl", 42, measureSix, &calls, lines, 4) == 2);
    CHECK(lineIs(&lines[0], "aaa") && lineIs(&lines[1], "abcdefghij kl"));
    /* what cannot be measured (no font yet, or past the measure's limit) is not split */
    CHECK(portRaToastWrap("aaaaaaaaaaaaaaaaaaaaaaaaa bbb", 600, measureSix, &calls, lines, 4) == 1);
    CHECK(lines[0].length == 29);
    CHECK(portRaToastWrap("", 42, measureSix, &calls, lines, 4) == 0);
    CHECK(portRaToastWrap("   ", 42, measureSix, &calls, lines, 4) == 0);
    CHECK(portRaToastWrap(NULL, 42, measureSix, &calls, lines, 4) == 0);
    CHECK(portRaToastWrap("aaa", 42, NULL, NULL, lines, 4) == 0 && calls > 0);
}

static void caseIndicators(void)
{
    PortRaToastView view;

    portRaToastReset();
    portRaToastProgress("Collector", "3/10");
    CHECK(portRaToastAny());
    portRaToastView(0, &view);
    CHECK(view.progress && !view.popup && strcmp(view.progress_title, "Collector") == 0);
    CHECK(strcmp(view.progress_text, "3/10") == 0);
    portRaToastProgress("Collector", "4/10");
    portRaToastView(0, &view);
    CHECK(strcmp(view.progress_text, "4/10") == 0);
    portRaToastProgressHide();
    portRaToastView(0, &view);
    CHECK(!view.progress && view.progress_title[0] == '\0' && !portRaToastAny());

    /* challenges: each until it ends; a fifth has no mark; one that ends gives it one */
    portRaToastChallenge(11, "One", NULL, sAnywhere, 1);
    portRaToastChallenge(12, "Two", NULL, sAnywhere, 1);
    portRaToastChallenge(11, "One", NULL, sAnywhere, 1); /* shown twice is still once */
    portRaToastView(0, &view);
    CHECK(view.challenges == 2 && strcmp(view.challenge[0], "One") == 0 && strcmp(view.challenge[1], "Two") == 0);
    {
        const char *title = NULL;
        unsigned id = 0;

        CHECK(portRaToastChallengeAt(1, &id, &title, NULL) && id == 12 && strcmp(title, "Two") == 0);
        CHECK(portRaToastChallengeAt(0, NULL, NULL, NULL) && !portRaToastChallengeAt(2, &id, &title, NULL));
        CHECK(!portRaToastChallengeAt(-1, &id, &title, NULL));
    }
    portRaToastChallenge(13, "Three", NULL, sAnywhere, 1);
    portRaToastChallenge(14, "Four", NULL, sAnywhere, 1);
    portRaToastChallenge(15, "Five", NULL, sAnywhere, 1);
    portRaToastView(0, &view);
    CHECK(view.challenges == PORT_RA_TOAST_CHALLENGES && strcmp(view.challenge[3], "Four") == 0);
    portRaToastChallenge(99, "Never shown", NULL, sAnywhere, 0);
    portRaToastChallenge(12, "Two", NULL, sAnywhere, 0);
    portRaToastView(0, &view);
    CHECK(view.challenges == 4 && strcmp(view.challenge[1], "Three") == 0 && strcmp(view.challenge[3], "Five") == 0);

    /* a reset of the set's progress hides the line and the challenges and keeps the pop-ups */
    portRaToastProgress("Collector", "5/10");
    CHECK(portRaToastPush(PORT_RA_TOAST_RESUMED, "Achievements are active again", NULL));
    portRaToastIndicatorsClear();
    portRaToastView(0, &view);
    CHECK(view.popup && !view.progress && view.challenges == 0);
    portRaToastReset();
    portRaToastView(0, NULL); /* nothing to fill */
}

/* A description names its mission in the game's own words. */
static void caseLevels(void)
{
    const unsigned depot = 1u << PORT_RA_LEVEL_DEPOT;
    const unsigned surfaces = (1u << PORT_RA_LEVEL_SURFACE1) | (1u << PORT_RA_LEVEL_SURFACE2);
    const unsigned bunkers = (1u << PORT_RA_LEVEL_BUNKER1) | (1u << PORT_RA_LEVEL_BUNKER2);

    CHECK(portRaLevelsNamed(NULL) == 0 && portRaLevelsNamed("") == 0);
    CHECK(portRaLevelsNamed("Finish Depot on 00 Agent in under two minutes") == depot);
    CHECK(portRaLevelsNamed("Depot: no one is hurt") == depot && portRaLevelsNamed("Complete the Depot.") == depot);
    CHECK(portRaLevelsNamed("Beat the target time") == 0);
    /* a whole word with its capital, never a part of one or the plain word */
    CHECK(portRaLevelsNamed("Damage no one") == 0 && portRaLevelsNamed("Take control of the train") == 0);
    CHECK(portRaLevelsNamed("Trains and Dams") == 0);
    CHECK(portRaLevelsNamed("In Dam, open the gate") == 1u << PORT_RA_LEVEL_DAM);
    /* the names two missions share: both, unless a number picks one */
    CHECK(portRaLevelsNamed("Complete Surface on Agent") == surfaces);
    CHECK(portRaLevelsNamed("Complete Surface I on Agent") == 1u << PORT_RA_LEVEL_SURFACE1);
    CHECK(portRaLevelsNamed("Complete Surface II on Agent") == 1u << PORT_RA_LEVEL_SURFACE2);
    CHECK(portRaLevelsNamed("Complete Surface 2.") == 1u << PORT_RA_LEVEL_SURFACE2);
    CHECK(portRaLevelsNamed("Bunker 1") == 1u << PORT_RA_LEVEL_BUNKER1 && portRaLevelsNamed("Bunker") == bunkers);
    CHECK(portRaLevelsNamed("Bunker II, quietly") == 1u << PORT_RA_LEVEL_BUNKER2);
    CHECK(portRaLevelsNamed("Bunker In a hurry") == bunkers); /* "In" is no number */
    CHECK(portRaLevelsNamed("Egyptian and Aztec") == ((1u << PORT_RA_LEVEL_EGYPTIAN) | (1u << PORT_RA_LEVEL_AZTEC)));

    /* one that names none is shown everywhere; one that names some, only there */
    CHECK(portRaLevelShows(0, -1) && portRaLevelShows(0, PORT_RA_LEVEL_DAM));
    CHECK(portRaLevelShows(depot, PORT_RA_LEVEL_DEPOT) && !portRaLevelShows(depot, PORT_RA_LEVEL_DAM));
    CHECK(!portRaLevelShows(depot, -1) && !portRaLevelShows(depot, PORT_RA_LEVELS));
    CHECK(portRaLevelShows(surfaces, PORT_RA_LEVEL_SURFACE2) && !portRaLevelShows(surfaces, PORT_RA_LEVEL_BUNKER2));
}

/* A description names its difficulty too, and a challenge is shown only at
 * that one. */
static void caseDifficulties(void)
{
    PortRaWhere where;

    CHECK(portRaDifficultyNamed(NULL) == -1 && portRaDifficultyNamed("Hurt no one in Depot") == -1);
    CHECK(portRaDifficultyNamed("Complete Dam on Agent") == PORT_RA_DIFFICULTY_AGENT);
    CHECK(portRaDifficultyNamed("Complete Dam on Secret Agent") == PORT_RA_DIFFICULTY_SECRET_AGENT);
    CHECK(portRaDifficultyNamed("Complete Dam on 00 Agent") == PORT_RA_DIFFICULTY_00_AGENT);
    CHECK(portRaDifficultyNamed("Complete Dam on 007 with no health") == PORT_RA_DIFFICULTY_007);
    CHECK(portRaDifficultyNamed("00 Agent Depot - enter the train") == PORT_RA_DIFFICULTY_00_AGENT);
    /* whole words as the game writes them */
    CHECK(portRaDifficultyNamed("Be a secret agent") == -1 && portRaDifficultyNamed("Agents beware") == -1);
    CHECK(portRaDifficultyNamed("In 2007") == -1 && portRaDifficultyNamed("100 Agent") == PORT_RA_DIFFICULTY_AGENT);
    /* the easiest of several */
    CHECK(portRaDifficultyNamed("On 00 Agent or Secret Agent") == PORT_RA_DIFFICULTY_SECRET_AGENT);

    CHECK(portRaDifficultyShows(-1, -1) && portRaDifficultyShows(-1, PORT_RA_DIFFICULTY_007));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, PORT_RA_DIFFICULTY_SECRET_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_SECRET_AGENT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_SECRET_AGENT, PORT_RA_DIFFICULTY_SECRET_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_SECRET_AGENT));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_00_AGENT, PORT_RA_DIFFICULTY_007));
    CHECK(portRaDifficultyShows(PORT_RA_DIFFICULTY_007, PORT_RA_DIFFICULTY_007));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_007, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaDifficultyShows(PORT_RA_DIFFICULTY_AGENT, -1)); /* outside a mission */

    /* both together */
    where = portRaWhereNamed("00 Agent Depot - enter the train");
    CHECK(where.levels == 1u << PORT_RA_LEVEL_DEPOT && where.difficulty == PORT_RA_DIFFICULTY_00_AGENT);
    CHECK(portRaWhereShows(where, PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(!portRaWhereShows(where, PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_AGENT));
    CHECK(!portRaWhereShows(where, PORT_RA_LEVEL_DAM, PORT_RA_DIFFICULTY_00_AGENT));
    CHECK(portRaWhereShows(sAnywhere, -1, -1));
}

/* Marks left alone dim, as the health and armour gauges do. */
static void caseMarksDim(void)
{
    const PortRaWhere hard = portRaWhereNamed("Finish Depot on 00 Agent");
    PortRaToastView view;

    portRaToastReset();
    portRaToastMission(PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_00_AGENT);
    portRaToastChallenge(31, "One", "Do it", sAnywhere, 1);
    portRaToastView(100000, &view);
    CHECK(view.challenges == 1 && view.marks_alpha == 255);
    portRaToastView(100000 + PORT_RA_TOAST_MARKS_QUIET_MS, &view);
    CHECK(view.marks_alpha == 255);
    portRaToastView(100000 + PORT_RA_TOAST_MARKS_QUIET_MS + PORT_RA_TOAST_MARKS_FADE_MS / 2, &view);
    CHECK(view.marks_alpha < 255 && view.marks_alpha > PORT_RA_TOAST_MARKS_DIM);
    portRaToastView(100000 + PORT_RA_TOAST_MARKS_QUIET_MS + PORT_RA_TOAST_MARKS_FADE_MS, &view);
    CHECK(view.marks_alpha == PORT_RA_TOAST_MARKS_DIM);
    portRaToastView(900000, &view);
    CHECK(view.marks_alpha == PORT_RA_TOAST_MARKS_DIM);
    /* a second mark wakes them */
    portRaToastChallenge(32, "Two", "On 00 Agent", hard, 1);
    portRaToastView(900100, &view);
    CHECK(view.challenges == 2 && view.marks_alpha == 255);
    portRaToastView(910000, &view);
    CHECK(view.marks_alpha == PORT_RA_TOAST_MARKS_DIM);
    /* the same challenge said again does not, nor one that has no mark here */
    portRaToastChallenge(32, "Two", "On 00 Agent", hard, 1);
    portRaToastChallenge(33, "Dam's", "In Dam", portRaWhereNamed("In Dam"), 1);
    portRaToastView(910100, &view);
    CHECK(view.challenges == 2 && view.marks_alpha == PORT_RA_TOAST_MARKS_DIM);
    portRaToastChallenge(33, "Dam's", NULL, sAnywhere, 0);
    portRaToastView(910200, &view);
    CHECK(view.marks_alpha == PORT_RA_TOAST_MARKS_DIM);
    /* a mark that goes does */
    portRaToastChallenge(31, "One", NULL, sAnywhere, 0);
    portRaToastView(910300, &view);
    CHECK(view.challenges == 1 && view.marks_alpha == 255);
    /* open cards keep them whole, and they are whole for the quiet time after the cards close */
    portRaToastView(920000, &view);
    CHECK(view.marks_alpha == PORT_RA_TOAST_MARKS_DIM);
    portRaToastCardsToggle();
    portRaToastView(920100, &view);
    CHECK(view.cards && view.marks_alpha == 255);
    portRaToastView(920100 + PORT_RA_TOAST_CARDS_MS - 1, &view);
    CHECK(view.cards && view.marks_alpha == 255);
    portRaToastView(920100 + PORT_RA_TOAST_CARDS_MS, &view);
    CHECK(!view.cards && view.marks_alpha == 255);
    portRaToastView(920100 + PORT_RA_TOAST_CARDS_MS + PORT_RA_TOAST_MARKS_QUIET_MS - 1, &view);
    CHECK(view.marks_alpha == 255);
    portRaToastView(920100 + PORT_RA_TOAST_CARDS_MS + PORT_RA_TOAST_MARKS_QUIET_MS + PORT_RA_TOAST_MARKS_FADE_MS, &view);
    CHECK(view.marks_alpha == PORT_RA_TOAST_MARKS_DIM);
    /* a mission's start wakes them; at another difficulty, easier or harder, the hard one has no mark */
    portRaToastMission(PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_00_AGENT);
    portRaToastView(990000, &view);
    CHECK(view.challenges == 1 && view.marks_alpha == 255);
    portRaToastMission(PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_AGENT);
    portRaToastView(990100, &view);
    CHECK(view.challenges == 0);
    portRaToastMission(PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_007);
    portRaToastView(990200, &view);
    CHECK(view.challenges == 0);
    portRaToastReset();
}

/* A challenge has its mark only in a mission its description names, and the
 * control opens the marks into cards for a while. */
static void caseChallengeCards(void)
{
    const PortRaWhere inDepot = portRaWhereNamed("Finish Depot in time");
    PortRaToastView view;
    const char *title = NULL;
    int shown = -1, i;

    portRaToastReset();
    portRaToastChallenge(21, "Anywhere", "Do it", sAnywhere, 1);
    portRaToastChallenge(22, "Depot Only", "Finish Depot in time", inDepot, 1);
    /* outside a mission, and in another one, only the first is shown */
    portRaToastView(0, &view);
    CHECK(view.challenges == 1 && strcmp(view.challenge[0], "Anywhere") == 0 && !view.cards);
    CHECK(strcmp(view.challenge_text[0], "Do it") == 0);
    portRaToastMission(PORT_RA_LEVEL_DAM, PORT_RA_DIFFICULTY_AGENT);
    portRaToastView(0, &view);
    CHECK(view.challenges == 1);
    /* both are under way all the same */
    CHECK(portRaToastChallengeAt(1, NULL, &title, &shown) && strcmp(title, "Depot Only") == 0 && shown == 0);
    CHECK(portRaToastChallengeAt(0, NULL, NULL, &shown) && shown == 1);
    portRaToastMission(PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_AGENT);
    portRaToastView(0, &view);
    CHECK(view.challenges == 2 && strcmp(view.challenge[1], "Depot Only") == 0);
    CHECK(strcmp(view.challenge_text[1], "Finish Depot in time") == 0);
    CHECK(portRaToastChallengeAt(1, NULL, NULL, &shown) && shown == 1);

    /* the control opens them, and they close on a second press */
    portRaToastCardsToggle();
    portRaToastView(1000, &view);
    CHECK(view.cards && view.challenges == 2);
    portRaToastView(1000 + PORT_RA_TOAST_CARDS_MS - 1, &view);
    CHECK(view.cards);
    portRaToastCardsToggle();
    portRaToastView(5000, &view);
    CHECK(!view.cards && view.challenges == 2);
    /* or by themselves when they have had their time */
    portRaToastCardsToggle();
    portRaToastView(20000, &view);
    CHECK(view.cards);
    portRaToastView(20000 + PORT_RA_TOAST_CARDS_MS, &view);
    CHECK(!view.cards);
    /* long descriptions get longer, up to twice the time */
    {
        char text[PORT_RA_TOAST_TEXT];

        memset(text, 'a', sizeof(text) - 1);
        text[sizeof(text) - 1] = '\0';
        portRaToastChallenge(23, "Long", text, sAnywhere, 1);
        portRaToastChallenge(24, "Long Too", text, sAnywhere, 1);
    }
    portRaToastCardsToggle();
    portRaToastView(40000, &view);
    CHECK(view.cards && view.challenges == 4);
    portRaToastView(40000 + 2 * PORT_RA_TOAST_CARDS_MS - 1, &view);
    CHECK(view.cards);
    portRaToastView(40000 + 2 * PORT_RA_TOAST_CARDS_MS, &view);
    CHECK(!view.cards);
    /* open cards close when the last shown challenge ends, and a press with none to show opens nothing */
    portRaToastCardsToggle();
    portRaToastView(70000, &view);
    CHECK(view.cards);
    portRaToastIndicatorsClear();
    portRaToastView(70001, &view);
    CHECK(!view.cards && view.challenges == 0 && !portRaToastAny());
    portRaToastChallenge(22, "Depot Only", "Finish Depot in time", inDepot, 1);
    portRaToastMission(PORT_RA_LEVEL_DAM, PORT_RA_DIFFICULTY_AGENT);
    CHECK(!portRaToastAny()); /* one of another mission alone draws nothing */
    portRaToastCardsToggle();
    CHECK(portRaToastAny()); /* the press is looked at once, and forgotten */
    portRaToastView(70002, &view);
    CHECK(!view.cards && view.challenges == 0 && !portRaToastAny());
    portRaToastMission(PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_AGENT);
    portRaToastView(70003, &view);
    CHECK(!view.cards && view.challenges == 1); /* and it does not open them later */

    /* challenges of other missions do not use up the four marks */
    portRaToastReset();
    for (i = 0; i < 10; i++) {
        portRaToastChallenge(100u + (unsigned) i, "Elsewhere", "In Depot", inDepot, 1);
    }
    portRaToastChallenge(200, "Here", "In Dam", portRaWhereNamed("In Dam"), 1);
    portRaToastMission(PORT_RA_LEVEL_DAM, PORT_RA_DIFFICULTY_AGENT);
    portRaToastView(0, &view);
    CHECK(view.challenges == 1 && strcmp(view.challenge[0], "Here") == 0);
    portRaToastMission(PORT_RA_LEVEL_DEPOT, PORT_RA_DIFFICULTY_AGENT);
    portRaToastView(0, &view);
    CHECK(view.challenges == PORT_RA_TOAST_CHALLENGES);
    portRaToastReset();
    portRaToastView(0, &view);
    CHECK(view.challenges == 0 && !view.cards);
}

int main(void)
{
    caseFairPlay();
    testRaHold();
    caseAscii();
    caseQueue();
    caseWrap();
    caseIndicators();
    caseLevels();
    caseDifficulties();
    caseChallengeCards();
    caseMarksDim();
    printf("test_ra_play: ok\n");
    return 0;
}
