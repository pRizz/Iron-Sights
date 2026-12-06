/* Reload Speed (FORK-071): the setting and the gunfire.c hooks. The rules
 * are in port_reload_speed.h. */
#include <string.h>
#include <str.h>
#include "port_reload_speed.h"

extern s32 get_is_ramrom_flag(void);
extern s32 get_cur_playernum(void);

#define RELOAD_SPEED_PLAYERS 4
#define RELOAD_SPEED_HANDS 2

static s32 reloadSpeed = PORT_RELOAD_SPEED_DEFAULT;

/* A slow setting's carried share of a field, for each player's hand, and the
 * state it belongs to: a new state starts with none. */
static struct
{
    s32 state;
    s32 remainder;
} reloadSlow[RELOAD_SPEED_PLAYERS][RELOAD_SPEED_HANDS];

s32 portReloadSpeedOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "reload_speed") != 0) return FALSE;
    *value = reloadSpeed;
    return TRUE;
}

s32 portReloadSpeedOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "reload_speed") != 0) return FALSE;
    reloadSpeed = portReloadSpeedClamp(value);
    return TRUE;
}

static s32 reloadSlowValid(s32 player, s32 hand)
{
    return player >= 0 && player < RELOAD_SPEED_PLAYERS && hand >= 0 && hand < RELOAD_SPEED_HANDS;
}

s32 portReloadSpeedFields(s32 hand, s32 state, s32 clockTimer)
{
    const s32 player = get_cur_playernum();
    s32 none = 0;
    s32 *remainder = &none;

    if (reloadSlowValid(player, hand))
    {
        if (reloadSlow[player][hand].state != state)
        {
            reloadSlow[player][hand].state = state;
            reloadSlow[player][hand].remainder = 0;
        }
        remainder = &reloadSlow[player][hand].remainder;
    }
    return portReloadSpeedFieldsFor(reloadSpeed, get_is_ramrom_flag() != 0, state, clockTimer, remainder);
}

f32 portReloadSpeedPoseFields(s32 hand, s32 state, s32 fields)
{
    const s32 player = get_cur_playernum();

    if (!reloadSlowValid(player, hand) || reloadSlow[player][hand].state != state)
    {
        return (f32) fields;
    }
    return portReloadSpeedPoseFieldsFor(reloadSpeed, fields, reloadSlow[player][hand].remainder);
}

s32 portReloadInstant(void)
{
    return portReloadInstantFor(reloadSpeed, get_is_ramrom_flag() != 0);
}
