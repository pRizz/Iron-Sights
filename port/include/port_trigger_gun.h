/* DualSense adaptive triggers (FORK-127): the game's side. gunfire.c calls
 * portTrigGunTick once a gun tick for the current player. */
#ifndef PORT_TRIGGER_GUN_H
#define PORT_TRIGGER_GUN_H

#include <stdint.h>

/* Note the gun that fires next for the current player. `dualHold` is 1
 * once a held trigger has passed the dual-wield swap time, when a hold
 * fires both guns. */
void portTrigGunTick(int32_t dualHold);

/* Reload Feel: the current player's gun clicked (a reload or a draw);
 * gunfire.c calls it beside the click's sound. */
void portTrigGunClick(void);

#endif
