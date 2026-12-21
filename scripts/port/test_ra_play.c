/* RetroAchievements fair play and pop-ups (FORK-136, RA-003): the two pure
 * pieces, port_ra_fairplay.c and port_ra_toast.c, with no game, no rcheevos
 * and a made-up clock. scripts/port/test_ra_client.sh covers what
 * port_ra_play.c does with them beside rcheevos. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_ra_fairplay.h"
#include "port_ra_toast.h"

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

static int reasonOf(int noclip, int unlock, int boxes, int xray, int rounds, int sprint)
{
    PortRaFairInput input;

    memset(&input, 0, sizeof(input));
    input.allow_noclip = noclip;
    input.unlock_all = unlock;
    input.enemy_boxes = boxes;
    input.enemy_xray = xray;
    input.explosive_rounds = rounds;
    input.ludicrous_sprint = sprint;
    return portRaFairPlay(&input, NULL);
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
    for (reason = PORT_RA_FAIR_NOCLIP; reason <= PORT_RA_FAIR_LUDICROUS_SPRINT; reason++) {
        CHECK(portRaFairNotice(reason, NULL, title, sizeof(title), text, sizeof(text)));
        CHECK(strstr(title, portRaFairName(reason, NULL)) == title && strstr(title, " is on") != NULL);
        CHECK(strcmp(text, "Turn it off to earn achievements.") == 0);
    }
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

    CHECK(portRaToastMillis(PORT_RA_TOAST_UNLOCK) == 5000u && portRaToastMillis(-1) == 0u);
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
    portRaToastView(now + 4599, &view); /* past the wrap */
    CHECK(view.alpha == 255);
    portRaToastView(now + 4800, &view);
    CHECK(view.alpha == 127 && view.kind == PORT_RA_TOAST_UNLOCK);
    portRaToastView(now + 5000, &view);
    CHECK(view.popup && view.kind == PORT_RA_TOAST_PAUSED && view.alpha == 0 && view.text[0] == '\0' && view.began);
    /* the second one's time starts when it is first shown, not when it was queued */
    portRaToastView(now + 5000 + 5999, &view);
    CHECK(view.popup && view.kind == PORT_RA_TOAST_PAUSED);
    portRaToastView(now + 5000 + 6000, &view);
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
        now += 5000;
    }
    portRaToastView(now, &view);
    CHECK(strcmp(view.title, "One more") == 0);
    portRaToastView(now + 5000, &view);
    CHECK(!view.popup);
    now += 5000;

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

    /* challenges: each until it ends; a fifth is not listed; one that ends makes room */
    portRaToastChallenge(11, "One", 1);
    portRaToastChallenge(12, "Two", 1);
    portRaToastChallenge(11, "One", 1); /* shown twice is still once */
    portRaToastView(0, &view);
    CHECK(view.challenges == 2 && strcmp(view.challenge[0], "One") == 0 && strcmp(view.challenge[1], "Two") == 0);
    portRaToastChallenge(13, "Three", 1);
    portRaToastChallenge(14, "Four", 1);
    portRaToastChallenge(15, "Five", 1);
    portRaToastView(0, &view);
    CHECK(view.challenges == PORT_RA_TOAST_CHALLENGES && strcmp(view.challenge[3], "Four") == 0);
    portRaToastChallenge(99, "Never shown", 0);
    portRaToastChallenge(12, "Two", 0);
    portRaToastView(0, &view);
    CHECK(view.challenges == 3 && strcmp(view.challenge[1], "Three") == 0);
    portRaToastChallenge(15, "Five", 1);
    portRaToastView(0, &view);
    CHECK(view.challenges == 4 && strcmp(view.challenge[3], "Five") == 0);

    /* a reset of the set's progress hides the line and the challenges and keeps the pop-ups */
    portRaToastProgress("Collector", "5/10");
    CHECK(portRaToastPush(PORT_RA_TOAST_RESUMED, "Achievements are active again", NULL));
    portRaToastIndicatorsClear();
    portRaToastView(0, &view);
    CHECK(view.popup && !view.progress && view.challenges == 0);
    portRaToastReset();
    portRaToastView(0, NULL); /* nothing to fill */
}

int main(void)
{
    caseFairPlay();
    caseAscii();
    caseQueue();
    caseIndicators();
    printf("test_ra_play: ok\n");
    return 0;
}
