/* Included by test_ads_aim_assist.c, after its helpers: Debug Aim Assist Cone
 * (FORK-109). Which rings a level shows, where things land, the gates, the
 * rings lit at the hip and while a target is held, and the target's box. */

/* Debug Aim Assist Cone: which rings a level shows and where things land. */
static void testAimAssistDebugRules(void)
{
    const f32 yaws[] = { 0.5f, 3.0f, -0.9f, -1.1f, 0.0f, 0.0f, 0.0f };
    const f32 pitches[] = { 0.0f, 0.0f, 0.9f, 0.0f, 1.1f, -1.9f, -2.1f };
    struct PortAimAssistTuning tuning;
    struct PortAimAssistDebugBox box;
    f32 coneDeg, holdConeDeg;
    s32 i;

    /* Light looks once, so it has no hold ring; Aimbot and Off have no cone. */
    tuning = portAimAssistTuningFor(PORT_AIM_ASSIST_LIGHT);
    portAimAssistDebugCones(&tuning, &coneDeg, &holdConeDeg);
    assert(coneDeg == 4.0f && holdConeDeg == 0.0f);
    tuning = portAimAssistTuningFor(PORT_AIM_ASSIST_HEAVY);
    portAimAssistDebugCones(&tuning, &coneDeg, &holdConeDeg);
    assert(coneDeg == 12.0f && holdConeDeg == 12.0f * PORT_AIM_ASSIST_HOLD_CONE);
    tuning = portAimAssistTuningFor(PORT_AIM_ASSIST_AIMBOT);
    portAimAssistDebugCones(&tuning, &coneDeg, &holdConeDeg);
    assert(coneDeg == 0.0f && holdConeDeg == 0.0f);
    tuning = portAimAssistTuningFor(PORT_AIM_ASSIST_OFF);
    portAimAssistDebugCones(&tuning, &coneDeg, &holdConeDeg);
    assert(coneDeg == 0.0f && holdConeDeg == 0.0f);

    /* An angle is drawn where the scan's own angle rule would read it back. */
    assert(portAimAssistDebugOffset(0.0f, 120.0f) == 0.0f);
    assert(aimAssistWithin(portAimAssistDebugOffset(45.0f, 120.0f), 120.0f, 0.001f));
    assert(aimAssistWithin(portAimAssistAngleDeg(portAimAssistDebugOffset(7.0f, 100.0f), 100.0f), 7.0f, 0.001f));

    /* A target right of and above the centre is drawn right of and above it
     * (screen y runs down), inside its zone, with the head room on top. */
    {
        const struct PortAimAssistSight sight = aimAssistSightAt(3.0f, 2.0f);
        box = portAimAssistDebugBoxFor(&sight, 160.0f, 120.0f, 200.0f, 200.0f);
        assert(box.x > 160.0f && box.y < 120.0f);
        assert(box.left < box.x && box.x < box.right && box.top < box.y && box.y < box.bottom);
        assert(box.y - box.top > box.bottom - box.y);
    }

    /* A ring's label is centred over the ring's top and clear of its line. */
    {
        s32 left, top;
        portAimAssistDebugLabelAt(160.0f, 90.0f, 30, 5, &left, &top);
        assert(left == 145 && top == 83 && top + 5 < 90);
        assert(strcmp(PORT_AIM_ASSIST_DEBUG_CONE_LABEL, PORT_AIM_ASSIST_DEBUG_HOLD_LABEL) != 0);
    }

    /* The centre is inside the drawn zone exactly when the pull's rule says
     * it is on the body, either side of each edge. */
    for (i = 0; i < 7; i++)
    {
        const struct PortAimAssistSight sight = aimAssistSightAt(yaws[i], pitches[i]);
        box = portAimAssistDebugBoxFor(&sight, 160.0f, 120.0f, 200.0f, 200.0f);
        assert((box.left <= 160.0f && 160.0f <= box.right && box.top <= 120.0f && 120.0f <= box.bottom)
               == portAimAssistInFreeZone(&sight));
    }
}

/* Debug Aim Assist Cone: off by default, and nothing where the assist cannot act. */
static void testAimAssistDebugGates(void)
{
    const s32 opt = portOptFind("show_aim_assist_cone");
    struct PortAimAssistDebugView view;
    s32 value = -1;

    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(strcmp(portOptLabel(opt), "Debug Aim Assist Cone\n") == 0);
    assert(portJoyPortOptionGet("show_aim_assist_cone", &value) && value == PORT_AIM_ASSIST_DEBUG_DEFAULT && value == 0);
    selectPlayer(0);
    assert(portJoyPortOptionSet("ads_aim_assist", PORT_AIM_ASSIST_MEDIUM));
    assert(!portAimAssistDebugView(&view));
    assert(portJoyPortSetOption("show_aim_assist_cone", "1"));
    assert(portJoyPortOptionGet("show_aim_assist_cone", &value) && value == 1);

    /* At the hip: both rings, to read before the raise, and no target. */
    assert(portAimAssistDebugView(&view) && view.coneDeg == 7.0f && view.holdConeDeg == 10.5f && !view.hasTarget);

    /* A weapon without Auto-Aim, a demo, No Auto Aim, the assist Off: nothing. */
    aimAssistWeaponOk = FALSE;
    assert(!portAimAssistDebugView(&view));
    aimAssistWeaponOk = TRUE;
    ramromFlag = 1;
    assert(!portAimAssistDebugView(&view));
    ramromFlag = 0;
    aimAssistBlocked = TRUE;
    assert(!portAimAssistDebugView(&view));
    aimAssistBlocked = FALSE;
    assert(portJoyPortOptionSet("ads_aim_assist", PORT_AIM_ASSIST_OFF));
    assert(!portAimAssistDebugView(&view));
    currentPlayer = 7;
    assert(portJoyPortOptionSet("ads_aim_assist", PORT_AIM_ASSIST_MEDIUM) && !portAimAssistDebugView(&view));
    selectPlayer(0);
    assert(portJoyPortOptionSet("ads_aim_assist", PORT_AIM_ASSIST_OFF));
}

/* Debug Aim Assist Cone with the sights down: the scan looks for whom a raise
 * now would take, and the cone's ring lights for them. Expects the setting on
 * and leaves it on. */
static void testAimAssistDebugPreview(void)
{
    const struct PortAimAssistSight inCone = aimAssistSightAt(3.0f, 1.0f);
    struct PortAimAssistWanted wanted;
    struct PortAimAssistDebugView view;

    selectPlayer(0);
    assert(portJoyPortOptionSet("ads_aim_assist", PORT_AIM_ASSIST_MEDIUM));
    portAimAssistWanted(&wanted);
    assert(wanted.any && wanted.pickNew && wanted.kept == NULL && wanted.coneDeg == 7.0f);
    assert(portAimAssistDebugView(&view) && !view.wouldTake && !portAimAssistDebugRingLit(&view, FALSE));
    portAimAssistReport(&aimAssistTarget, &inCone);
    assert(portAimAssistDebugView(&view) && view.wouldTake && !view.hasTarget && view.sight.yawDeg == 3.0f);
    assert(!view.hasFreeZone && !view.pulling);
    assert(portAimAssistDebugRingLit(&view, FALSE) && !portAimAssistDebugRingLit(&view, TRUE));

    /* Each scan starts over, and a scan that finds nobody lights nothing. */
    portAimAssistWanted(&wanted);
    assert(portAimAssistDebugView(&view) && !view.wouldTake);
    portAimAssistReport(NULL, NULL);
    assert(portAimAssistDebugView(&view) && !view.wouldTake && !portAimAssistDebugRingLit(&view, FALSE));

    /* Where the assist cannot act, or with the overlay off, the hip is not scanned. */
    aimAssistWeaponOk = FALSE;
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    aimAssistWeaponOk = TRUE;
    assert(portJoyPortOptionSet("show_aim_assist_cone", 0));
    portAimAssistWanted(&wanted);
    assert(!wanted.any);
    assert(portJoyPortOptionSet("show_aim_assist_cone", 1));

    /* The raise starts without the hip's find; a held target lights both rings. */
    portAimAssistWanted(&wanted);
    portAimAssistReport(&aimAssistTarget, &inCone);
    aimAssistRaise(PORT_AIM_ASSIST_MEDIUM, 1.0f);
    assert(portAimAssistDebugView(&view) && !view.wouldTake && !view.hasTarget);
    portAimAssistReport(&aimAssistTarget, &inCone);
    assert(portAimAssistDebugView(&view) && view.hasTarget && !view.wouldTake);
    assert(portAimAssistDebugRingLit(&view, FALSE) && portAimAssistDebugRingLit(&view, TRUE));
    aimAssistLower();
}

/* Debug Aim Assist Cone: the held target, its free zone and the pull's colour.
 * Leaves the setting off again. */
static void testAimAssistDebugTarget(void)
{
    const struct PortAimAssistSight away = aimAssistSightAt(5.0f, 0.0f), onBody = aimAssistSightAt(0.5f, 0.0f);
    struct PortAimAssistDebugView view;
    f32 turnedYaw, turnedPitch;

    /* Medium: the raise's target shows with its zone; the snap is not the
     * pull. Once the sights are up, the pull acts only off the body. */
    aimAssistRaise(PORT_AIM_ASSIST_MEDIUM, 1.0f);
    portAimAssistReport(&aimAssistTarget, &away);
    assert(portAimAssistDebugView(&view) && view.hasTarget && view.hasFreeZone && !view.pulling);
    assert(view.sight.yawDeg == 5.0f && view.sight.freeAboveDeg == 2.0f);
    aimAssistRunRaise(5.0f, 0.0f, &turnedYaw, &turnedPitch);
    portAimAssistReport(&aimAssistTarget, &away);
    assert(portAimAssistDebugView(&view) && view.hasTarget && view.pulling);
    portAimAssistReport(&aimAssistTarget, &onBody);
    assert(portAimAssistDebugView(&view) && view.hasTarget && !view.pulling);
    portAimAssistReport(NULL, NULL);
    assert(portAimAssistDebugView(&view) && !view.hasTarget && view.coneDeg == 7.0f);
    aimAssistLower();

    /* Light: the target shows during the snap and not after, when it has
     * stopped looking; it has no zone. */
    aimAssistRaise(PORT_AIM_ASSIST_LIGHT, 1.0f);
    portAimAssistReport(&aimAssistTarget, &away);
    assert(portAimAssistDebugView(&view) && view.hasTarget && !view.hasFreeZone && view.holdConeDeg == 0.0f);
    aimAssistRunRaise(3.0f, 0.0f, &turnedYaw, &turnedPitch);
    assert(portAimAssistDebugView(&view) && !view.hasTarget && view.coneDeg == 4.0f);
    aimAssistLower();

    /* Aimbot: the target, no ring and no zone. */
    aimAssistRaise(PORT_AIM_ASSIST_AIMBOT, 1.0f);
    portAimAssistReport(&aimAssistTarget, &away);
    assert(portAimAssistDebugView(&view) && view.hasTarget && !view.hasFreeZone && view.coneDeg == 0.0f);
    aimAssistLower();
    assert(portJoyPortOptionSet("show_aim_assist_cone", PORT_AIM_ASSIST_DEBUG_DEFAULT) && !portAimAssistDebugView(&view));
}
