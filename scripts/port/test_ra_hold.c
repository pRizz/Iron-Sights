/* RetroAchievements fair play (FORK-136): the settings that pause above
 * Original, and the hold that keeps Allow Noclip's, the two ammo settings',
 * Damage Cooldown's, Train Patch's and Cutscene Actions' pause for the mission (port_ra_hold.c). Part of test_ra_play.sh. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_ra_fairplay.h"
#include "port_ra_hold.h"
#include "port_ra_toast.h"

void testRaHold(void);

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

/* The settings added on 2026-12-23 (owner decisions), after Reinforcements. */
static void caseFairRaised(void)
{
    static const struct {
        int reason;
        const char *title;
        const char *text;
    } notices[] = {
        { PORT_RA_FAIR_AIMBOT, "ADS Aim Assist at Aimbot", "Set it to Heavy or lower to earn achievements." },
        { PORT_RA_FAIR_RELOAD_SPEED, "Reload Speed above Original", "Set it to Original or slower to earn achievements." },
        { PORT_RA_FAIR_AMMO_CAPACITY, "Ammo Capacity above Original",
          "Set it to Original and start a mission to earn achievements." },
        { PORT_RA_FAIR_AMMO_PICKUPS, "Ammo Pickups above Original",
          "Set it to Original and start a mission to earn achievements." },
        { PORT_RA_FAIR_DAMAGE_COOLDOWN, "Damage Cooldown above Original",
          "Set it to Original and start a mission to earn achievements." },
        { PORT_RA_FAIR_TRAIN_PATCH, "Train Patch is on", "Turn it off and start a mission to earn achievements." },
        { PORT_RA_FAIR_CUTSCENE_ACTIONS, "Cutscene Actions is on",
          "Turn it off and start a mission to earn achievements." },
        /* not a setting (owner decision, 2026-12-31) */
        { PORT_RA_FAIR_COOP, "Co-Op mission", "Play a mission alone to earn achievements." },
    };
    PortRaFairInput input;
    char title[PORT_RA_TOAST_TITLE], text[PORT_RA_TOAST_TEXT];
    size_t i;

    /* the first on the list is named, and lifting it names the next */
    memset(&input, 0, sizeof(input));
    input.reinforcements = input.aimbot = input.fast_reload = input.ammo_capacity = input.ammo_pickups = 1;
    input.damage_cooldown = input.train_patch = input.cutscene_actions = 1;
    input.coop = 1;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_COOP); /* before any setting, after a switch */
    CHECK(portRaFairPlay(&input, "GE_INVIS") == PORT_RA_FAIR_DEBUG_SWITCH);
    input.coop = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_REINFORCEMENTS);
    input.reinforcements = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_AIMBOT);
    input.aimbot = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_RELOAD_SPEED);
    input.fast_reload = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_AMMO_CAPACITY);
    input.ammo_capacity = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_AMMO_PICKUPS);
    input.ammo_pickups = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_DAMAGE_COOLDOWN);
    input.damage_cooldown = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_TRAIN_PATCH);
    input.train_patch = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_CUTSCENE_ACTIONS);
    input.cutscene_actions = 0;
    CHECK(portRaFairPlay(&input, NULL) == PORT_RA_FAIR_ACTIVE);

    /* above Original is 2 and up; 0 is Unlimited and Instant, but Ammo Pickups' and Damage Cooldown's None; less never pauses */
    CHECK(portRaFairRaised(2, 0) && portRaFairRaised(10, 0) && portRaFairRaised(2, 1) && portRaFairRaised(0, 1));
    CHECK(!portRaFairRaised(0, 0) && !portRaFairRaised(1, 0) && !portRaFairRaised(1, 1));
    CHECK(!portRaFairRaised(-2, 0) && !portRaFairRaised(-8, 1));

    for (i = 0; i < sizeof(notices) / sizeof(notices[0]); i++) {
        CHECK(portRaFairNotice(notices[i].reason, NULL, title, sizeof(title), text, sizeof(text)));
        CHECK(strcmp(title, notices[i].title) == 0 && strcmp(text, notices[i].text) == 0);
        CHECK(strstr(title, portRaFairName(notices[i].reason, NULL)) == title);
    }
}

static int heldSix(int stage, int noclip, int capacity, int pickups, int cooldown, int train_patch, int cutscene)
{
    portRaHoldMission(stage, &noclip, &capacity, &pickups, &cooldown, &train_patch, &cutscene);
    return cutscene * 32 + train_patch * 16 + cooldown * 8 + noclip * 4 + capacity * 2 + pickups;
}

static int heldFour(int stage, int noclip, int capacity, int pickups, int cooldown)
{
    return heldSix(stage, noclip, capacity, pickups, cooldown, 0, 0);
}

static int heldAll(int stage, int noclip, int capacity, int pickups)
{
    return heldFour(stage, noclip, capacity, pickups, 0);
}

static int held(int stage, int capacity, int pickups)
{
    return heldAll(stage, 0, capacity, pickups);
}

static void caseHoldCooldown(void)
{
    CHECK(heldFour(-1, 0, 0, 0, 1) == 8 && heldFour(33, 0, 0, 0, 0) == 0);
    CHECK(heldFour(33, 0, 0, 0, 1) == 8 && heldFour(33, 0, 0, 0, 0) == 8);
    CHECK(heldFour(33, 0, 1, 0, 0) == 10 && heldFour(33, 0, 0, 0, 0) == 10);
    CHECK(heldFour(34, 0, 0, 0, 0) == 0 && heldFour(-1, 0, 0, 0, 0) == 0);
}

/* Upstream 1.1.0's Train Patch and Cutscene Actions (owner decision, 2026-12-31). */
static void caseHoldUpstream(void)
{
    /* on in the menus and turned off there: nothing is held */
    CHECK(heldSix(-1, 0, 0, 0, 0, 1, 1) == 48 && heldSix(25, 0, 0, 0, 0, 0, 0) == 0);
    /* on for one tick of a mission, each holds by itself to its end */
    CHECK(heldSix(25, 0, 0, 0, 0, 1, 0) == 16 && heldSix(25, 0, 0, 0, 0, 0, 0) == 16);
    CHECK(heldSix(26, 0, 0, 0, 0, 0, 1) == 32 && heldSix(26, 0, 0, 0, 0, 0, 0) == 32);
    /* the next mission starts afresh */
    CHECK(heldSix(27, 0, 0, 0, 0, 0, 0) == 0 && heldSix(-1, 0, 0, 0, 0, 0, 0) == 0);
}

static void caseHoldNoclip(void)
{
    char title[PORT_RA_TOAST_TITLE], text[PORT_RA_TOAST_TEXT];

    /* on in the menus and turned off there: nothing is held */
    CHECK(heldAll(-1, 1, 0, 0) == 4 && heldAll(-1, 0, 0, 0) == 0 && heldAll(33, 0, 0, 0) == 0);
    /* on for one tick of a mission, it holds to the end, by itself; any value that is not 0 is on */
    CHECK(heldAll(33, 2, 0, 0) == 4 && heldAll(33, 0, 0, 0) == 4);
    CHECK(heldAll(33, 0, 0, 1) == 5 && heldAll(33, 0, 0, 0) == 5);
    /* the next mission starts afresh */
    CHECK(heldAll(34, 0, 0, 0) == 0 && heldAll(-1, 0, 0, 0) == 0);
    CHECK(portRaFairNotice(PORT_RA_FAIR_NOCLIP, NULL, title, sizeof(title), text, sizeof(text)));
    CHECK(strcmp(title, "Allow Noclip is on") == 0);
    CHECK(strcmp(text, "Turn it off and start a mission to earn achievements.") == 0);
}

static void caseHold(void)
{
    /* the menus hold nothing: raised and put back there, a mission starts active */
    CHECK(held(-1, 0, 0) == 0);
    CHECK(held(-1, 1, 1) == 3);
    CHECK(held(-1, 0, 0) == 0);
    CHECK(held(33, 0, 0) == 0);
    /* raised for one tick of a mission, each holds by itself to the mission's end */
    CHECK(held(33, 0, 1) == 1);
    CHECK(held(33, 0, 0) == 1);
    CHECK(held(33, 1, 0) == 3);
    CHECK(held(33, 0, 0) == 3);
    /* the next mission starts afresh, and so does this one again by way of the menus */
    CHECK(held(34, 0, 0) == 0);
    CHECK(held(34, 1, 0) == 2);
    CHECK(held(-1, 0, 0) == 0);
    CHECK(held(34, 0, 0) == 0);
    /* a mission begun with it raised is held from its first tick */
    CHECK(held(-1, 0, 1) == 1);
    CHECK(held(35, 0, 1) == 1);
    CHECK(held(35, 0, 0) == 1);
    CHECK(held(-1, 0, 0) == 0);
}

void testRaHold(void)
{
    caseFairRaised();
    caseHold();
    caseHoldNoclip();
    caseHoldCooldown();
    caseHoldUpstream();
}
