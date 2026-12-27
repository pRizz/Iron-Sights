/* Included by test_hud.c after the objective cue's fixtures: the Mission
 * Status Mark (FORK-147). Which mark a mission's objectives ask for, when it
 * waits for its card, that it has no entrance, and its place at the top
 * right. */

/* The decomp's math.h has no fabsf. */
static f32 markAbs(f32 x) { return x < 0 ? -x : x; }

static void markRun(PortMissionMarkState *state, s32 target, f32 units)
{
    /* one frame at a time at 60 a second, as the HUD advances it */
    for (; units > 0; units -= 1.0f) portMissionMarkAdvance(state, target, units < 1.0f ? units : 1.0f);
}

static void testMissionMarkFailedObjective(void)
{
    /* Arrange: three objectives, the last asked for only on Secret Agent. */
    CueObjective entries[3];
    struct objective_entry *objectives[3] = {&entries[0].start, &entries[1].start, &entries[2].start};
    OBJECTIVESTATUS statuses[3] = {OBJECTIVESTATUS_COMPLETE, OBJECTIVESTATUS_INCOMPLETE, OBJECTIVESTATUS_FAILED};
    s32 i;
    for (i = 0; i < 3; i++) { cueSteps(&entries[i], 0, NULL); entries[i].start.difficulty = DIFFICULTY_AGENT; }
    entries[2].start.difficulty = DIFFICULTY_SECRET;
    /* Act / assert: a failure counts only at a difficulty that asks for it. */
    assert(!portMissionObjectiveFailed(DIFFICULTY_AGENT, 3, objectives, statuses));
    assert(portMissionObjectiveFailed(DIFFICULTY_SECRET, 3, objectives, statuses));
    statuses[1] = OBJECTIVESTATUS_FAILED;
    assert(portMissionObjectiveFailed(DIFFICULTY_AGENT, 3, objectives, statuses));
    assert(!portMissionObjectiveFailed(DIFFICULTY_AGENT, 1, objectives, statuses));
    assert(!portMissionObjectiveFailed(DIFFICULTY_AGENT, 0, objectives, statuses));
    assert(!portMissionObjectiveFailed(DIFFICULTY_AGENT, 3, NULL, statuses));
    /* The HUD records both states from the game's one call a frame. */
    portHudReset(0);
    statuses[1] = OBJECTIVESTATUS_COMPLETE;
    portHudObjectiveProgress(LEVELID_FRIGATE, DIFFICULTY_AGENT, 3, objectives, statuses);
    assert(phState[0].markReady && !phState[0].markFailed);
    statuses[1] = OBJECTIVESTATUS_FAILED;
    portHudObjectiveProgress(LEVELID_FRIGATE, DIFFICULTY_AGENT, 3, objectives, statuses);
    assert(!phState[0].markReady && phState[0].markFailed);
    portHudReset(0);
    assert(!phState[0].markFailed && phState[0].mark.kind == PORT_MISSION_MARK_NONE);
}

static void testMissionMarkWaitsForItsCard(void)
{
    HudState *h = &phState[0];
    /* Arrange: the mission can be finished, and no alert is queued. */
    portHudReset(0);
    h->markReady = 1;
    /* Act / assert: nothing to wait for (Objective Alerts off shows none). */
    assert(phMarkTarget(h) == PORT_MISSION_MARK_READY);
    /* Its cue behind the objective that completed the set: it waits. */
    assert(portHudObjective(2, 2, OBJECTIVESTATUS_COMPLETE, "last objective"));
    assert(portHudObjective(-1, 0, OBJECTIVESTATUS_COMPLETE, "Finish the mission"));
    assert(phMarkTarget(h) == PORT_MISSION_MARK_NONE);
    phAdvance(h, HUD_TOAST_LIFETIME);
    assert(h->toastCount == 1 && phMarkTarget(h) == PORT_MISSION_MARK_READY);
    /* A failure wins over the check, and waits for its own card. */
    h->markFailed = 1;
    assert(phMarkTarget(h) == PORT_MISSION_MARK_FAILED); /* one card, not its: none of its to wait for */
    assert(portHudObjective(1, 1, OBJECTIVESTATUS_FAILED, "failed objective"));
    assert(phMarkTarget(h) == PORT_MISSION_MARK_NONE);
    phAdvance(h, HUD_TOAST_LIFETIME);
    assert(phMarkTarget(h) == PORT_MISSION_MARK_FAILED);
    /* A cross already drawn stays through a second failure's wait. */
    h->mark.kind = PORT_MISSION_MARK_FAILED;
    assert(portHudObjective(0, 0, OBJECTIVESTATUS_COMPLETE, "another"));
    assert(portHudObjective(3, 3, OBJECTIVESTATUS_FAILED, "second failure"));
    assert(phMarkTarget(h) == PORT_MISSION_MARK_FAILED);
    h->markFailed = h->markReady = 0;
    assert(phMarkTarget(h) == PORT_MISSION_MARK_NONE);
    portHudReset(0);
}

/* No entrance (owner decision, 2026-12-27): either mark is whole and at
 * rest from the frame it begins, and the same in every frame after. */
static void testMissionMarkNoEntrance(void)
{
    const s32 kinds[2] = {PORT_MISSION_MARK_READY, PORT_MISSION_MARK_FAILED};
    s32 k, i;
    for (k = 0; k < 2; k++) {
        PortMissionMarkState state = {0};
        PortMissionMarkFrame f;
        /* Arrange / act: nothing is drawn until a mark is asked for. */
        assert(portMissionMarkFrame(&state).alpha == 0 && portMissionMarkPresence(&state) == 0);
        portMissionMarkAdvance(&state, PORT_MISSION_MARK_NONE, 5);
        assert(state.kind == PORT_MISSION_MARK_NONE && portMissionMarkFrame(&state).alpha == 0);
        portMissionMarkAdvance(&state, kinds[k], 1);
        /* Assert: at its resting opacity at once, and its row has made room. */
        f = portMissionMarkFrame(&state);
        assert(f.kind == kinds[k] && f.alpha == PORT_MISSION_MARK_REST && portMissionMarkPresence(&state) == 1);
        for (i = 0; i < 240; i++) {
            portMissionMarkAdvance(&state, kinds[k], 1);
            f = portMissionMarkFrame(&state);
            assert(f.kind == kinds[k] && f.alpha == PORT_MISSION_MARK_REST && portMissionMarkPresence(&state) == 1);
        }
        assert(state.age == PORT_MISSION_MARK_SETTLED);
    }
}

static void testMissionMarkLeavesAndReturns(void)
{
    PortMissionMarkState state = {0};
    /* Arrange: a settled check. */
    markRun(&state, PORT_MISSION_MARK_READY, 400);
    /* Act / assert: no longer true, it fades over 300 ms and is gone. */
    markRun(&state, PORT_MISSION_MARK_NONE, PORT_MISSION_MARK_FADE / 2);
    assert(state.kind == PORT_MISSION_MARK_READY);
    assert(markAbs(portMissionMarkFrame(&state).alpha - PORT_MISSION_MARK_REST * 0.5f) < 0.001f);
    /* True again before it has gone: it comes back to its full opacity. */
    markRun(&state, PORT_MISSION_MARK_READY, PORT_MISSION_MARK_FADE);
    assert(state.kind == PORT_MISSION_MARK_READY && state.fade == 1 && state.age == PORT_MISSION_MARK_SETTLED);
    markRun(&state, PORT_MISSION_MARK_NONE, PORT_MISSION_MARK_FADE + 1);
    assert(state.kind == PORT_MISSION_MARK_NONE && portMissionMarkFrame(&state).alpha == 0);
    /* A check gives way to the cross: it fades first, then the cross is there. */
    markRun(&state, PORT_MISSION_MARK_READY, 400);
    markRun(&state, PORT_MISSION_MARK_FAILED, PORT_MISSION_MARK_FADE - 1);
    assert(state.kind == PORT_MISSION_MARK_READY);
    markRun(&state, PORT_MISSION_MARK_FAILED, 2);
    assert(state.kind == PORT_MISSION_MARK_FAILED && state.age < 2 && state.fade == 1);
    assert(portMissionMarkFrame(&state).alpha == PORT_MISSION_MARK_REST);
    /* A stalled frame's negative or huge step does no harm. */
    portMissionMarkAdvance(&state, PORT_MISSION_MARK_FAILED, -5);
    assert(state.age >= 0);
    portMissionMarkAdvance(&state, PORT_MISSION_MARK_FAILED, 100000);
    assert(state.age == PORT_MISSION_MARK_SETTLED && state.fade == 1);
}

static void testMissionMarkPlace(void)
{
    s32 value = 0;
    /* Arrange / act / assert: seven units under the view's top, and three
     * under the NOCLIP label and the subtitle bar while they show. */
    assert(portHudMissionMarkLayoutTop(0, 0, 0) == 7);
    assert(portHudMissionMarkLayoutTop(12, 0, 0) == 19);
    assert(portHudMissionMarkLayoutTop(0, 19, 0) == 22);
    assert(portHudMissionMarkLayoutTop(0, 19, 46) == 49);
    assert(portHudMissionMarkLayoutTop(0, 3, 2) == 7); /* neither reaches it */
    {   /* what shares its row: left of it by the gap while it is in its
         * corner, at the corner's right edge while it is away, on its
         * centre line either way */
        PortHudBox box;
        s32 right = 0, before = 312, step;
        f32 top = 0;
        memset(&box, 0, sizeof(box));
        box.x = 302; box.right = 312; box.y = 7; box.bottom = 17;
        portHudMissionMarkRow(&box, 1.0f, 11, 4, &right, &top);
        assert(right == 298);
        assert(markAbs(top + 5.5f - 12.0f) < 0.001f); /* the row's middle is the mark's */
        portHudMissionMarkRow(&box, 0.0f, 11, 4, &right, &top);
        assert(right == 312 && markAbs(top + 5.5f - 12.0f) < 0.001f);
        for (step = 0; step <= 20; step++) { /* it makes room without going back */
            portHudMissionMarkRow(&box, (f32)step / 20.0f, 11, 4, &right, &top);
            assert(right <= before && right >= 298);
            before = right;
        }
        portHudMissionMarkRow(&box, 1.0f, 10, 0, &right, &top);
        assert(right == 302 && markAbs(top - 7.0f) < 0.001f);
    }
    {   /* the row is drawn unless the game has its HUD messages off */
        const u32 before = g_CurrentPlayer->hudmessoff;
        g_CurrentPlayer->hudmessoff = 0;
        assert(portHudCornerRowShown());
        g_CurrentPlayer->hudmessoff = 4; /* the health display after a hit */
        assert(!portHudCornerRowShown());
        g_CurrentPlayer->hudmessoff = before;
    }
    {   /* its place: a mark begins where it belongs, moves to its corner
         * over the glide once the card has gone and back when one comes */
        PortMissionMarkState docked;
        f32 share, last = 1.0f;
        s32 step;
        memset(&docked, 0, sizeof(docked));
        assert(portMissionMarkPresence(&docked) == 0);
        portMissionMarkAdvance(&docked, PORT_MISSION_MARK_READY, 1);
        assert(portMissionMarkDock(&docked, 1, 1) == 1.0f); /* born on its card */
        portMissionMarkAdvance(&docked, PORT_MISSION_MARK_READY, 1);
        assert(portMissionMarkDock(&docked, 1, 1) == 1.0f);
        for (step = 0; step < (s32)PORT_MISSION_MARK_GLIDE; step++) {
            portMissionMarkAdvance(&docked, PORT_MISSION_MARK_READY, 1);
            share = portMissionMarkDock(&docked, 0, 1);
            assert(share >= 0 && share <= last);
            last = share;
        }
        assert(last < 0.001f && portMissionMarkDock(&docked, 0, 100000) == 0.0f);
        assert(markAbs(portMissionMarkPresence(&docked) - 1.0f) < 0.001f);
        assert(portMissionMarkDock(&docked, 1, PORT_MISSION_MARK_GLIDE * 0.5f) == 0.5f); /* eased: half way at half time */
        assert(portMissionMarkDock(&docked, 1, -5) == 0.5f);
        assert(portMissionMarkDock(&docked, 1, 100000) == 1.0f);
        memset(&docked, 0, sizeof(docked));
        portMissionMarkAdvance(&docked, PORT_MISSION_MARK_FAILED, 1);
        assert(portMissionMarkDock(&docked, 0, 1) == 0.0f); /* no card: born in its corner */
        assert(portMissionMarkPresence(&docked) == 1);      /* and the row has made room at once */
        portMissionMarkAdvance(&docked, PORT_MISSION_MARK_NONE, PORT_MISSION_MARK_FADE * 0.5f);
        assert(markAbs(portMissionMarkPresence(&docked) - 0.5f) < 0.001f); /* it gives the room back as it fades */
    }
    /* On the objective card it sits 5 units in from the card's right end
     * and on its middle line, 15 down: with its dark outline it is clear of
     * the card's text, which ends 19 units in. */
    assert(5 + 2 * HUD_MARK_RADIUS + HUD_MARK_WEIGHT * (0.5f + 7.0f / 18.0f) < 19);
    assert(PORT_HUD_MISSION_MARK_SIZE == (s32)(2.0f * HUD_MARK_RADIUS));
    /* The colour has full alpha: the mark's opacity is applied when it is drawn. */
    assert(phMarkColor(PORT_MISSION_MARK_READY) == (HUD_MARK_GREEN | 255));
    assert(phMarkColor(PORT_MISSION_MARK_FAILED) == (HUD_MARK_RED | 255));
    /* Mission Status Mark is on by default. */
    assert(portHudOptionGet("mission_status_mark", &value) && value == 1);
    assert(portHudOptionSet("mission_status_mark", 0));
    assert(portHudOptionGet("mission_status_mark", &value) && value == 0);
    assert(portHudOptionSet("mission_status_mark", 1));
}

static void testMissionMark(void)
{
    testMissionMarkFailedObjective();
    testMissionMarkWaitsForItsCard();
    testMissionMarkNoEntrance();
    testMissionMarkLeavesAndReturns();
    testMissionMarkPlace();
}
