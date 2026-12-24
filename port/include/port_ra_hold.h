/* RetroAchievements fair play: the settings whose pause holds for the
 * mission (FORK-136; owner decisions, 2026-12-23).
 *
 * What Allow Noclip, Ammo Capacity, Ammo Pickups and Damage Cooldown give is
 * kept once the setting is put back: the ground flown over, the ammo carried,
 * the health not lost. So a mission
 * played with one of them on, or above Original, at any time stays paused
 * until the next one. Pure: no game. */
#ifndef PORT_RA_HOLD_H
#define PORT_RA_HOLD_H

#ifdef __cplusplus
extern "C" {
#endif

/* One look, once a tick. STAGE is the mission in play, or -1 in the menus,
 * where nothing is held. Each flag is not 0 while its setting pauses, and
 * comes back 1 also when it did earlier in this mission. */
void portRaHoldMission(int stage, int *noclip, int *capacity, int *pickups, int *cooldown);

#ifdef __cplusplus
}
#endif

#endif
