/* Reinforcements (FORK-081): the setting. The rules are in
 * port_reinforcements.h; the game hooks in port_reinforcements_game.c.
 * Relentless Bosses (FORK-119, port_boss_toughness.h) follows the
 * Reinforcements level, so its setting is kept here too. */
#include <string.h>
#include <str.h>
#include "port_reinforcements.h"
#include "port_boss_toughness.h"

static s32 reinforcements = PORT_REINFORCEMENTS_DEFAULT;
static s32 relentlessBosses = PORT_RELENTLESS_BOSSES_DEFAULT;

s32 portReinforcementsOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "relentless_bosses") == 0)
    {
        *value = relentlessBosses;
        return TRUE;
    }
    if (strcmp(key, "reinforcements") != 0) return FALSE;
    *value = reinforcements;
    return TRUE;
}

s32 portReinforcementsOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "relentless_bosses") == 0)
    {
        relentlessBosses = value != 0;
        return TRUE;
    }
    if (strcmp(key, "reinforcements") != 0) return FALSE;
    reinforcements = portReinforcementsClamp(value);
    return TRUE;
}

s32 portRelentlessBossesSetting(void)
{
    return relentlessBosses;
}

s32 portReinforcementsSetting(void)
{
    return reinforcements;
}
