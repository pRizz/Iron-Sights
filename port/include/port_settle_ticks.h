/* Settled-projectile slide at raised tick rates (FORK-070).
 *
 * When a thrown object stops bouncing, objSettle (propobj.c) sets how fast it
 * turns flat from how far it spun over the last tick, divided by the tick's
 * step, and objectTick then slides it a whole field per pass. The spin only
 * advances on whole-field ticks (g_ClockTimer), so above 60 Hz a settle on an
 * in-between tick saw no spin (the slowest turn, so a longer frictionless
 * slide). This measures it per field, as at 60 Hz; at 60 Hz nothing changes.
 * The slide's friction is upstream 1.1.0's GRENADE_SLIDE_CADENCE. */
#ifndef PORT_SETTLE_TICKS_H
#define PORT_SETTLE_TICKS_H

#include <ultra64.h>
#include <bondtypes.h>

/* A projectile's x axis before its last whole-field spin, and the fields
 * that spin covered (0: none seen yet). */
typedef struct PortSettleSpin {
    coord3d before;
    s32 fields;
} PortSettleSpin;

/* Fields of friction (Projectile.unk94) a landed grenade loses on each field
 * of its slide, at any tick rate: propobj.c's GRENADE_SLIDE_CADENCE, for the
 * Projectile Arc (FORK-069). A demo keeps its recorded step there. */
#define PORT_SETTLE_SLIDE_CADENCE 3.0f

/* At the start of an airborne tick: a tick that spins it (g_ClockTimer > 0)
 * records the axis it spins from. */
static inline void portSettleSpinRecord(PortSettleSpin *rec, s32 clockTimer, const coord3d *axis)
{
    if (clockTimer <= 0) return;
    rec->before = *axis;
    rec->fields = clockTimer;
}

/* objSettle's previous axis and step. Above 60 Hz they are the last
 * whole-field spin's (or, before any, the current axis over one field). */
static inline void portSettleSpinPick(const PortSettleSpin *rec, s32 raised, const coord3d *axis, f32 timerDelta,
                                      coord3d *prev, f32 *step)
{
    if (!raised)
    {
        *prev = *axis;
        *step = timerDelta;
    }
    else if (rec->fields > 0)
    {
        *prev = rec->before;
        *step = (f32) rec->fields;
    }
    else
    {
        *prev = *axis;
        *step = 1.0f;
    }
}

/* The game side (port_settle_ticks.c). */
void portSettleSpinNote(Projectile *projectile, const coord3d *axisBefore);
void portSettleSpinPrevious(Projectile *projectile, const coord3d *axis, coord3d *prev, f32 *step);

#endif
