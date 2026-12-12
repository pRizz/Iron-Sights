/* DualSense adaptive triggers (FORK-127): sends PortTrigFx effects through
 * GCDualSenseAdaptiveTrigger and reads its status. Apple TV only for now:
 * whether it clashes with SDL's own DualSense driver on macOS is still to be
 * tried on the owner's Mac (the plan's Task 6). */
#import <GameController/GameController.h>

#include "port_trigger_feel_apple.h"

/* The pad's ten zones (0-9) as Apple's 0-1 trigger positions, and its
 * strengths (1-8) as 0-1. */
#define TRIG_APPLE_ZONE_LAST 9.0f
#define TRIG_APPLE_STRENGTH_MAX 8.0f
/* Apple's vibration frequency is 0-1 with no unit; the top of the range the
 * rattle uses (40 Hz) is taken as 1 until the pad is measured. */
#define TRIG_APPLE_RATTLE_HZ_MAX 40.0f

static GCDualSenseGamepad *trigAppleOnlyDualSense(void)
    API_AVAILABLE(macos(11.3), tvos(14.5))
{
    GCDualSenseGamepad *only = nil;

    for (GCController *controller in [GCController controllers])
    {
        GCPhysicalInputProfile *profile = controller.physicalInputProfile;
        if (![profile isKindOfClass:[GCDualSenseGamepad class]]) continue;
        if (only != nil) return nil;
        only = (GCDualSenseGamepad *) profile;
    }
    return only;
}

static GCDualSenseAdaptiveTrigger *trigAppleTrigger(int32_t rightTrigger)
    API_AVAILABLE(macos(11.3), tvos(14.5))
{
    GCDualSenseGamepad *pad = trigAppleOnlyDualSense();
    if (pad == nil) return nil;
    return rightTrigger ? pad.rightTrigger : pad.leftTrigger;
}

int32_t portTrigAppleAvailable(void)
{
    if (@available(macOS 11.3, tvOS 14.5, *))
    {
        @autoreleasepool
        {
            return trigAppleOnlyDualSense() != nil;
        }
    }
    return 0;
}

void portTrigAppleSend(int32_t rightTrigger, const PortTrigFx *fx)
{
    if (@available(macOS 11.3, tvOS 14.5, *))
    {
        @autoreleasepool
        {
            GCDualSenseAdaptiveTrigger *trigger = trigAppleTrigger(rightTrigger);
            if (trigger == nil) return;

            const float start = (float) fx->start / TRIG_APPLE_ZONE_LAST;
            const float strength = (float) fx->strength / TRIG_APPLE_STRENGTH_MAX;
            switch (fx->mode)
            {
                case PORT_TRIG_FX_WEAPON:
                    [trigger setModeWeaponWithStartPosition:start
                                                endPosition:(float) fx->end / TRIG_APPLE_ZONE_LAST
                                          resistiveStrength:strength];
                    break;
                case PORT_TRIG_FX_VIBRATION:
                    [trigger setModeVibrationWithStartPosition:start
                                                     amplitude:strength
                                                     frequency:(float) fx->frequency / TRIG_APPLE_RATTLE_HZ_MAX];
                    break;
                default:
                    [trigger setModeOff];
                    break;
            }
        }
    }
}

PortTrigAppleStatus portTrigAppleStatus(int32_t rightTrigger)
{
    if (@available(macOS 11.3, tvOS 14.5, *))
    {
        @autoreleasepool
        {
            GCDualSenseAdaptiveTrigger *trigger = trigAppleTrigger(rightTrigger);
            if (trigger == nil) return PORT_TRIG_APPLE_UNKNOWN;
            switch (trigger.status)
            {
                case GCDualSenseAdaptiveTriggerStatusWeaponFired:
                    return PORT_TRIG_APPLE_FIRED;
                case GCDualSenseAdaptiveTriggerStatusWeaponReady:
                case GCDualSenseAdaptiveTriggerStatusWeaponFiring:
                    return PORT_TRIG_APPLE_NONE;
                default:
                    return PORT_TRIG_APPLE_UNKNOWN;
            }
        }
    }
    return PORT_TRIG_APPLE_UNKNOWN;
}
