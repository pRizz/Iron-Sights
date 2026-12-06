/* Reload Speed (FORK-071): the player's reload runs slower (down to one
 * eighth) or faster, up to instant.
 *
 * The inherited reload (gunfire.c) is four first-person hand states: START
 * checks there is something to load, LOWER tilts the gun down (16 fields at
 * NTSC), SWAP plays the cock sound (17 fields and at least two ticks), and
 * RAISE refills the magazine on its first tick and brings the gun back up
 * (23 fields), about 0.93 s in all; the gun cannot fire until RAISE ends.
 * The pose is computed from each state's field timer, so advancing that
 * timer by a whole multiple of the fields plays the same motion faster.
 * Instant finishes every reload state on the tick it starts, through the
 * native refill and cock sound, so the gun fires again with no dip. A slow
 * setting divides the fields: the timer keeps whole fields, so each hand
 * carries the remainder to its next tick and the pose adds it as a fraction,
 * which keeps the slowed motion smooth instead of holding each pose.
 *
 * Only player reloads: guards reload through their own animations. Weapon
 * switches and the watch keep their speed. Demo playback keeps the native
 * reload, since recorded input expects it. */
#ifndef PORT_RELOAD_SPEED_H
#define PORT_RELOAD_SPEED_H

#include <ultra64.h>
#include <bondconstants.h>

#define PORT_RELOAD_SPEED_INSTANT 0 /* midas.ini reload_speed=0 */
#define PORT_RELOAD_SPEED_DEFAULT 1 /* the original speed */
#define PORT_RELOAD_SPEED_MAX 10
#define PORT_RELOAD_SPEED_SLOWEST (-8) /* midas.ini reload_speed=-8: one eighth */

/* The stored setting for any midas.ini or menu value: 0 (Instant), a
 * multiplier from 1 to PORT_RELOAD_SPEED_MAX, or a slow divisor written as
 * -2, -3, -4 or -8 (half, a third, a quarter, an eighth). -1 is the original
 * speed; -5 reads as -4 and -6 or below as -8, the nearer slow choice. */
static inline s32 portReloadSpeedClamp(s32 value)
{
    if (value == -1) return PORT_RELOAD_SPEED_DEFAULT;
    if (value == -5) return -4;
    if (value < -5) return PORT_RELOAD_SPEED_SLOWEST;
    return value > PORT_RELOAD_SPEED_MAX ? PORT_RELOAD_SPEED_MAX : value;
}

/* The slow divisor of a stored setting, or 1 when it is not slow. */
static inline s32 portReloadSpeedDivisor(s32 setting)
{
    return setting < -1 ? -setting : 1;
}

static inline s32 portReloadStateTimed(s32 state)
{
    return state == GUN_ANIM_STATE_RELOAD_LOWER || state == GUN_ANIM_STATE_RELOAD_SWAP
        || state == GUN_ANIM_STATE_RELOAD_RAISE;
}

/* Whether `setting` changes this tick's reload timing at all. */
static inline s32 portReloadSpeedScales(s32 setting, s32 demo, s32 state)
{
    return !demo && setting != PORT_RELOAD_SPEED_DEFAULT && setting != PORT_RELOAD_SPEED_INSTANT
        && portReloadStateTimed(state);
}

/* Fields a hand's state timer advances this tick: `clockTimer` scaled by the
 * multiplier while it reloads, unchanged otherwise. Instant needs no
 * scaling, since its reload states end on the tick they start. A slow
 * setting adds `*remainder` (the fields' share carried from the hand's last
 * tick, in units of 1/divisor), advances by the whole fields that makes and
 * keeps the rest in `*remainder`; anything else zeroes it. */
static inline s32 portReloadSpeedFieldsFor(s32 setting, s32 demo, s32 state, s32 clockTimer, s32 *remainder)
{
    s32 divisor, total;

    if (!portReloadSpeedScales(setting, demo, state))
    {
        *remainder = 0;
        return clockTimer;
    }
    divisor = portReloadSpeedDivisor(setting);
    if (divisor == 1)
    {
        *remainder = 0;
        return clockTimer * setting;
    }
    total = *remainder + clockTimer;
    *remainder = total % divisor;
    return total / divisor;
}

/* The timer a reload pose is drawn from: the whole fields plus the slow
 * remainder's fraction of a field. */
static inline f32 portReloadSpeedPoseFieldsFor(s32 setting, s32 fields, s32 remainder)
{
    return (f32) fields + (f32) remainder / (f32) portReloadSpeedDivisor(setting);
}

/* Whether a reload state ends on this tick whatever its timer says. */
static inline s32 portReloadInstantFor(s32 setting, s32 demo)
{
    return !demo && setting == PORT_RELOAD_SPEED_INSTANT;
}

/* Game side (port_reload_speed.c). */
s32 portReloadSpeedOptionGet(const char *key, s32 *value);
s32 portReloadSpeedOptionSet(const char *key, s32 value);
/* gunfire.c: the fields the current player's `hand` (GUNRIGHT or GUNLEFT)
 * advances its `state` timer this tick. */
s32 portReloadSpeedFields(s32 hand, s32 state, s32 clockTimer);
/* gunfire.c: the timer the current player's `hand` draws its `state` reload
 * pose from, `fields` plus a slow setting's fraction of a field. */
f32 portReloadSpeedPoseFields(s32 hand, s32 state, s32 fields);
/* gunfire.c: Instant is on and the reload ends now. */
s32 portReloadInstant(void);

#endif
