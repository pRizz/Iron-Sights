/* Damage Cooldown (FORK-143): the setting, each player's timer and the hooks.
 * The rules are in port_damage_cooldown.h. */
#include <string.h>
#include <str.h>
#include "port_damage_cooldown.h"

extern s32 get_is_ramrom_flag(void);

static s32 damageCooldown = PORT_DAMAGE_COOLDOWN_DEFAULT;

/* Ticks since the player's last hit that counted, -1 when not protected, and
 * the game's own length for that hit. Kept at Original too, so that a change
 * of the setting takes effect at once. */
typedef struct CooldownTimer { s32 elapsed; s32 base; } CooldownTimer;
static CooldownTimer cooldownTimers[PORT_DAMAGE_COOLDOWN_PLAYERS] = {
    { -1, 0 }, { -1, 0 }, { -1, 0 }, { -1, 0 },
};

s32 portDamageCooldownOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "damage_cooldown") != 0) return FALSE;
    *value = damageCooldown;
    return TRUE;
}

s32 portDamageCooldownOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "damage_cooldown") != 0) return FALSE;
    damageCooldown = portDamageCooldownClamp(value);
    return TRUE;
}

s32 portDamageCooldownChanged(void)
{
    return damageCooldown != PORT_DAMAGE_COOLDOWN_DEFAULT && get_is_ramrom_flag() == 0;
}

/* The tick of the timer that decides, -1 when the player is not protected. */
static s32 cooldownNow(s32 player, s32 showtime)
{
    if (!portDamageCooldownChanged()) return showtime;
    if (damageCooldown == PORT_DAMAGE_COOLDOWN_NONE) return -1;
    return cooldownTimers[player].elapsed;
}

s32 portDamageCooldownRunning(s32 player, s32 showtime)
{
    return cooldownNow(player, showtime) >= 0;
}

s32 portDamageCooldownBlocks(s32 player, s32 players, s32 showtime)
{
    const s32 now = cooldownNow(player, showtime);

    return now > 0 || (now == 0 && players < 2);
}

void portDamageCooldownHit(s32 player)
{
    cooldownTimers[player].elapsed = 0;
}

void portDamageCooldownTick(s32 player, s32 base, s32 delta)
{
    if (base < 0)
    {
        cooldownTimers[player].elapsed = -1;
        return;
    }
    /* the hit's own tick sets the length, as the game sets damagetype */
    if (cooldownTimers[player].elapsed == 0) cooldownTimers[player].base = base;
    cooldownTimers[player].elapsed = portDamageCooldownStepFor(cooldownTimers[player].elapsed,
        portDamageCooldownLimitFor(damageCooldown, cooldownTimers[player].base), delta);
}

void portDamageCooldownReset(s32 player)
{
    cooldownTimers[player].elapsed = -1;
}

void portDamageCooldownSwap(s32 a, s32 b)
{
    CooldownTimer kept;

    if (a < 0 || b < 0 || a >= PORT_DAMAGE_COOLDOWN_PLAYERS || b >= PORT_DAMAGE_COOLDOWN_PLAYERS) return;
    kept = cooldownTimers[a];
    cooldownTimers[a] = cooldownTimers[b];
    cooldownTimers[b] = kept;
}
