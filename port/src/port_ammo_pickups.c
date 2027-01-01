/* Ammo Pickups (FORK-135): the setting and the propobj.c hook. The rules are
 * in port_ammo_pickups.h. */
#include <string.h>
#include <str.h>
#include "port_ammo_pickups.h"

extern s32 get_is_ramrom_flag(void);
extern s32 get_cur_playernum(void);

static s32 ammoPickups = PORT_AMMO_PICKUPS_DEFAULT;
/* The share below one round each player is owed per ammo type under a
 * divisor; cleared when the setting changes, so it always counts in the
 * current divisor's parts. */
static s32 ammoPickupsCarry[PORT_AMMO_PICKUPS_PLAYERS][AMMOTYPE_GLOBAL_MAX + 1];

s32 portAmmoPickupsOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "ammo_pickups") != 0) return FALSE;
    *value = ammoPickups;
    return TRUE;
}

s32 portAmmoPickupsOptionSet(const char *key, s32 value)
{
    s32 next;

    if (strcmp(key, "ammo_pickups") != 0) return FALSE;
    next = portAmmoPickupsClamp(value);
    if (next != ammoPickups) memset(ammoPickupsCarry, 0, sizeof(ammoPickupsCarry));
    ammoPickups = next;
    return TRUE;
}

s32 portAmmoPickupsScale(s32 type, s32 qty)
{
    s32 player = get_cur_playernum();
    s32 spare = 0;
    s32 *carry = &spare;

    if (player >= 0 && player < PORT_AMMO_PICKUPS_PLAYERS && portAmmoPickupsScales(type))
    {
        carry = &ammoPickupsCarry[player][type];
    }
    return portAmmoPickupsScaleFor(ammoPickups, get_is_ramrom_flag() != 0, type, qty, carry);
}

void portAmmoPickupsSwap(s32 a, s32 b)
{
    s32 kept[AMMOTYPE_GLOBAL_MAX + 1];

    if (a < 0 || b < 0 || a >= PORT_AMMO_PICKUPS_PLAYERS || b >= PORT_AMMO_PICKUPS_PLAYERS) return;
    memcpy(kept, ammoPickupsCarry[a], sizeof(kept));
    memmove(ammoPickupsCarry[a], ammoPickupsCarry[b], sizeof(kept));
    memcpy(ammoPickupsCarry[b], kept, sizeof(kept));
}
