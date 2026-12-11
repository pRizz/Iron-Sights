/* Included by test_trigger_feel.c: Reload Feel's trigger tick and the
 * per-player click notes (reload_feel_plan.md). */

static void test_tick_fx_is_a_sharp_whole_pull_vibration(void)
{
    // Act
    const PortTrigFx fx = portTrigTickFx(&kStandardMiddle);

    // Assert
    EXPECT(fx.mode == PORT_TRIG_FX_VIBRATION);
    EXPECT(fx.start == 0 && fx.end == 9);
    EXPECT(fx.strength == 8 && fx.frequency == 30);
}

static void test_tick_off_when_feature_off(void)
{
    // Arrange
    const PortTrigSettings off = {0, 0, 1};

    // Act
    const PortTrigFx fx = portTrigTickFx(&off);

    // Assert
    EXPECT(fx.mode == PORT_TRIG_FX_OFF);
}

static void test_tick_replaces_slack_then_returns(void)
{
    // Arrange: reloading, so the trigger is slack.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.gun.canFire = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.tick = 1;
    const PortTrigOutput ticking = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.tick = 0;
    const PortTrigOutput after = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(ticking.fx.mode == PORT_TRIG_FX_VIBRATION && ticking.send == 1);
    EXPECT(after.fx.mode == PORT_TRIG_FX_OFF && after.send == 1);
}

static void test_tick_needs_play(void)
{
    // Arrange: a pause opened during the reload.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.inPlay = 0;
    in.tick = 1;

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_OFF);
}

static void test_click_taken_once_per_player(void)
{
    // Arrange
    portTrigNotesReset();

    // Act
    portTrigNoteClick(1);
    const int32_t trigger = portTrigTakeTriggerClick(1);
    const int32_t triggerAgain = portTrigTakeTriggerClick(1);
    const int32_t pad = portTrigTakePadClick(1);
    const int32_t otherPlayer = portTrigTakeTriggerClick(0);

    // Assert
    EXPECT(trigger == 1 && triggerAgain == 0);
    EXPECT(pad == 1);
    EXPECT(otherPlayer == 0);
}

static void test_notes_reset_clears_clicks(void)
{
    // Arrange
    portTrigNotesReset();
    portTrigNoteClick(2);

    // Act
    portTrigNotesReset();

    // Assert
    EXPECT(portTrigTakeTriggerClick(2) == 0);
    EXPECT(portTrigTakePadClick(2) == 0);
}
