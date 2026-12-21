/* Ammo Capacity (FORK-099): how much of each weapon ammo type the player can
 * carry.
 *
 * The inherited game caps each ammo type at its ammo_related[].MaxAmmo
 * (src/game/gun.c): 800 9 mm rounds, 400 rifle rounds, 200 magnum rounds,
 * 100 shotgun shells and Golden Gun bullets, 12 grenades and grenade rounds,
 * 10 of each mine kind and of throwing knives, 3 rockets. Every reader of
 * that cap (gunfire.c: give_cur_player_ammo, get_max_ammo_for_type,
 * get_max_ammo_for_weapon, set_max_ammo_for_cur_player) asks
 * portAmmoCapacityMax instead, so the cap that limits a pickup, decides
 * whether a full player leaves a gun or crate on the floor, and fills the
 * Max Ammo and Infinite Ammo cheats is the same one.
 *
 * A multiplier scales every weapon ammo type alike (AMMO_9MM through
 * AMMO_GGUN, explosives included); a divisor (-2 for 1/2x, -4 for 1/4x)
 * divides each, rounding down but never below one, so a type the player
 * could carry stays one the player can carry (3 rockets become 1 at both);
 * Unlimited raises each to
 * PORT_AMMO_CAPACITY_UNLIMITED_MAX, which no level holds. Gadgets and mission
 * items (darts and later, the watch laser, the tank) keep theirs. Demo
 * playback keeps the original caps, since its recorded input expects the
 * pickups it made. */
#ifndef PORT_AMMO_CAPACITY_H
#define PORT_AMMO_CAPACITY_H

#include <ultra64.h>
#include <bondconstants.h>

#define PORT_AMMO_CAPACITY_UNLIMITED 0 /* midas.ini ammo_capacity=0 */
#define PORT_AMMO_CAPACITY_DEFAULT 1   /* the original caps */
#define PORT_AMMO_CAPACITY_MAX 10
#define PORT_AMMO_CAPACITY_MIN -4      /* the smallest divisor, 1/4x */
#define PORT_AMMO_CAPACITY_UNLIMITED_MAX 1000000

/* The stored setting for any midas.ini or menu value: 0 (Unlimited), a
 * divisor the menu lists (-2 or PORT_AMMO_CAPACITY_MIN), or a multiplier
 * from 1 to PORT_AMMO_CAPACITY_MAX. -1 reads as the original, -3 as 1/2x and
 * anything lower than -4 as 1/4x, so the menu can always name the value. */
static inline s32 portAmmoCapacityClamp(s32 value)
{
    if (value > PORT_AMMO_CAPACITY_MAX) return PORT_AMMO_CAPACITY_MAX;
    if (value < PORT_AMMO_CAPACITY_MIN) return PORT_AMMO_CAPACITY_MIN;
    if (value == -1) return PORT_AMMO_CAPACITY_DEFAULT;
    return value == -3 ? -2 : value;
}

/* Whether the setting reaches ammo type `type`: the weapon ammo of solo and
 * multiplayer, not gadgets or mission items. */
static inline s32 portAmmoCapacityScales(s32 type)
{
    return type >= AMMO_9MM && type <= AMMOTYPE_GLOBAL_MAX;
}

/* The cap of ammo type `type`, whose original cap is `original`. */
static inline s32 portAmmoCapacityMaxFor(s32 setting, s32 demo, s32 type, s32 original)
{
    if (demo || setting == PORT_AMMO_CAPACITY_DEFAULT || original <= 0 || !portAmmoCapacityScales(type))
    {
        return original;
    }
    if (setting == PORT_AMMO_CAPACITY_UNLIMITED) return PORT_AMMO_CAPACITY_UNLIMITED_MAX;
    if (setting < 0) return original / -setting > 1 ? original / -setting : 1;
    return original * setting;
}

/* Game side (port_ammo_capacity.c). */
s32 portAmmoCapacityOptionGet(const char *key, s32 *value);
s32 portAmmoCapacityOptionSet(const char *key, s32 value);
/* gunfire.c: the cap of `type` under the setting and demo playback. */
s32 portAmmoCapacityMax(s32 type, s32 original);

#endif
