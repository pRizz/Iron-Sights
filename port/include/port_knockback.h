/* Knockback (FORK-137): how far a hit pushes the player.
 *
 * The inherited game pushes the player away from every hit that takes health
 * or armour (bondview2.c, record_damage_kills): bondshotspeed gains 2 units a
 * tick along the hit's direction, which every source passes one unit long, so
 * a bullet and a rocket push alike. The movement code (bondview2.c, before
 * the tank) adds that push to the walking speed each tick and takes
 * 0.06666667 a tick off its length until it is gone, about 30 ticks. In solo
 * play a push is added only when no damage flash is showing, so pushes do not
 * stack.
 *
 * The setting scales the distance: the push and the rate it fades both
 * scale, so it lasts the same time and 2x goes twice as far (scaling the
 * push alone would go four times as far and last twice as long). None adds
 * no push; a push left over from before the setting changed fades at the
 * original rate. Demo playback keeps the original push, since its recorded
 * input expects the movement it made. */
#ifndef PORT_KNOCKBACK_H
#define PORT_KNOCKBACK_H

#include <ultra64.h>

#define PORT_KNOCKBACK_NONE 0    /* midas.ini knockback=0 */
#define PORT_KNOCKBACK_DEFAULT 1 /* the original push */
#define PORT_KNOCKBACK_HALF -2   /* 1/2x */
#define PORT_KNOCKBACK_MAX 10    /* the largest multiplier */

/* The stored setting for any midas.ini or menu value: 0 (None), -2 (1/2x)
 * or a multiplier from 1 to 10. -1 reads as the original and anything lower
 * than -2 as 1/2x, so the menu can always name the value. */
static inline s32 portKnockbackClamp(s32 value)
{
    if (value > PORT_KNOCKBACK_MAX) return PORT_KNOCKBACK_MAX;
    if (value <= PORT_KNOCKBACK_HALF) return PORT_KNOCKBACK_HALF;
    return value == -1 ? PORT_KNOCKBACK_DEFAULT : value;
}

/* How much the push of a hit is scaled. */
static inline f32 portKnockbackScaleFor(s32 setting, s32 demo)
{
    if (demo) return 1.0f;
    if (setting == PORT_KNOCKBACK_HALF) return 0.5f;
    return (f32)setting;
}

/* How much the rate a push fades is scaled: as the push, so it lasts the
 * same time, except under None, where a push left over fades as before
 * instead of never. */
static inline f32 portKnockbackDecayFor(s32 setting, s32 demo)
{
    const f32 scale = portKnockbackScaleFor(setting, demo);

    return scale > 0.0f ? scale : 1.0f;
}

/* Game side (port_knockback.c). */
s32 portKnockbackOptionGet(const char *key, s32 *value);
s32 portKnockbackOptionSet(const char *key, s32 value);
/* bondview2.c: the push and fade scales under the setting and demo playback. */
f32 portKnockbackScale(void);
f32 portKnockbackDecay(void);

#endif
