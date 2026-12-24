/* RetroAchievements fair play: the ammo settings hold for the mission
 * (FORK-136; owner decision, 2026-12-23).
 *
 * Ammo taken with Ammo Capacity or Ammo Pickups above Original is still
 * carried after the setting is put back, so a mission played with either
 * raised at any time stays paused until the next one. Pure: no game. */
#ifndef PORT_RA_HOLD_H
#define PORT_RA_HOLD_H

#ifdef __cplusplus
extern "C" {
#endif

/* One look, once a tick. STAGE is the mission in play, or -1 in the menus,
 * where nothing is held. Each flag is 1 while its setting is above Original,
 * and comes back 1 also when it was so earlier in this mission. */
void portRaHoldAmmo(int stage, int *capacity, int *pickups);

#ifdef __cplusplus
}
#endif

#endif
