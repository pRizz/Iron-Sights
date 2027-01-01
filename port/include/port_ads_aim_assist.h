/* ADS Aim Assist (FORK-109): raising the sights turns the view towards a
 * nearby enemy, and the stronger levels keep following them while aiming.
 *
 * Off by default ([display] ads_aim_assist, Iron Sights > Aiming
 * and Movement). The inherited Auto-Aim swings the gun and its crosshair away
 * from the view centre and leaves the camera alone; ADS pins the sights to the
 * centre, so bondview2.c switches Auto-Aim off there. This assist turns the
 * camera instead: each tick it adds a few degrees of yaw and pitch beside the
 * mouse's and the Look stick's.
 *
 * Two parts. The snap happens as the sights come up: the target is picked on
 * the raise, and the view closes a share of its angle off the centre in step
 * with the ADS blend, so it settles as the sights do. The pull acts while the
 * sights stay up: it closes a share of the remaining angle each second, up to
 * a top speed, and leaves the view alone while the centre is already on the
 * target's body, so a player can still pick the head. Aimbot does neither: it
 * puts the centre on the target every tick.
 *
 * Targets are the ones Auto-Aim accepts (an armed, living character on
 * screen, another player included) and the weapons are the ones flagged for
 * Auto-Aim. The aim point is Auto-Aim's own, on the torso; in a Headshots
 * Only stage (FORK-083) it is the head. Demo playback gets no assist, and
 * neither does a multiplayer match with No Auto Aim on.
 *
 * Unlike Auto-Aim, the assist looks along a straight line from the eye.
 * Auto-Aim walks the floor plan, so a kerb, a low block or a gap in the
 * floor between the player and a guard in plain view hides him from it. The
 * assist tries the chest, the head, then the chest's left and right, and
 * aims at the first of them that the level, an object or a door does not
 * cover: a guard behind low cover or half behind a corner is still a target,
 * and the view goes to the part of him that shows. */
#ifndef PORT_ADS_AIM_ASSIST_H
#define PORT_ADS_AIM_ASSIST_H

#include <ultra64.h>

#define PORT_AIM_ASSIST_OFF 0
#define PORT_AIM_ASSIST_LIGHT 1
#define PORT_AIM_ASSIST_MEDIUM 2
#define PORT_AIM_ASSIST_HEAVY 3
#define PORT_AIM_ASSIST_AIMBOT 4
#define PORT_AIM_ASSIST_DEFAULT PORT_AIM_ASSIST_OFF

/* A kept target stays the target out to this many times the level's cone, so
 * two enemies at similar angles do not take turns. */
#define PORT_AIM_ASSIST_HOLD_CONE 1.5f
/* Auto-Aim's point is mid-torso: the chest is this share of the way from it
 * to the top of the target on screen. */
#define PORT_AIM_ASSIST_CHEST_LIFT 0.3f
/* Headshots Only: the head sits this far up the target's height on screen,
 * and its free zone is this share of the body's half width. */
#define PORT_AIM_ASSIST_HEAD_HEIGHT 0.92f
#define PORT_AIM_ASSIST_HEAD_FREE 0.4f

struct PortAimAssistTuning
{
    f32 coneDeg;          /* a new target must be within this angle of the centre */
    f32 snapShare;        /* share of that angle the raise closes */
    f32 pullPerSec;       /* share of the remaining angle closed a second while aiming */
    f32 pullMaxDegPerSec; /* the pull's top speed */
    s32 retarget;         /* picks a target while aiming too, not only on the raise */
    s32 hardLock;         /* Aimbot: the whole angle every tick, no free zone */
};

/* Where a target is, from the last frame drawn: its aim point's angles off
 * the view centre (right and up are positive) and how far the centre may sit
 * from that point, each way, and still be on the body. */
struct PortAimAssistSight
{
    f32 yawDeg;
    f32 pitchDeg;
    f32 freeSideDeg;
    f32 freeAboveDeg;
    f32 freeBelowDeg;
};

static inline s32 portAimAssistClamp(s32 value)
{
    if (value < PORT_AIM_ASSIST_OFF) return PORT_AIM_ASSIST_OFF;
    return value > PORT_AIM_ASSIST_AIMBOT ? PORT_AIM_ASSIST_AIMBOT : value;
}

static inline struct PortAimAssistTuning portAimAssistTuningFor(s32 level)
{
    static const struct PortAimAssistTuning tunings[] = {
        {   0.0f, 0.0f,  0.0f,  0.0f, FALSE, FALSE }, /* Off */
        {   4.0f, 0.5f,  0.0f,  0.0f, FALSE, FALSE }, /* Light: half the way, on the raise only */
        {   7.0f, 1.0f,  4.0f, 15.0f, TRUE,  FALSE }, /* Medium */
        {  12.0f, 1.0f, 12.0f, 60.0f, TRUE,  FALSE }, /* Heavy */
        { 180.0f, 1.0f,  0.0f,  0.0f, TRUE,  TRUE  }, /* Aimbot: anyone on screen */
    };

    return tunings[portAimAssistClamp(level)];
}

/* Whether the assist runs at all for a player this tick. */
static inline s32 portAimAssistLive(s32 level, s32 demo, s32 blockedForAll, s32 assistWeapon)
{
    return portAimAssistClamp(level) != PORT_AIM_ASSIST_OFF && !demo && !blockedForAll && assistWeapon;
}

/* Whether another player may be a target: never oneself, nor a teammate in
 * Co-Op, as with Auto-Aim there (chrprop.c). */
static inline s32 portAimAssistPlayerAllowed(s32 coop, s32 isSelf)
{
    return !coop && !isSelf;
}

/* The angle, in degrees, of a point `offset` to the side of (or above) the
 * view centre at `depth` in front of the eye. */
static inline f32 portAimAssistAngleDeg(f32 offset, f32 depth)
{
    extern float atanf(float);

    if (depth <= 0.0f) return 0.0f;
    return atanf(offset / depth) * (180.0f / 3.14159265f);
}

static inline f32 portAimAssistAngleSq(f32 yawDeg, f32 pitchDeg)
{
    return yawDeg * yawDeg + pitchDeg * pitchDeg;
}

static inline s32 portAimAssistInCone(f32 yawDeg, f32 pitchDeg, f32 coneDeg)
{
    return portAimAssistAngleSq(yawDeg, pitchDeg) <= coneDeg * coneDeg;
}

/* The cone a target is judged by: the kept one gets the wider hold cone. */
static inline f32 portAimAssistConeFor(const struct PortAimAssistTuning *tuning, s32 kept)
{
    return kept ? tuning->coneDeg * PORT_AIM_ASSIST_HOLD_CONE : tuning->coneDeg;
}

/* The snap's turn on one axis for this tick: `angle` is what is left to
 * close, and it reaches zero as the ADS blend reaches 1, whatever the tick
 * rate and wherever in the raise the snap began. */
static inline f32 portAimAssistSnapStep(f32 angle, f32 blendBefore, f32 blendNow)
{
    if (blendNow >= 1.0f || blendBefore >= 1.0f) return angle;
    if (blendNow <= blendBefore) return 0.0f;
    return angle * (blendNow - blendBefore) / (1.0f - blendBefore);
}

/* A target as this frame draws it, in view space: Auto-Aim's point on the
 * torso (x right, y up), how far in front of the eye it is, and the edges of
 * the whole figure. */
struct PortAimAssistBody
{
    f32 x, y, depth;
    f32 left, right, bottom, top;
};

/* The parts of a body the assist may aim at, in the order it tries them. */
#define PORT_AIM_ASSIST_PART_CHEST 0
#define PORT_AIM_ASSIST_PART_HEAD 1
#define PORT_AIM_ASSIST_PART_LEFT 2 /* at the chest's height, half way to the figure's edge */
#define PORT_AIM_ASSIST_PART_RIGHT 3
#define PORT_AIM_ASSIST_PARTS 4
#define PORT_AIM_ASSIST_SIDE_SHARE 0.5f

/* Headshots Only: nothing but the head will do. */
static inline s32 portAimAssistPartTried(s32 headOnly, s32 part)
{
    return !headOnly || part == PORT_AIM_ASSIST_PART_HEAD;
}

/* The part a target is judged by (its cone, and which target is nearer the
 * centre) before any line is tried. */
static inline s32 portAimAssistPartFirst(s32 headOnly)
{
    return headOnly ? PORT_AIM_ASSIST_PART_HEAD : PORT_AIM_ASSIST_PART_CHEST;
}

static inline void portAimAssistPartPoint(const struct PortAimAssistBody *body, s32 part, f32 *x, f32 *y)
{
    const f32 halfWidth = (body->right - body->left) * 0.5f;

    *x = body->x;
    *y = body->y + (body->top - body->y) * PORT_AIM_ASSIST_CHEST_LIFT;
    if (part == PORT_AIM_ASSIST_PART_HEAD)
    {
        *y = body->bottom + (body->top - body->bottom) * PORT_AIM_ASSIST_HEAD_HEIGHT;
    }
    if (part == PORT_AIM_ASSIST_PART_LEFT) *x -= halfWidth * PORT_AIM_ASSIST_SIDE_SHARE;
    if (part == PORT_AIM_ASSIST_PART_RIGHT) *x += halfWidth * PORT_AIM_ASSIST_SIDE_SHARE;
}

/* The sight for one part. The chest's free zone is the body, from below the
 * chest to the top of the head; the head's is the head; a side's is the half
 * of the body on its side, the half that shows. */
static inline struct PortAimAssistSight portAimAssistSightFor(const struct PortAimAssistBody *body, s32 part)
{
    const f32 sideDeg = portAimAssistAngleDeg((body->right - body->left) * 0.5f, body->depth);
    struct PortAimAssistSight sight;
    f32 x, y;

    portAimAssistPartPoint(body, part, &x, &y);
    sight.yawDeg = portAimAssistAngleDeg(x, body->depth);
    sight.pitchDeg = portAimAssistAngleDeg(y, body->depth);
    sight.freeSideDeg = sideDeg;
    sight.freeAboveDeg = portAimAssistAngleDeg(body->top - y, body->depth);
    sight.freeBelowDeg = sideDeg;
    if (part == PORT_AIM_ASSIST_PART_HEAD)
    {
        sight.freeSideDeg = sight.freeAboveDeg = sight.freeBelowDeg = sideDeg * PORT_AIM_ASSIST_HEAD_FREE;
    }
    else if (part != PORT_AIM_ASSIST_PART_CHEST)
    {
        sight.freeSideDeg = sideDeg * PORT_AIM_ASSIST_SIDE_SHARE;
    }
    return sight;
}

/* Whether the view centre is already on the target's body. */
static inline s32 portAimAssistInFreeZone(const struct PortAimAssistSight *sight)
{
    if (sight->yawDeg > sight->freeSideDeg || sight->yawDeg < -sight->freeSideDeg) return FALSE;
    /* The point above the centre by pitchDeg: the centre is that far below it. */
    return sight->pitchDeg <= sight->freeBelowDeg && sight->pitchDeg >= -sight->freeAboveDeg;
}

/* The pull's turn for a tick of `seconds`, both axes together so the top
 * speed caps the turn and not each axis. */
static inline void portAimAssistPullStep(const struct PortAimAssistTuning *tuning,
                                         const struct PortAimAssistSight *sight, f32 seconds,
                                         f32 *yawDeg, f32 *pitchDeg)
{
    extern float sqrtf(float);
    f32 share = tuning->pullPerSec * seconds;
    const f32 maxDeg = tuning->pullMaxDegPerSec * seconds;
    f32 turn;

    *yawDeg = *pitchDeg = 0.0f;
    if (tuning->hardLock)
    {
        *yawDeg = sight->yawDeg;
        *pitchDeg = sight->pitchDeg;
        return;
    }
    if (share <= 0.0f || portAimAssistInFreeZone(sight)) return;
    if (share > 1.0f) share = 1.0f;
    turn = sqrtf(portAimAssistAngleSq(sight->yawDeg, sight->pitchDeg)) * share;
    if (turn > maxDeg) share *= maxDeg / turn;
    *yawDeg = sight->yawDeg * share;
    *pitchDeg = sight->pitchDeg * share;
}

/* The setting (port_ads_aim_assist.c). */
s32 portAimAssistOptionGet(const char *key, s32 *value);
s32 portAimAssistOptionSet(const char *key, s32 value);
s32 portAimAssistLevel(void);

/* The current player's tick, after portAdsTick (bondview2.c): works out this
 * tick's turn, which the two reads below add to the view. */
void portAimAssistTick(void);
f32 portAimAssistYawDeg(void);
f32 portAimAssistPitchDeg(void);

/* Between the tick and the target scan (port_ads_aim_assist_scan.c). The scan
 * asks what to look for, then reports the target it found, or none. */
struct PortAimAssistWanted
{
    s32 any;            /* nothing to look for when FALSE */
    const void *kept;   /* the target to keep while it stays valid, or NULL */
    f32 coneDeg;        /* the cone for a new target */
    f32 holdConeDeg;    /* the cone for the kept one */
    s32 pickNew;        /* may pick a new target when the kept one is gone */
};
void portAimAssistWanted(struct PortAimAssistWanted *wanted);
void portAimAssistReport(const void *maybeTarget, const struct PortAimAssistSight *sight);

/* lv.c, once a player's props have ticked and drawn: finds this player's
 * target for the next tick (port_ads_aim_assist_scan.c). */
void portAimAssistScan(void);

#endif
