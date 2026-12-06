/* Included by test_hud.c: Kill Markers (FORK-106). The hit that kills holds
 * its marker longer, a later pellet of its blast keeps it, a later shot starts
 * a plain marker, and the row does nothing while it or Hit Markers is off. */

static void testKillMarkers(void)
{
    s32 killMarkers = 0;

    /* Arrange: player 1 with no marker, the setting at its default. */
    assert(portHudOptionGet("kill_markers", &killMarkers) && killMarkers == 1);
    portHudReset(1);

    /* A hit that does not kill is a plain marker. */
    portHudHit(1, 0, 0);
    assert(!phState[1].kill && phState[1].hitTime == HUD_HIT_TIME);

    /* A headshot kill is a kill's marker, and a body pellet of the same
     * blast hides neither the kill nor the headshot. */
    phState[1].hitTime = 0;
    portHudHit(1, 1, 1);
    assert(phState[1].kill && phState[1].headshot && phState[1].hitTime == HUD_KILL_TIME);
    portHudHit(1, 0, 0);
    assert(phState[1].kill && phState[1].headshot && phState[1].hitTime == HUD_KILL_TIME);

    /* Three timer units later is another shot: its marker is its own. */
    phState[1].hitTime = HUD_KILL_TIME - 3.0f;
    portHudHit(1, 0, 0);
    assert(!phState[1].kill && !phState[1].headshot && phState[1].hitTime == HUD_HIT_TIME);

    /* A kill after a plain hit of the same blast turns the marker. */
    phState[1].hitTime = HUD_HIT_TIME - 1.0f;
    portHudHit(1, 0, 1);
    assert(phState[1].kill && phState[1].hitTime == HUD_KILL_TIME);

    /* Off: a shown kill marker becomes a plain one, and a kill is a plain hit. */
    assert(portHudOptionSet("kill_markers", 0));
    assert(!phState[1].kill && phState[1].hitTime > 0);
    phState[1].hitTime = 0;
    portHudHit(1, 0, 1);
    assert(!phState[1].kill && phState[1].hitTime == HUD_HIT_TIME);
    assert(portHudOptionSet("kill_markers", 1));

    /* Kill Markers needs Hit Markers. */
    portHudOptionSet("hit_markers", 0);
    portHudHit(1, 0, 1);
    assert(phState[1].hitTime == 0);
    portHudOptionSet("hit_markers", 1);
    portHudReset(1);
}
