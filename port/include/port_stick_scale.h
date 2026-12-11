#ifndef PORT_STICK_SCALE_H
#define PORT_STICK_SCALE_H

/*
 * Controller stick sensitivity (FORK-126). Three midas.ini [input] keys scale
 * a stick's deflection after its deadzone:
 *
 *   stick_scale       Stick Sensitivity: both sticks (upstream's).
 *   stick_scale_look  Look Sensitivity: the Look stick only.
 *   stick_scale_ads   ADS Sensitivity: the Look stick again while its player
 *                     aims (ADS, or the original aim mode's crosshair).
 *
 * The Move stick takes only Stick Sensitivity, so turning the Look ones down
 * never stops the Move stick reaching full deflection (a run). A Look value
 * at or below zero, which only a hand-edited midas.ini can hold, reads as 1.
 */
static inline float portStickScaleFor(float stick, float look, float ads, int isLook, int aiming)
{
    float scale = stick;

    if (!isLook)
    {
        return scale;
    }
    scale *= (look > 0.0f) ? look : 1.0f;
    if (aiming)
    {
        scale *= (ads > 0.0f) ? ads : 1.0f;
    }
    return scale;
}

/* port_stick_aim.c: reports whether the current player aims, each tick */
void portStickAimTick(void);

#endif
