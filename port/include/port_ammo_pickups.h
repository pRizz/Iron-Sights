/* Ammo Pickups (FORK-135): how much ammo each pickup gives.
 *
 * The inherited game gives a fixed amount per pickup (propobj.c): an ammo box
 * (get_ammo_in_magazine) and a gun on the floor (ammo_collected_from_weapon)
 * give 10 9 mm or rifle rounds, 5 shotgun shells or magnum rounds, 3 Golden
 * Gun bullets and so on, and a mixed crate gives what each of its slots
 * holds. In solo play those amounts are first multiplied by the difficulty's
 * g_SoloAmmoMultiplier (2 on Agent, 1.5 on Secret Agent, 1 above). This
 * setting scales the result once more, at the three pickup sites.
 *
 * A positive setting multiplies; a negative one from -2 to -4 divides, and
 * the share below one round is carried, per player and ammo type, to that
 * type's next pickup, so 1/2x gives a grenade every second pickup instead of
 * rounding single grenades, mines and rockets away. None gives nothing.
 * Only weapon ammo scales (AMMO_9MM through AMMO_GGUN, explosives included);
 * gadgets and mission items keep their amounts. The starting loadout, the
 * weapon case and the cheats never pass through these sites. Demo playback
 * keeps the original amounts, since its recorded input expects the pickups it
 * made. */
#ifndef PORT_AMMO_PICKUPS_H
#define PORT_AMMO_PICKUPS_H

#include <ultra64.h>
#include <bondconstants.h>

#define PORT_AMMO_PICKUPS_NONE 0     /* midas.ini ammo_pickups=0 */
#define PORT_AMMO_PICKUPS_DEFAULT 1  /* the original amounts */
#define PORT_AMMO_PICKUPS_MAX 10     /* the largest multiplier */
#define PORT_AMMO_PICKUPS_MIN -4     /* the smallest divisor, 1/4x */
#define PORT_AMMO_PICKUPS_PLAYERS 4

/* The stored setting for any midas.ini or menu value: 0 (None), a divisor
 * the menu lists (-2 or -4), or a multiplier from 1 to 10. -1 reads as the
 * original, -3 as 1/2x and anything lower than -4 as 1/4x, so the menu can
 * always name the value. */
static inline s32 portAmmoPickupsClamp(s32 value)
{
    if (value > PORT_AMMO_PICKUPS_MAX) return PORT_AMMO_PICKUPS_MAX;
    if (value < PORT_AMMO_PICKUPS_MIN) return PORT_AMMO_PICKUPS_MIN;
    if (value == -1) return PORT_AMMO_PICKUPS_DEFAULT;
    return value == -3 ? -2 : value;
}

/* Whether the setting reaches ammo type `type`: weapon ammo, not gadgets or
 * mission items. */
static inline s32 portAmmoPickupsScales(s32 type)
{
    return type >= AMMO_9MM && type <= AMMOTYPE_GLOBAL_MAX;
}

/* The amount a pickup of `qty` rounds of `type` gives. Under a divisor,
 * `*carry` holds the share below one round left from this type's earlier
 * pickups; it is read and updated only then. */
static inline s32 portAmmoPickupsScaleFor(s32 setting, s32 demo, s32 type, s32 qty, s32 *carry)
{
    s32 divisor;
    s32 total;

    if (demo || setting == PORT_AMMO_PICKUPS_DEFAULT || qty <= 0 || !portAmmoPickupsScales(type))
    {
        return qty;
    }
    if (setting == PORT_AMMO_PICKUPS_NONE) return 0;
    if (setting > 0) return qty * setting;
    divisor = -setting;
    total = qty + *carry;
    *carry = total % divisor;
    return total / divisor;
}

/* Game side (port_ammo_pickups.c). */
s32 portAmmoPickupsOptionGet(const char *key, s32 *value);
s32 portAmmoPickupsOptionSet(const char *key, s32 value);
/* propobj.c: the amount a pickup of `qty` rounds of `type` gives the current
 * player under the setting and demo playback. */
s32 portAmmoPickupsScale(s32 type, s32 qty);

/* game_swop.c: two players trade bodies, and the share below one round goes
 * with the body, as its ammo does. */
void portAmmoPickupsSwap(s32 a, s32 b);

#endif
