/* Damage Cooldown (FORK-143): how long a hit protects the player from the next.
 *
 * The inherited game counts a hit only while no damage flash is running
 * (bondview2.c, record_damage_kills: damageshowtime below 0; in multiplayer
 * also on its first tick, so that two hits at once both count). The same
 * timer draws the flash, hides the crosshair and the ammo count, keeps a
 * solo player from firing, lets a hit push the player (FORK-137) and stops
 * guards and drone guns from building up their next hit. It runs 30 ticks
 * at high health and up to 60 at the lowest (g_DamageTypes).
 *
 * The setting changes the protection alone, so it has a timer of its own,
 * which starts at each hit that counts and is as long as the game's times
 * the setting. The game's timer keeps its length, and a hit that counts
 * while it runs does not start it again: otherwise None would keep a
 * player under steady fire from ever firing back. At Original, and in demo
 * playback, the game's own timer decides, as before. */
#ifndef PORT_DAMAGE_COOLDOWN_H
#define PORT_DAMAGE_COOLDOWN_H

#include <ultra64.h>

#define PORT_DAMAGE_COOLDOWN_NONE 0    /* midas.ini damage_cooldown=0 */
#define PORT_DAMAGE_COOLDOWN_DEFAULT 1 /* the game's own */
#define PORT_DAMAGE_COOLDOWN_HALF -2   /* 1/2x */
#define PORT_DAMAGE_COOLDOWN_MAX 10    /* the largest multiplier */
#define PORT_DAMAGE_COOLDOWN_PLAYERS 4

/* The stored setting for any midas.ini or menu value: 0 (None), -2 (1/2x)
 * or a multiplier from 1 to 10. -1 reads as the original and anything lower
 * than -2 as 1/2x, so the menu can always name the value. */
static inline s32 portDamageCooldownClamp(s32 value)
{
    if (value > PORT_DAMAGE_COOLDOWN_MAX) return PORT_DAMAGE_COOLDOWN_MAX;
    if (value <= PORT_DAMAGE_COOLDOWN_HALF) return PORT_DAMAGE_COOLDOWN_HALF;
    return value == -1 ? PORT_DAMAGE_COOLDOWN_DEFAULT : value;
}

/* The last tick of the protection, BASE being the game's own; -1 for none. */
static inline s32 portDamageCooldownLimitFor(s32 setting, s32 base)
{
    if (setting == PORT_DAMAGE_COOLDOWN_NONE) return -1;
    return setting == PORT_DAMAGE_COOLDOWN_HALF ? base / 2 : base * setting;
}

/* The timer a tick later, stepped as the game steps damageshowtime: it runs
 * past the limit, then ends at -1. */
static inline s32 portDamageCooldownStepFor(s32 elapsed, s32 limit, s32 delta)
{
    if (elapsed < 0) return -1;
    return limit >= elapsed ? elapsed + delta : -1;
}

/* Game side (port_damage_cooldown.c). SHOWTIME is the player's damageshowtime. */
s32 portDamageCooldownOptionGet(const char *key, s32 *value);
s32 portDamageCooldownOptionSet(const char *key, s32 value);
/* 1 while the setting, and not the game's own timer, decides. */
s32 portDamageCooldownChanged(void);
/* chraction.c, propobj.c: guards and drone guns hold their next hit. */
s32 portDamageCooldownRunning(s32 player, s32 showtime);
/* bondview2.c: whether a hit now is ignored. */
s32 portDamageCooldownBlocks(s32 player, s32 players, s32 showtime);
/* bondview2.c: a hit counted. */
void portDamageCooldownHit(s32 player);
/* bondview2.c, once a tick: BASE is the game's own length at the player's
 * health, or -1 when dead, which ends the protection. */
void portDamageCooldownTick(s32 player, s32 base, s32 delta);
/* player.c: a player is made. */
void portDamageCooldownReset(s32 player);
/* game_swop.c: two players trade bodies, and the protection goes with the body. */
void portDamageCooldownSwap(s32 a, s32 b);

#endif
