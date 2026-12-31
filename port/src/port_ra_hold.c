/* RetroAchievements fair play: the settings whose pause holds for the
 * mission (port_ra_hold.h, FORK-136). Pure.
 *
 * This file's memory goes with a Suspend Point (embed_state_layout.py's
 * list), as Bond's place, health and ammo do: a point saved with 5x ammo loads
 * paused, and one saved before the setting was raised loads as it was. Keep
 * nothing else here. */
#include "port_ra_hold.h"

static int sStage = -1;   /* the mission the flags below are of, -1 for the menus */
static int sNoclipHeld;   /* Allow Noclip was on in it */
static int sCapacityHeld; /* Ammo Capacity was above Original */
static int sPickupsHeld;  /* Ammo Pickups was */
static int sCooldownHeld; /* Damage Cooldown was */
static int sTrainHeld;    /* Train Patch was on */
static int sCutsceneHeld; /* Cutscene Actions was */

static void raHold(int *held, int *now)
{
    if (*now) {
        *held = 1;
    }
    *now = *held;
}

void portRaHoldMission(int stage, int *noclip, int *capacity, int *pickups, int *cooldown, int *train_patch,
                       int *cutscene_actions)
{
    /* a restarted mission passes through the menus' stage, so it is a new one here too */
    if (stage != sStage || stage < 0) {
        sStage = stage;
        sNoclipHeld = sCapacityHeld = sPickupsHeld = sCooldownHeld = 0;
        sTrainHeld = sCutsceneHeld = 0;
    }
    raHold(&sNoclipHeld, noclip);
    raHold(&sCapacityHeld, capacity);
    raHold(&sPickupsHeld, pickups);
    raHold(&sCooldownHeld, cooldown);
    raHold(&sTrainHeld, train_patch);
    raHold(&sCutsceneHeld, cutscene_actions);
}
