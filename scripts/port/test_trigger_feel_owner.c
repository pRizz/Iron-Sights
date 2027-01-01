/* Included by test_trigger_feel.c: Trigger Break (FORK-127) and upstream
 * 1.1.0's Adaptive Triggers on one pad (FORK-148). A small pad stands in for
 * the controller and both sides run in the order the game polls them:
 * upstream's side in the poll tick, this feature in the pad's merge. */

enum { HELD_NONE, HELD_FORK, HELD_UPSTREAM };

typedef struct
{
    PortTrigPad pad;
    int32_t forkHolds;
    int32_t sent;     /* upstream's last decision, -1 for none */
    int32_t held;     /* upstream's effect is on the pad */
    int32_t onPad;    /* what the trigger holds now */
    int32_t writes;
} OwnerRig;

static OwnerRig ownerRig(void)
{
    OwnerRig rig = {0};
    rig.pad = freshPad();
    rig.sent = -1;
    return rig;
}

static void ownerPoll(OwnerRig *rig, int32_t level, int32_t on, int32_t live,
                      int32_t focused)
{
    const PortTrigSettings settings = {level, 0, 1};
    const PortTrigPadFeel ask = {level, rig->forkHolds, on, focused,
                                 live ? 1 : 0};
    const int32_t want = portTrigPadFeelWanted(&ask);
    if (portTrigPadFeelSends(&ask, rig->sent, rig->held))
    {
        rig->held = want != 0;
        rig->onPad = want != 0 ? HELD_UPSTREAM : HELD_NONE;
        rig->writes++;
        portTrigPadForget(&rig->pad);
    }
    rig->sent = want;

    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.inPlay = live && focused;
    const PortTrigOutput out = portTrigPadUpdate(&rig->pad, &in, &settings);
    if (!out.send) return;
    /* portTrigSdlFrame frees only a trigger it holds once fire has no axis;
     * the rig's fire axis is always there, so every send is written. */
    rig->forkHolds = out.fx.mode != PORT_TRIG_FX_OFF;
    rig->onPad = rig->forkHolds ? HELD_FORK : HELD_NONE;
    rig->writes++;
}

static void ownerSettle(OwnerRig *rig, int32_t level, int32_t on,
                        int32_t live, int32_t focused)
{
    for (int i = 0; i < 3; i++) ownerPoll(rig, level, on, live, focused);
}

static void test_each_pairing_has_one_owner(void)
{
    static const struct { int32_t level, on, owner; } kPairs[] = {
        {0, 0, HELD_NONE}, {2, 0, HELD_FORK},
        {0, 1, HELD_UPSTREAM}, {2, 1, HELD_FORK}};
    for (size_t i = 0; i < sizeof kPairs / sizeof kPairs[0]; i++)
    {
        // Arrange
        OwnerRig rig = ownerRig();

        // Act
        ownerSettle(&rig, kPairs[i].level, kPairs[i].on, 1, 1);

        // Assert
        EXPECT(rig.onPad == kPairs[i].owner);
        EXPECT(rig.forkHolds + rig.held == (kPairs[i].owner != HELD_NONE));
    }
}

static void test_leaving_play_or_focus_frees_either(void)
{
    for (int32_t level = 0; level <= 2; level += 2)
    {
        // Arrange
        OwnerRig paused = ownerRig(), unfocused = ownerRig();
        ownerSettle(&paused, level, 1, 1, 1);
        ownerSettle(&unfocused, level, 1, 1, 1);

        // Act
        ownerPoll(&paused, level, 1, 0, 1);
        ownerPoll(&unfocused, level, 1, 1, 0);

        // Assert
        EXPECT(paused.onPad == HELD_NONE);
        EXPECT(unfocused.onPad == HELD_NONE);
    }
}

static void test_hand_over_in_play_never_strands_an_effect(void)
{
    // Arrange: every change of the two settings, back and forth, in play.
    for (int from = 0; from < 4; from++)
    {
        for (int to = 0; to < 4; to++)
        {
            OwnerRig rig = ownerRig();
            ownerSettle(&rig, (from & 1) * 2, from >> 1, 1, 1);

            // Act
            ownerSettle(&rig, (to & 1) * 2, to >> 1, 1, 1);

            // Assert
            const int32_t owner = (to & 1) ? HELD_FORK
                                : (to >> 1) ? HELD_UPSTREAM : HELD_NONE;
            EXPECT(rig.onPad == owner);
            ownerPoll(&rig, (to & 1) * 2, to >> 1, 0, 1);
            EXPECT(rig.onPad == HELD_NONE);
        }
    }
}

static void test_a_settled_pad_is_not_written_again(void)
{
    // Arrange
    OwnerRig rig = ownerRig();
    ownerSettle(&rig, 0, 1, 1, 1);
    const int32_t writes = rig.writes;

    // Act
    ownerSettle(&rig, 0, 1, 1, 1);

    // Assert
    EXPECT(rig.writes == writes);
}

static void test_both_off_writes_nothing(void)
{
    // Arrange
    OwnerRig rig = ownerRig();

    // Act
    ownerSettle(&rig, 0, 0, 1, 1);
    ownerSettle(&rig, 0, 0, 0, 0);

    // Assert
    EXPECT(rig.writes == 0);
}

static void test_thud_follows_rumble_strength(void)
{
    // Assert: as placed at the default, scaled and never past full range.
    EXPECT(portTrigThudMotor(40000, 75) == 40000);
    EXPECT(portTrigThudMotor(30000, 25) == 10000);
    EXPECT(portTrigThudMotor(65535, 100) == 65535);
    EXPECT(portTrigThudMotor(40000, 0) == 0);
}
