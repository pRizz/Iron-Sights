/* Ammo Capacity (FORK-099): the setting and the gunfire.c hook. The rules are
 * in port_ammo_capacity.h. */
#include <string.h>
#include <str.h>
#include "port_ammo_capacity.h"

extern s32 get_is_ramrom_flag(void);

static s32 ammoCapacity = PORT_AMMO_CAPACITY_DEFAULT;

s32 portAmmoCapacityOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "ammo_capacity") != 0) return FALSE;
    *value = ammoCapacity;
    return TRUE;
}

s32 portAmmoCapacityOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "ammo_capacity") != 0) return FALSE;
    ammoCapacity = portAmmoCapacityClamp(value);
    return TRUE;
}

s32 portAmmoCapacityMax(s32 type, s32 original)
{
    return portAmmoCapacityMaxFor(ammoCapacity, get_is_ramrom_flag() != 0, type, original);
}
