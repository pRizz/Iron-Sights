/* Rumble while the game holds the motor (FORK-148). The game starts a motor
 * once and stops it when its own timer ends; held automatic fire keeps that
 * timer up without starting it again. Each start asks SDL for a burst with an
 * end, so that a stalled game cannot leave a pad shaking, and the input poll
 * renews the burst for as long as the game has the motor on. Pure. */
#ifndef PORT_RUMBLE_HOLD_H
#define PORT_RUMBLE_HOLD_H

#include <stdint.h>

#define PORT_RUMBLE_BURST_MS 500
/* Renewed with this much left: far more than a poll, even at 20 fps. */
#define PORT_RUMBLE_RENEW_MS 250

/* 1 when a burst that ends at `untilMs` is due to be renewed; `held` is
 * whether the game has started this motor and not stopped it. The clock is
 * SDL's in 32 bits, which wraps. */
static inline int32_t portRumbleRenewDue(int32_t held, uint32_t nowMs,
                                         uint32_t untilMs)
{
    return held && (int32_t) (untilMs - nowMs) < PORT_RUMBLE_RENEW_MS;
}

#endif
