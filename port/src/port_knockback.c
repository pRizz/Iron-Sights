/* Knockback (FORK-137): the setting and the bondview2.c hooks. The rules are
 * in port_knockback.h. */
#include <string.h>
#include <str.h>
#include "port_knockback.h"

extern s32 get_is_ramrom_flag(void);

static s32 knockback = PORT_KNOCKBACK_DEFAULT;

s32 portKnockbackOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "knockback") != 0) return FALSE;
    *value = knockback;
    return TRUE;
}

s32 portKnockbackOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "knockback") != 0) return FALSE;
    knockback = portKnockbackClamp(value);
    return TRUE;
}

f32 portKnockbackScale(void)
{
    return portKnockbackScaleFor(knockback, get_is_ramrom_flag() != 0);
}

f32 portKnockbackDecay(void)
{
    return portKnockbackDecayFor(knockback, get_is_ramrom_flag() != 0);
}
