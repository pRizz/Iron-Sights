/* Debug Aim Assist Cone (FORK-109): draws what ADS Aim Assist looks at, for
 * tuning its levels by eye.
 *
 * Off by default ([display] show_aim_assist_cone, beside ADS Aim Assist). It
 * draws nothing while ADS Aim Assist is Off or cannot act (a demo, a weapon
 * Auto-Aim does not cover, a multiplayer match with No Auto Aim). Otherwise,
 * at the hip as well as in ADS, so the ring can be read before the raise:
 *
 * - a ring at the level's cone: an enemy's aim point inside it is picked;
 * - a fainter ring at the hold cone (the levels that keep following): a kept
 *   target stays the target out to there;
 * - with the sights down, the cone's ring turns green, with a green dot on
 *   the aim point, while raising them now would take someone: the scan runs
 *   at the hip for this, only while the overlay is on;
 * - while a target is held, both rings are green, with a dot on its aim
 *   point and, for the levels that pull, the free zone around it, in which
 *   the pull leaves the view alone. The zone is green while the centre is
 *   inside it and amber while the pull is turning the view.
 *
 * Each ring carries a faint label over its top, "new target" on the cone's
 * and "kept target" on the hold cone's, in the ring's colour.
 *
 * Aimbot has no ring: it takes anyone on screen, and shows the dot alone. The
 * rings are sized for the view's zoom, so they grow as the sights come up.
 * A held target's dot is where it was in the last frame drawn, less what
 * this tick turned. */
#ifndef PORT_ADS_AIM_ASSIST_DEBUG_H
#define PORT_ADS_AIM_ASSIST_DEBUG_H

#include <ultra64.h>
#include "port_ads_aim_assist.h"

#define PORT_AIM_ASSIST_DEBUG_DEFAULT 0

/* What the overlay shows for the current player this frame. */
struct PortAimAssistDebugView
{
    f32 coneDeg;     /* the ring a new target must be inside; 0 for none */
    f32 holdConeDeg; /* the ring a kept target may drift out to; 0 for none */
    s32 hasTarget;   /* a target is held, and `sight` is where it is */
    s32 wouldTake;   /* sights down: a raise now would take the one at `sight` */
    s32 hasFreeZone; /* this level pulls, so the free zone matters */
    s32 pulling;     /* the centre is outside the free zone and the pull acts */
    struct PortAimAssistSight sight;
};

/* A target's aim point on screen and the free zone's edges around it. */
struct PortAimAssistDebugBox
{
    f32 x, y;
    f32 left, right, top, bottom;
};

static inline void portAimAssistDebugCones(const struct PortAimAssistTuning *tuning, f32 *coneDeg, f32 *holdConeDeg)
{
    *coneDeg = *holdConeDeg = 0.0f;
    if (tuning->hardLock || tuning->coneDeg <= 0.0f) return;
    *coneDeg = portAimAssistConeFor(tuning, FALSE);
    if (tuning->retarget) *holdConeDeg = portAimAssistConeFor(tuning, TRUE);
}

/* A ring is lit while it is the one that counts: the cone's while a raise now
 * would take someone or a target is held, the hold cone's while one is held. */
static inline s32 portAimAssistDebugRingLit(const struct PortAimAssistDebugView *view, s32 holdRing)
{
    return view->hasTarget || (!holdRing && view->wouldTake);
}

/* How far off the screen's centre an angle off the view's centre is drawn:
 * `perTan` is the distance of 45 degrees. portAimAssistAngleDeg's inverse. */
static inline f32 portAimAssistDebugOffset(f32 angleDeg, f32 perTan)
{
    extern float tanf(float); /* the game's math.h declares none of libm */

    return tanf(angleDeg * (3.14159265f / 180.0f)) * perTan;
}

/* A ring's label: centred over the ring's top, a gap clear of the line, so
 * the cone's label sits between the two rings. */
#define PORT_AIM_ASSIST_DEBUG_LABEL_GAP 1.5f
#define PORT_AIM_ASSIST_DEBUG_CONE_LABEL "new target"
#define PORT_AIM_ASSIST_DEBUG_HOLD_LABEL "kept target"

static inline void portAimAssistDebugLabelAt(f32 centreX, f32 ringTop, s32 width, s32 height, s32 *left, s32 *top)
{
    *left = (s32) (centreX - width * 0.5f + 0.5f);
    *top = (s32) (ringTop - PORT_AIM_ASSIST_DEBUG_LABEL_GAP - height);
}

/* Screen y runs down and pitch up. The centre may sit `freeAboveDeg` above
 * the aim point and `freeBelowDeg` below it, so the zone's top edge is that
 * far above the dot. */
static inline struct PortAimAssistDebugBox portAimAssistDebugBoxFor(const struct PortAimAssistSight *sight, f32 centreX,
                                                                    f32 centreY, f32 perTanX, f32 perTanY)
{
    struct PortAimAssistDebugBox box;

    box.x = centreX + portAimAssistDebugOffset(sight->yawDeg, perTanX);
    box.y = centreY - portAimAssistDebugOffset(sight->pitchDeg, perTanY);
    box.left = centreX + portAimAssistDebugOffset(sight->yawDeg - sight->freeSideDeg, perTanX);
    box.right = centreX + portAimAssistDebugOffset(sight->yawDeg + sight->freeSideDeg, perTanX);
    box.top = centreY - portAimAssistDebugOffset(sight->pitchDeg + sight->freeAboveDeg, perTanY);
    box.bottom = centreY - portAimAssistDebugOffset(sight->pitchDeg - sight->freeBelowDeg, perTanY);
    return box;
}

/* The setting (port_ads_aim_assist.c reaches these through its own option
 * functions, so the option bridge needs no second pair). */
s32 portAimAssistDebugOptionGet(const char *key, s32 *value);
s32 portAimAssistDebugOptionSet(const char *key, s32 value);
/* FALSE when there is nothing to draw for the current player. */
s32 portAimAssistDebugView(struct PortAimAssistDebugView *view);
/* bondview2.c, after the HUD: the overlay (port_ads_aim_assist_debug.c). */
Gfx *portAimAssistDebugDraw(Gfx *gdl);

#endif
