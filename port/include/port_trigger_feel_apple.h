/* DualSense adaptive triggers (FORK-127): Apple's GameController framework,
 * which sets trigger effects where SDL cannot (on Apple TV SDL's controller
 * driver refuses them). Pure C declarations; port_trigger_feel_apple.m. */
#ifndef PORT_TRIGGER_FEEL_APPLE_H
#define PORT_TRIGGER_FEEL_APPLE_H

#include <stdint.h>

#include "port_trigger_feel.h"

/* 1 when exactly one DualSense is connected through the framework. With
 * two there is no sure way to pair one to an SDL slot, so neither gets
 * effects. */
int32_t portTrigAppleAvailable(void);

/* Set `fx` on that DualSense's right or left trigger. */
void portTrigAppleSend(int32_t rightTrigger, const PortTrigFx *fx);

/* What the trigger reports about the Weapon effect's break: FIRED once the
 * trigger is past it, NONE before it, UNKNOWN in other modes. */
PortTrigAppleStatus portTrigAppleStatus(int32_t rightTrigger);

#endif
