/* ADS Aim Assist (FORK-109): the setting and each player's snap and pull.
 * The rules are in port_ads_aim_assist.h; the target scan and the game's own
 * gates are in port_ads_aim_assist_scan.c. */
#include <string.h>
#include <str.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "port_ads.h"
#include "port_ads_aim_assist.h"
#include "port_ads_aim_assist_debug.h"
#include "port_stick_scale.h" /* FORK-126 */

extern s32 get_is_ramrom_flag(void);
extern s32 get_cur_playernum(void);
extern f32 g_GlobalTimerDelta;
/* port_ads_aim_assist_scan.c: a multiplayer match with No Auto Aim on, and
 * whether the right-hand weapon is one Auto-Aim works with. */
extern s32 portAimAssistBlockedForAll(void);
extern s32 portAimAssistWeapon(void);

#define AIM_ASSIST_PLAYERS 4

struct AimAssistState
{
    s32 aiming;      /* the sights were up on the last tick */
    s32 snapping;    /* the raise's snap is still under way */
    s32 pickOnRaise; /* the next scan picks the raise's target */
    s32 snapSeeded;  /* the snap knows the share of the angle it leaves */
    s32 hasSight;
    f32 blendBefore;
    const void *maybeTarget;
    struct PortAimAssistSight sight;
    f32 leaveYawDeg, leavePitchDeg; /* Light: the half of the raise's angle left alone */
    f32 yawDeg, pitchDeg;           /* this tick's turn, until the view reads it */
    s32 hasPreview;                 /* Debug Aim Assist Cone, sights down: a raise now would take someone */
    struct PortAimAssistSight preview;
};

static s32 aimAssistLevel = PORT_AIM_ASSIST_DEFAULT;
static s32 aimAssistDebugOn = PORT_AIM_ASSIST_DEBUG_DEFAULT;
static struct AimAssistState aimAssist[AIM_ASSIST_PLAYERS];

s32 portAimAssistOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "ads_aim_assist") != 0) return portAimAssistDebugOptionGet(key, value);
    *value = aimAssistLevel;
    return TRUE;
}

s32 portAimAssistOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "ads_aim_assist") != 0) return portAimAssistDebugOptionSet(key, value);
    aimAssistLevel = portAimAssistClamp(value);
    return TRUE;
}

s32 portAimAssistLevel(void)
{
    return aimAssistLevel;
}

s32 portAimAssistDebugOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "show_aim_assist_cone") != 0) return FALSE;
    *value = aimAssistDebugOn;
    return TRUE;
}

s32 portAimAssistDebugOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "show_aim_assist_cone") != 0) return FALSE;
    aimAssistDebugOn = value != 0; /* read each frame: shows or hides at once */
    return TRUE;
}

static struct AimAssistState *maybeAimAssistState(void)
{
    const s32 player = get_cur_playernum();

    if (player < 0 || player >= AIM_ASSIST_PLAYERS) return NULL;
    return &aimAssist[player];
}

static void aimAssistBeginRaise(struct AimAssistState *state, f32 blend)
{
    memset(state, 0, sizeof(*state));
    state->aiming = TRUE;
    state->snapping = TRUE;
    state->pickOnRaise = TRUE;
    state->blendBefore = blend;
}

/* The snap's turn: all of the angle but the share this level leaves. */
static void aimAssistSnap(struct AimAssistState *state, const struct PortAimAssistTuning *tuning, f32 blend,
                          f32 *yawDeg, f32 *pitchDeg)
{
    if (!state->snapSeeded)
    {
        state->snapSeeded = TRUE;
        state->leaveYawDeg = state->sight.yawDeg * (1.0f - tuning->snapShare);
        state->leavePitchDeg = state->sight.pitchDeg * (1.0f - tuning->snapShare);
    }
    *yawDeg = portAimAssistSnapStep(state->sight.yawDeg - state->leaveYawDeg, state->blendBefore, blend);
    *pitchDeg = portAimAssistSnapStep(state->sight.pitchDeg - state->leavePitchDeg, state->blendBefore, blend);
}

/* GE_AIMASSIST_DBG=1: a line a tick while a target is held, with the angle
 * the last frame saw and this tick's turn. */
static void aimAssistLog(const struct AimAssistState *state, f32 blend, f32 yawDeg, f32 pitchDeg)
{
    extern char *getenv(const char *);
    extern void portConLogf(const char *fmt, ...);
    static s32 enabled = -1;

    if (enabled < 0) enabled = getenv("GE_AIMASSIST_DBG") != NULL;
    if (!enabled || !state->hasSight) return;
    portConLogf("ge: aim-assist: p=%d level=%d blend=%.3f snap=%d off=%.3f,%.3f turn=%.3f,%.3f\n",
                get_cur_playernum(), aimAssistLevel, blend, state->snapping,
                state->sight.yawDeg, state->sight.pitchDeg, yawDeg, pitchDeg);
}

static void aimAssistStep(struct AimAssistState *state, const struct PortAimAssistTuning *tuning, f32 blend)
{
    f32 yawDeg = 0.0f, pitchDeg = 0.0f;

    if (state->hasSight)
    {
        if (state->snapping && !tuning->hardLock)
        {
            aimAssistSnap(state, tuning, blend, &yawDeg, &pitchDeg);
        }
        else
        {
            portAimAssistPullStep(tuning, &state->sight, g_GlobalTimerDelta / 60.0f, &yawDeg, &pitchDeg);
        }
    }
    aimAssistLog(state, blend, yawDeg, pitchDeg);
    if (blend >= 1.0f) state->snapping = FALSE;

    /* The sight is from the last frame drawn: take off what this tick turns,
     * so a tick without a new frame does not turn it twice. */
    state->sight.yawDeg -= yawDeg;
    state->sight.pitchDeg -= pitchDeg;
    state->yawDeg = yawDeg;
    state->pitchDeg = pitchDeg;
}

/* Whether raising the sights would bring the assist in. Off asks nothing of
 * the game. */
static s32 aimAssistCouldAct(void)
{
    if (aimAssistLevel == PORT_AIM_ASSIST_OFF) return FALSE;
    return portAimAssistLive(aimAssistLevel, get_is_ramrom_flag() != 0, portAimAssistBlockedForAll(),
                             portAimAssistWeapon());
}

/* Off or the sights down: nothing else is asked of the game. */
static s32 aimAssistLiveNow(void)
{
    return portAdsActive() && aimAssistCouldAct();
}

void portAimAssistTick(void)
{
    struct AimAssistState *maybeState = maybeAimAssistState();
    struct PortAimAssistTuning tuning;
    f32 blend;

    portStickAimTick(); /* FORK-126: ADS Sensitivity, whatever the returns below */
    if (maybeState == NULL) return;
    if (!aimAssistLiveNow())
    {
        if (maybeState->aiming) memset(maybeState, 0, sizeof(*maybeState));
        return;
    }
    tuning = portAimAssistTuningFor(aimAssistLevel);
    /* One gun's raise, or two guns' (FORK-108), whose sight blend stays 0: at
     * most one of the two is above 0. */
    blend = portAdsBlend() + portAdsDualBlend();
    if (!maybeState->aiming) aimAssistBeginRaise(maybeState, blend);
    aimAssistStep(maybeState, &tuning, blend);
    maybeState->blendBefore = blend;
}

/* Each read hands the turn over once: a view update that runs without a tick
 * before it adds nothing. */
f32 portAimAssistYawDeg(void)
{
    struct AimAssistState *maybeState = maybeAimAssistState();
    f32 yawDeg;

    if (maybeState == NULL) return 0.0f;
    yawDeg = maybeState->yawDeg;
    maybeState->yawDeg = 0.0f;
    return yawDeg;
}

f32 portAimAssistPitchDeg(void)
{
    struct AimAssistState *maybeState = maybeAimAssistState();
    f32 pitchDeg;

    if (maybeState == NULL) return 0.0f;
    pitchDeg = maybeState->pitchDeg;
    maybeState->pitchDeg = 0.0f;
    return pitchDeg;
}

void portAimAssistWanted(struct PortAimAssistWanted *wanted)
{
    struct AimAssistState *maybeState = maybeAimAssistState();
    struct PortAimAssistTuning tuning;

    memset(wanted, 0, sizeof(*wanted));
    if (maybeState == NULL) return;
    maybeState->hasPreview = FALSE; /* each scan finds it again */
    tuning = portAimAssistTuningFor(aimAssistLevel);
    wanted->coneDeg = portAimAssistConeFor(&tuning, FALSE);
    wanted->holdConeDeg = portAimAssistConeFor(&tuning, TRUE);
    if (!maybeState->aiming)
    {
        /* Debug Aim Assist Cone: whom a raise now would take. */
        wanted->any = wanted->pickNew = aimAssistDebugOn && aimAssistCouldAct();
        return;
    }
    wanted->any = maybeState->snapping || tuning.retarget;
    wanted->kept = maybeState->maybeTarget;
    /* The raise picks once; after it, only the levels that pull pick again. */
    wanted->pickNew = maybeState->pickOnRaise || (tuning.retarget && !maybeState->snapping);
}

void portAimAssistReport(const void *maybeTarget, const struct PortAimAssistSight *sight)
{
    struct AimAssistState *maybeState = maybeAimAssistState();

    if (maybeState == NULL) return;
    if (!maybeState->aiming)
    {
        maybeState->hasPreview = maybeTarget != NULL;
        if (maybeTarget != NULL) maybeState->preview = *sight;
        return;
    }
    if (maybeState->pickOnRaise)
    {
        maybeState->pickOnRaise = FALSE;
        if (maybeTarget == NULL) maybeState->snapping = FALSE; /* nobody to snap to */
    }
    maybeState->maybeTarget = maybeTarget;
    maybeState->hasSight = maybeTarget != NULL;
    if (maybeTarget != NULL) maybeState->sight = *sight;
}

/* Debug Aim Assist Cone: what to draw for the current player. It shows at the
 * hip too, wherever raising the sights would bring the assist in. */
s32 portAimAssistDebugView(struct PortAimAssistDebugView *view)
{
    const struct AimAssistState *maybeState;
    struct PortAimAssistTuning tuning;

    if (!aimAssistDebugOn) return FALSE;
    maybeState = maybeAimAssistState();
    if (maybeState == NULL || !aimAssistCouldAct()) return FALSE;
    tuning = portAimAssistTuningFor(aimAssistLevel);
    memset(view, 0, sizeof(*view));
    portAimAssistDebugCones(&tuning, &view->coneDeg, &view->holdConeDeg);
    view->wouldTake = !maybeState->aiming && maybeState->hasPreview;
    if (view->wouldTake)
    {
        view->sight = maybeState->preview;
        return TRUE;
    }
    /* A sight is this frame's only while the scan still runs: Light stops
     * looking once its snap is over. */
    view->hasTarget = maybeState->aiming && maybeState->hasSight && (maybeState->snapping || tuning.retarget);
    if (!view->hasTarget) return TRUE;
    view->sight = maybeState->sight;
    view->hasFreeZone = tuning.pullPerSec > 0.0f;
    view->pulling = view->hasFreeZone && !maybeState->snapping && !portAimAssistInFreeZone(&view->sight);
    return TRUE;
}
