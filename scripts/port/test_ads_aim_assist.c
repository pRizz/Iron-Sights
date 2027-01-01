/* Included by test_ads.c (through test_reload_speed.c, after
 * test_ads_accuracy.c, whose ramromFlag stands in for demo playback and whose
 * nearlyEqual compares): ADS Aim Assist (FORK-109). The raise snaps a level's
 * share of the target's angle in step with the ADS blend, the pull follows
 * while aiming and leaves the body alone, Aimbot locks every tick, and demos,
 * No Auto Aim and weapons without Auto-Aim get nothing. */
#include "../../port/src/port_ads_aim_assist.c"

/* The game side (port_ads_aim_assist_scan.c) as fixtures. */
static s32 aimAssistBlocked;
static s32 aimAssistWeaponOk = TRUE;
s32 portAimAssistBlockedForAll(void) { return aimAssistBlocked; }
s32 portAimAssistWeapon(void) { return aimAssistWeaponOk; }
/* port_stick_aim.c (FORK-126) reports aiming to the input layer, which this
 * harness does not have. */
void portStickAimTick(void) {}

static const s32 aimAssistTarget = 1; /* any address stands for a prop */
static const s32 aimAssistOther = 2;

/* A sight with a body one degree wide each side, the head two above. */
static struct PortAimAssistSight aimAssistSightAt(f32 yawDeg, f32 pitchDeg)
{
    const struct PortAimAssistSight sight = { yawDeg, pitchDeg, 1.0f, 2.0f, 1.0f };
    return sight;
}

/* One tick as the game runs it: the ADS tick, the assist's, then the view
 * reading the turn. Returns the yaw; the pitch goes to *pitchDeg. */
static f32 aimAssistTickOnce(f32 *pitchDeg)
{
    portAdsTick();
    portAimAssistTick();
    *pitchDeg = portAimAssistPitchDeg();
    return portAimAssistYawDeg();
}

/* The raise the assist follows: one gun's sight blend, or two guns' (FORK-108). */
static f32 aimAssistRaiseBlend(void)
{
    return portAdsBlend() + portAdsDualBlend();
}

/* Raises the sights at `level` on a fresh state, with `left` in the other
 * hand, and runs the first tick. */
static void aimAssistRaiseHolding(s32 level, f32 delta, ITEM_IDS left)
{
    f32 pitchDeg;

    assert(portJoyPortOptionSet("ads_aim_assist", level));
    selectPlayer(0);
    g_CurrentPlayer->hand_item[GUNLEFT] = left;
    g_GlobalTimerDelta = delta;
    pollAds(0, 1);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f && pitchDeg == 0.0f);
}

static void aimAssistRaise(s32 level, f32 delta)
{
    aimAssistRaiseHolding(level, delta, ITEM_UNARMED);
}

static void aimAssistLower(void)
{
    s32 tick;
    f32 pitchDeg;

    pollAds(0, 0);
    g_GlobalTimerDelta = 1.0f;
    for (tick = 0; tick < 16; tick++) (void) aimAssistTickOnce(&pitchDeg);
    assert(aimAssistRaiseBlend() == 0.0f);
    assert(portJoyPortOptionSet("ads_aim_assist", PORT_AIM_ASSIST_DEFAULT));
}

/* Runs the raise to its end against a target that stays put in the world at
 * (yawDeg, pitchDeg): each frame's scan reports what the turns so far left. */
static void aimAssistRunRaise(f32 yawDeg, f32 pitchDeg, f32 *turnedYaw, f32 *turnedPitch)
{
    s32 tick;

    *turnedYaw = *turnedPitch = 0.0f;
    for (tick = 0; tick < 64 && aimAssistRaiseBlend() < 1.0f; tick++)
    {
        struct PortAimAssistWanted wanted;
        struct PortAimAssistSight sight = aimAssistSightAt(yawDeg - *turnedYaw, pitchDeg - *turnedPitch);
        f32 stepPitch;

        portAimAssistWanted(&wanted);
        assert(wanted.any);
        portAimAssistReport(&aimAssistTarget, &sight);
        *turnedYaw += aimAssistTickOnce(&stepPitch);
        *turnedPitch += stepPitch;
    }
    assert(aimAssistRaiseBlend() == 1.0f);
}

static void testAimAssistSetting(void)
{
    const s32 opt = portOptFind("ads_aim_assist");
    s32 value = -1;

    /* Off by default, on the Gameplay options, five choices. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY && portOptValueCount(opt) == 5);
    assert(portJoyPortOptionGet("ads_aim_assist", &value) && value == PORT_AIM_ASSIST_OFF);
    /* midas.ini values outside the levels clamp to the nearest one. */
    assert(portJoyPortSetOption("ads_aim_assist", "9"));
    assert(portJoyPortOptionGet("ads_aim_assist", &value) && value == PORT_AIM_ASSIST_AIMBOT);
    assert(portJoyPortSetOption("ads_aim_assist", "-3"));
    assert(portJoyPortOptionGet("ads_aim_assist", &value) && value == PORT_AIM_ASSIST_OFF);
    /* Each choice is reachable from the options list. */
    assert(portOptSetIndex(opt, 3) && portAimAssistLevel() == PORT_AIM_ASSIST_HEAVY);
    assert(portOptSetIndex(opt, 0) && portAimAssistLevel() == PORT_AIM_ASSIST_OFF);
    assert(!portAimAssistOptionGet("ads_spread", &value));
}

static void testAimAssistTunings(void)
{
    const struct PortAimAssistTuning off = portAimAssistTuningFor(PORT_AIM_ASSIST_OFF);
    const struct PortAimAssistTuning light = portAimAssistTuningFor(PORT_AIM_ASSIST_LIGHT);
    const struct PortAimAssistTuning medium = portAimAssistTuningFor(PORT_AIM_ASSIST_MEDIUM);
    const struct PortAimAssistTuning heavy = portAimAssistTuningFor(PORT_AIM_ASSIST_HEAVY);
    const struct PortAimAssistTuning aimbot = portAimAssistTuningFor(PORT_AIM_ASSIST_AIMBOT);

    /* Each level reaches further and pulls harder than the one before. */
    assert(off.coneDeg == 0.0f && off.snapShare == 0.0f && off.pullPerSec == 0.0f);
    assert(light.coneDeg == 4.0f && medium.coneDeg == 7.0f && heavy.coneDeg == 12.0f && aimbot.coneDeg == 180.0f);
    assert(light.snapShare == 0.5f && medium.snapShare == 1.0f && heavy.snapShare == 1.0f);
    assert(light.pullPerSec == 0.0f && !light.retarget);
    assert(medium.pullPerSec > 0.0f && heavy.pullPerSec > medium.pullPerSec && medium.retarget && heavy.retarget);
    assert(heavy.pullMaxDegPerSec > medium.pullMaxDegPerSec);
    assert(aimbot.hardLock && !heavy.hardLock && !medium.hardLock && !light.hardLock);
    /* An out-of-range level reads as the nearest. */
    assert(portAimAssistTuningFor(99).hardLock && portAimAssistTuningFor(-1).coneDeg == 0.0f);
    assert(portAimAssistConeFor(&medium, FALSE) == 7.0f && portAimAssistConeFor(&medium, TRUE) == 10.5f);
}

static void testAimAssistGate(void)
{
    /* Off, demo playback, No Auto Aim and a weapon without Auto-Aim each stop it. */
    assert(portAimAssistLive(PORT_AIM_ASSIST_LIGHT, FALSE, FALSE, TRUE));
    assert(!portAimAssistLive(PORT_AIM_ASSIST_OFF, FALSE, FALSE, TRUE));
    assert(!portAimAssistLive(PORT_AIM_ASSIST_AIMBOT, TRUE, FALSE, TRUE));
    assert(!portAimAssistLive(PORT_AIM_ASSIST_AIMBOT, FALSE, TRUE, TRUE));
    assert(!portAimAssistLive(PORT_AIM_ASSIST_AIMBOT, FALSE, FALSE, FALSE));
}

static void testAimAssistAngles(void)
{
    /* Angles are off the view centre, in degrees; nothing behind the eye. */
    assert(nearlyEqual(portAimAssistAngleDeg(100.0f, 100.0f), 45.0f));
    assert(nearlyEqual(portAimAssistAngleDeg(-100.0f, 100.0f), -45.0f));
    assert(portAimAssistAngleDeg(0.0f, 500.0f) == 0.0f);
    assert(portAimAssistAngleDeg(100.0f, 0.0f) == 0.0f && portAimAssistAngleDeg(100.0f, -5.0f) == 0.0f);
    /* The cone is round: 3 and 4 degrees are 5 from the centre. */
    assert(portAimAssistInCone(3.0f, 4.0f, 5.0f) && !portAimAssistInCone(3.0f, 4.0f, 4.9f));
    assert(portAimAssistInCone(-3.0f, -4.0f, 5.0f));
}

static void testAimAssistSnapStep(void)
{
    const s32 rates[] = { 30, 60, 120, 240 };
    s32 i;

    /* The steps of a raise add up to the angle at every tick rate. */
    for (i = 0; i < 4; i++)
    {
        const f32 step = (60.0f / rates[i]) / 9.0f;
        f32 blend = 0.0f, left = 6.0f;

        while (blend < 1.0f)
        {
            const f32 next = blend + step > 1.0f ? 1.0f : blend + step;

            left -= portAimAssistSnapStep(left, blend, next);
            blend = next;
        }
        assert(nearlyEqual(left, 0.0f));
    }
    /* A snap that starts part way through the raise still ends with it. */
    assert(nearlyEqual(portAimAssistSnapStep(6.0f, 0.5f, 0.75f), 3.0f));
    assert(portAimAssistSnapStep(6.0f, 0.5f, 1.0f) == 6.0f);
    assert(portAimAssistSnapStep(6.0f, 1.0f, 1.0f) == 6.0f);
    /* A blend that holds or falls back turns nothing. */
    assert(portAimAssistSnapStep(6.0f, 0.5f, 0.5f) == 0.0f && portAimAssistSnapStep(6.0f, 0.5f, 0.25f) == 0.0f);
}

static void testAimAssistPullStep(void)
{
    const struct PortAimAssistTuning medium = portAimAssistTuningFor(PORT_AIM_ASSIST_MEDIUM);
    const struct PortAimAssistTuning light = portAimAssistTuningFor(PORT_AIM_ASSIST_LIGHT);
    const struct PortAimAssistTuning aimbot = portAimAssistTuningFor(PORT_AIM_ASSIST_AIMBOT);
    struct PortAimAssistSight sight = aimAssistSightAt(3.0f, 0.0f);
    f32 yawDeg = -1.0f, pitchDeg = -1.0f;

    /* The centre on the body is the free zone: one degree each side and
     * below the aim point, two above it (the head). */
    assert(!portAimAssistInFreeZone(&sight));
    sight = aimAssistSightAt(0.9f, 0.9f);
    assert(portAimAssistInFreeZone(&sight));
    sight = aimAssistSightAt(0.0f, -1.9f); /* the centre is 1.9 above the point */
    assert(portAimAssistInFreeZone(&sight));
    sight = aimAssistSightAt(0.0f, -2.1f);
    assert(!portAimAssistInFreeZone(&sight));
    sight = aimAssistSightAt(0.0f, 1.1f); /* the centre is 1.1 below it */
    assert(!portAimAssistInFreeZone(&sight));

    /* In the free zone the pull turns nothing. */
    sight = aimAssistSightAt(0.5f, -1.5f);
    portAimAssistPullStep(&medium, &sight, 1.0f / 60.0f, &yawDeg, &pitchDeg);
    assert(yawDeg == 0.0f && pitchDeg == 0.0f);
    /* Outside it, a share of the angle a second: 4/s of 3 degrees for 1/60 s. */
    sight = aimAssistSightAt(3.0f, 0.0f);
    portAimAssistPullStep(&medium, &sight, 1.0f / 60.0f, &yawDeg, &pitchDeg);
    assert(nearlyEqual(yawDeg, 0.2f) && pitchDeg == 0.0f);
    /* The top speed caps the whole turn and keeps its direction: 15 deg/s. */
    sight = aimAssistSightAt(6.0f, -8.0f);
    portAimAssistPullStep(&medium, &sight, 1.0f / 60.0f, &yawDeg, &pitchDeg);
    assert(nearlyEqual(yawDeg, 0.15f) && nearlyEqual(pitchDeg, -0.2f));
    /* A long tick never turns past the target. */
    sight = aimAssistSightAt(0.0f, 3.0f);
    portAimAssistPullStep(&medium, &sight, 1.0f, &yawDeg, &pitchDeg);
    assert(yawDeg == 0.0f && pitchDeg == 3.0f);
    /* Light has no pull; Aimbot takes the whole angle, free zone or not. */
    portAimAssistPullStep(&light, &sight, 1.0f / 60.0f, &yawDeg, &pitchDeg);
    assert(yawDeg == 0.0f && pitchDeg == 0.0f);
    sight = aimAssistSightAt(0.5f, -40.0f);
    portAimAssistPullStep(&aimbot, &sight, 1.0f / 60.0f, &yawDeg, &pitchDeg);
    assert(yawDeg == 0.5f && pitchDeg == -40.0f);
}

static void testAimAssistRaiseSnaps(void)
{
    const s32 rates[] = { 30, 60, 120, 240 };
    struct PortAimAssistWanted wanted;
    f32 turnedYaw, turnedPitch, pitchDeg;
    s32 i;

    /* Medium closes the whole angle by the time the sights settle, at every rate. */
    for (i = 0; i < 4; i++)
    {
        aimAssistRaise(PORT_AIM_ASSIST_MEDIUM, 60.0f / rates[i]);
        portAimAssistWanted(&wanted);
        assert(wanted.any && wanted.pickNew && wanted.kept == NULL && wanted.coneDeg == 7.0f);
        aimAssistRunRaise(6.0f, -3.0f, &turnedYaw, &turnedPitch);
        assert(nearlyEqual(turnedYaw, 6.0f) && nearlyEqual(turnedPitch, -3.0f));
        aimAssistLower();
    }

    /* Light closes half and then asks for nothing more. */
    aimAssistRaise(PORT_AIM_ASSIST_LIGHT, 1.0f);
    aimAssistRunRaise(3.0f, 2.0f, &turnedYaw, &turnedPitch);
    assert(nearlyEqual(turnedYaw, 1.5f) && nearlyEqual(turnedPitch, 1.0f));
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f && pitchDeg == 0.0f);
    aimAssistLower();
}

static void testAimAssistTwoGuns(void)
{
    f32 turnedYaw, turnedPitch;

    /* Arrange: a pistol in each hand. Dual Wield ADS (FORK-108) turns the view
     * but keeps both guns at the hip, so the sight blend never leaves 0. */
    aimAssistRaiseHolding(PORT_AIM_ASSIST_MEDIUM, 1.0f, ITEM_WPPKSIL);
    assert(portAdsDualActive());

    /* Act: the raise runs to its end on the two-gun blend. */
    aimAssistRunRaise(5.0f, -2.0f, &turnedYaw, &turnedPitch);

    /* Assert: the snap closed the whole angle, as it does for one gun. */
    assert(portAdsBlend() == 0.0f && portAdsDualBlend() == 1.0f);
    assert(nearlyEqual(turnedYaw, 5.0f) && nearlyEqual(turnedPitch, -2.0f));
    aimAssistLower();
    g_CurrentPlayer->hand_item[GUNLEFT] = ITEM_UNARMED;
}

static void testAimAssistRaisePicksOnce(void)
{
    struct PortAimAssistWanted wanted;
    struct PortAimAssistSight sight = aimAssistSightAt(2.0f, 0.0f);
    f32 pitchDeg;

    /* While the snap runs its target is kept and no other is picked. */
    aimAssistRaise(PORT_AIM_ASSIST_HEAVY, 1.0f);
    portAimAssistReport(&aimAssistTarget, &sight);
    portAimAssistWanted(&wanted);
    assert(wanted.any && !wanted.pickNew && wanted.kept == &aimAssistTarget && wanted.holdConeDeg == 18.0f);
    aimAssistLower();

    /* Nobody near on the raise: Light is done for this raise ... */
    aimAssistRaise(PORT_AIM_ASSIST_LIGHT, 1.0f);
    portAimAssistReport(NULL, NULL);
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f && pitchDeg == 0.0f);
    aimAssistLower();
    /* ... and the levels that pull keep looking, without a late snap. */
    aimAssistRaise(PORT_AIM_ASSIST_MEDIUM, 1.0f);
    portAimAssistReport(NULL, NULL);
    portAimAssistWanted(&wanted);
    assert(wanted.any && wanted.pickNew);
    sight = aimAssistSightAt(6.0f, 0.0f);
    portAimAssistReport(&aimAssistOther, &sight);
    assert(nearlyEqual(aimAssistTickOnce(&pitchDeg), 0.25f) && pitchDeg == 0.0f); /* the pull's cap, not a snap */
    aimAssistLower();
}

static void testAimAssistPullAndLock(void)
{
    struct PortAimAssistWanted wanted;
    struct PortAimAssistSight sight;
    f32 turnedYaw, turnedPitch, pitchDeg;

    /* After the raise Medium pulls towards a target that moved off, leaves
     * the body alone and picks again once the target is gone. */
    aimAssistRaise(PORT_AIM_ASSIST_MEDIUM, 1.0f);
    aimAssistRunRaise(4.0f, 0.0f, &turnedYaw, &turnedPitch);
    sight = aimAssistSightAt(3.0f, 0.0f);
    portAimAssistReport(&aimAssistTarget, &sight);
    assert(nearlyEqual(aimAssistTickOnce(&pitchDeg), 0.2f));
    sight = aimAssistSightAt(0.5f, -1.0f);
    portAimAssistReport(&aimAssistTarget, &sight);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f && pitchDeg == 0.0f);
    portAimAssistReport(NULL, NULL);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f);
    portAimAssistWanted(&wanted);
    assert(wanted.any && wanted.pickNew && wanted.kept == NULL);
    aimAssistLower();

    /* Aimbot puts the centre on the target on the first tick it has one,
     * and a tick with no new frame does not turn again. */
    aimAssistRaise(PORT_AIM_ASSIST_AIMBOT, 1.0f);
    sight = aimAssistSightAt(-30.0f, 12.0f);
    portAimAssistReport(&aimAssistTarget, &sight);
    assert(aimAssistTickOnce(&pitchDeg) == -30.0f && pitchDeg == 12.0f);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f && pitchDeg == 0.0f);
    /* The view reads each turn once. */
    sight = aimAssistSightAt(5.0f, 5.0f);
    portAimAssistReport(&aimAssistTarget, &sight);
    portAimAssistTick();
    assert(portAimAssistYawDeg() == 5.0f && portAimAssistYawDeg() == 0.0f);
    assert(portAimAssistPitchDeg() == 5.0f && portAimAssistPitchDeg() == 0.0f);
    aimAssistLower();
}

static void testAimAssistGatesAndPlayers(void)
{
    struct PortAimAssistWanted wanted;
    struct PortAimAssistSight sight = aimAssistSightAt(5.0f, 0.0f);
    f32 pitchDeg;

    /* Demo playback, No Auto Aim and a weapon without Auto-Aim: no target
     * is looked for and nothing turns. */
    ramromFlag = 1;
    aimAssistRaise(PORT_AIM_ASSIST_AIMBOT, 1.0f);
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    portAimAssistReport(&aimAssistTarget, &sight);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f && pitchDeg == 0.0f);
    ramromFlag = 0;
    aimAssistLower();
    aimAssistBlocked = TRUE;
    aimAssistRaise(PORT_AIM_ASSIST_AIMBOT, 1.0f);
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    aimAssistBlocked = FALSE;
    aimAssistLower();
    aimAssistWeaponOk = FALSE;
    aimAssistRaise(PORT_AIM_ASSIST_AIMBOT, 1.0f);
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    aimAssistWeaponOk = TRUE;
    aimAssistLower();

    /* Each player has their own: player 2, not aiming, gets nothing from
     * player 1's target, and an out-of-range player is ignored. */
    aimAssistRaise(PORT_AIM_ASSIST_AIMBOT, 1.0f);
    portAimAssistReport(&aimAssistTarget, &sight);
    selectPlayer(1);
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f && pitchDeg == 0.0f);
    currentPlayer = 7;
    portAimAssistTick();
    portAimAssistReport(&aimAssistTarget, &sight);
    assert(portAimAssistYawDeg() == 0.0f && portAimAssistPitchDeg() == 0.0f);
    selectPlayer(0);
    assert(aimAssistTickOnce(&pitchDeg) == 5.0f);
    /* Lowering the sights drops the target. */
    pollAds(0, 0);
    assert(aimAssistTickOnce(&pitchDeg) == 0.0f);
    portAimAssistWanted(&wanted);
    assert(!wanted.any && wanted.kept == NULL);
    aimAssistLower();
}

/* 120 times a tangent's rounding is more than nearlyEqual allows. */
static s32 aimAssistWithin(f32 a, f32 b, f32 tolerance)
{
    return a - b < tolerance && b - a < tolerance;
}

#include "test_ads_aim_assist_debug.c"

/* The parts of a body the scan tries, where each is, and its free zone. The
 * body is 100 units ahead, 40 wide and 180 tall, Auto-Aim's point at its
 * middle. */
static void testAimAssistParts(void)
{
    const struct PortAimAssistBody body = { 10.0f, 0.0f, 100.0f, -10.0f, 30.0f, -90.0f, 90.0f };
    const f32 sideDeg = portAimAssistAngleDeg(20.0f, 100.0f);
    struct PortAimAssistSight sight;
    f32 x, y;
    s32 part;

    /* The chest first, then the head, then the sides; Headshots Only tries
     * the head alone and judges a target by it. */
    assert(PORT_AIM_ASSIST_PART_CHEST == 0 && PORT_AIM_ASSIST_PART_HEAD == 1 && PORT_AIM_ASSIST_PARTS == 4);
    for (part = 0; part < PORT_AIM_ASSIST_PARTS; part++)
    {
        assert(portAimAssistPartTried(FALSE, part));
        assert(portAimAssistPartTried(TRUE, part) == (part == PORT_AIM_ASSIST_PART_HEAD));
    }
    assert(portAimAssistPartFirst(FALSE) == PORT_AIM_ASSIST_PART_CHEST);
    assert(portAimAssistPartFirst(TRUE) == PORT_AIM_ASSIST_PART_HEAD);

    portAimAssistPartPoint(&body, PORT_AIM_ASSIST_PART_CHEST, &x, &y);
    assert(x == 10.0f && aimAssistWithin(y, 90.0f * PORT_AIM_ASSIST_CHEST_LIFT, 0.001f));
    portAimAssistPartPoint(&body, PORT_AIM_ASSIST_PART_HEAD, &x, &y);
    assert(x == 10.0f && aimAssistWithin(y, -90.0f + 180.0f * PORT_AIM_ASSIST_HEAD_HEIGHT, 0.001f));
    portAimAssistPartPoint(&body, PORT_AIM_ASSIST_PART_LEFT, &x, &y);
    assert(aimAssistWithin(x, 0.0f, 0.001f) && aimAssistWithin(y, 27.0f, 0.001f));
    portAimAssistPartPoint(&body, PORT_AIM_ASSIST_PART_RIGHT, &x, &y);
    assert(aimAssistWithin(x, 20.0f, 0.001f) && aimAssistWithin(y, 27.0f, 0.001f));

    /* The chest: the whole body's width, up to the top of the head. */
    sight = portAimAssistSightFor(&body, PORT_AIM_ASSIST_PART_CHEST);
    assert(aimAssistWithin(sight.yawDeg, portAimAssistAngleDeg(10.0f, 100.0f), 0.001f));
    assert(aimAssistWithin(sight.pitchDeg, portAimAssistAngleDeg(27.0f, 100.0f), 0.001f));
    assert(aimAssistWithin(sight.freeSideDeg, sideDeg, 0.001f) && aimAssistWithin(sight.freeBelowDeg, sideDeg, 0.001f));
    assert(aimAssistWithin(sight.freeAboveDeg, portAimAssistAngleDeg(63.0f, 100.0f), 0.001f));

    /* The head: a small zone, the same all round. */
    sight = portAimAssistSightFor(&body, PORT_AIM_ASSIST_PART_HEAD);
    assert(aimAssistWithin(sight.pitchDeg, portAimAssistAngleDeg(75.6f, 100.0f), 0.001f));
    assert(aimAssistWithin(sight.freeSideDeg, sideDeg * PORT_AIM_ASSIST_HEAD_FREE, 0.001f));
    assert(sight.freeAboveDeg == sight.freeSideDeg && sight.freeBelowDeg == sight.freeSideDeg);

    /* A side: the half of the body on that side, so the zone ends at the
     * middle, which is hidden, and at the body's edge. */
    sight = portAimAssistSightFor(&body, PORT_AIM_ASSIST_PART_LEFT);
    assert(aimAssistWithin(sight.yawDeg, 0.0f, 0.001f));
    assert(aimAssistWithin(sight.freeSideDeg, sideDeg * PORT_AIM_ASSIST_SIDE_SHARE, 0.001f));
    assert(aimAssistWithin(sight.freeAboveDeg, portAimAssistAngleDeg(63.0f, 100.0f), 0.001f));
    sight = portAimAssistSightFor(&body, PORT_AIM_ASSIST_PART_RIGHT);
    assert(aimAssistWithin(sight.yawDeg, portAimAssistAngleDeg(20.0f, 100.0f), 0.001f));
    assert(aimAssistWithin(sight.freeSideDeg, sideDeg * PORT_AIM_ASSIST_SIDE_SHARE, 0.001f));
}

/* Another player is a target in a match, and never one in Co-Op. */
static void testAimAssistTeammates(void)
{
    assert(portAimAssistPlayerAllowed(FALSE, FALSE));
    assert(!portAimAssistPlayerAllowed(FALSE, TRUE));
    assert(!portAimAssistPlayerAllowed(TRUE, FALSE));
    assert(!portAimAssistPlayerAllowed(TRUE, TRUE));
}

static void testAdsAimAssist(void)
{
    const f32 savedDelta = g_GlobalTimerDelta;
    const s32 savedRamrom = ramromFlag;

    testAimAssistSetting();
    testAimAssistTunings();
    testAimAssistGate();
    testAimAssistTeammates();
    testAimAssistAngles();
    testAimAssistSnapStep();
    testAimAssistPullStep();
    testAimAssistRaiseSnaps();
    testAimAssistTwoGuns();
    testAimAssistRaisePicksOnce();
    testAimAssistPullAndLock();
    testAimAssistGatesAndPlayers();
    testAimAssistDebugRules();
    testAimAssistDebugGates();
    testAimAssistDebugPreview();
    testAimAssistDebugTarget();
    testAimAssistParts();
    g_GlobalTimerDelta = savedDelta;
    ramromFlag = savedRamrom;
    selectPlayer(0);
    puts("ADS Aim Assist checks passed: setting, levels, gates, angles, snap at four tick rates and with two guns, pull and free zone, Aimbot lock, pick once per raise, per-player state, debug cone rings, target box and gates, the rings lit at the hip and while held, the body parts tried and their zones.");
}
