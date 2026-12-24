/* RetroAchievements fair play: the ammo settings hold for the mission
 * (port_ra_hold.h, FORK-136). Pure.
 *
 * This file's memory goes with a Suspend Point (embed_state_layout.py's
 * list), as the ammo itself does: a point saved with 5x ammo loads paused,
 * and one saved before the setting was raised loads as it was. Keep nothing
 * else here. */
#include "port_ra_hold.h"

static int sStage = -1;   /* the mission the flags below are of, -1 for the menus */
static int sCapacityHeld; /* Ammo Capacity was above Original in it */
static int sPickupsHeld;  /* Ammo Pickups was */

void portRaHoldAmmo(int stage, int *capacity, int *pickups)
{
    /* a restarted mission passes through the menus' stage, so it is a new one here too */
    if (stage != sStage || stage < 0) {
        sStage = stage;
        sCapacityHeld = sPickupsHeld = 0;
    }
    if (*capacity) {
        sCapacityHeld = 1;
    }
    if (*pickups) {
        sPickupsHeld = 1;
    }
    *capacity = sCapacityHeld;
    *pickups = sPickupsHeld;
}
