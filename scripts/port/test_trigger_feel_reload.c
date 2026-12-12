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

static void test_click_expires_when_no_pad_takes_it(void)
{
    // Arrange: a keyboard player's reload; no pad takes the click.
    const PortTrigGun gun = {ITEM_WPPK, 0, 0, 0, ITEM_WPPK, 0};
    portTrigNotesReset();
    portTrigNoteClick(0);

    // Act: the gun ticks on.
    for (int32_t i = 0; i < 4; i++) portTrigNoteGun(0, &gun);

    // Assert
    EXPECT(portTrigTakeTriggerClick(0) == 0);
    EXPECT(portTrigTakePadClick(0) == 0);
}

static void test_click_survives_its_own_gun_tick(void)
{
    // Arrange: the click is noted inside the gun tick that then notes the
    // gun, before any poll can take it.
    const PortTrigGun gun = {ITEM_WPPK, 0, 0, 0, ITEM_WPPK, 0};
    portTrigNotesReset();
    portTrigNoteClick(0);

    // Act
    portTrigNoteGun(0, &gun);

    // Assert
    EXPECT(portTrigTakeTriggerClick(0) == 1);
    EXPECT(portTrigTakePadClick(0) == 1);
}

static void test_pull_during_tick_needs_a_new_pull(void)
{
    // Arrange: reloading, trigger at rest, then the click's tick plays and
    // the player pulls all the way through it.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.gun.canFire = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.tick = 1;
    in.axis = 32767;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.tick = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act: the gun becomes ready with the trigger still held.
    in.gun.canFire = 1;
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert: no shot without a felt break.
    EXPECT(out.fireDown == 0);
}

static void test_ready_during_tick_needs_a_new_pull(void)
{
    // Arrange: pulled through the slack of a reload, then the click ticks.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.gun.canFire = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.tick = 1;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act: the gun is ready while the tick still plays, then after it.
    in.gun.canFire = 1;
    const PortTrigOutput during = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.tick = 0;
    const PortTrigOutput after = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(during.fireDown == 0);
    EXPECT(after.fireDown == 0);
}

static void test_no_thud_out_of_play(void)
{
    // Act
    const int32_t inDemo = portTrigThudWanted(1, 1, 1, 0);
    const int32_t inPlay = portTrigThudWanted(1, 1, 1, 1);

    // Assert
    EXPECT(inDemo == 0);
    EXPECT(inPlay == 1);
}

static void test_no_thud_without_click_feel_or_free_motors(void)
{
    // Assert
    EXPECT(portTrigThudWanted(0, 1, 1, 1) == 0);
    EXPECT(portTrigThudWanted(1, 0, 1, 1) == 0);
    EXPECT(portTrigThudWanted(1, 1, 0, 1) == 0);
}

static void test_click_pulses_twice_with_a_clear_gap(void)
{
    // Act / Assert: two 80 ms pulses, 276 ms apart so they feel like two,
    // the first 102 ms after the click (tuned by the owner in Rumble Lab,
    // 2026-12-11).
    EXPECT(portTrigClickPulse(0) == 0);
    EXPECT(portTrigClickPulse(101) == 0);
    EXPECT(portTrigClickPulse(102) == 1);
    EXPECT(portTrigClickPulse(181) == 1);
    EXPECT(portTrigClickPulse(182) == 0);
    EXPECT(portTrigClickPulse(457) == 0);
    EXPECT(portTrigClickPulse(458) == 2);
    EXPECT(portTrigClickPulse(537) == 2);
}

static void test_click_pulses_end_after_the_second(void)
{
    // Act / Assert
    EXPECT(portTrigClickPulse(538) == PORT_TRIG_CLICK_OVER);
    EXPECT(portTrigClickPulse(5000) == PORT_TRIG_CLICK_OVER);
}

static void test_shipped_figures(void)
{
    // Act
    const PortReloadFeelFigures *f = portReloadFeelFigures();

    // Assert
    EXPECT(f->firstMs == 102 && f->firstLen == 80);
    EXPECT(f->secondMs == 458 && f->secondLen == 80);
    EXPECT(f->thudLow == 0x9000 && f->thudHigh == 0x3000);
    EXPECT(f->tickStrength == 8 && f->tickHz == 30);
    EXPECT(f->thudOn == 1 && f->tickOn == 1);
}

static void test_unequal_lengths(void)
{
    // Arrange
    const PortReloadFeelFigures f = {100, 40, 300, 120, 0, 0, 8, 30, 1, 1};

    // Act / Assert
    EXPECT(portTrigClickPulseAt(&f, 139) == 1);
    EXPECT(portTrigClickPulseAt(&f, 140) == 0);
    EXPECT(portTrigClickPulseAt(&f, 419) == 2);
    EXPECT(portTrigClickPulseAt(&f, 420) == PORT_TRIG_CLICK_OVER);
}

static void test_overlap_second_takes_over(void)
{
    // Arrange: the second pulse starts inside the first.
    const PortReloadFeelFigures f = {100, 200, 150, 50, 0, 0, 8, 30, 1, 1};

    // Act / Assert
    EXPECT(portTrigClickPulseAt(&f, 149) == 1);
    EXPECT(portTrigClickPulseAt(&f, 150) == 2);
    EXPECT(portTrigClickPulseAt(&f, 200) == PORT_TRIG_CLICK_OVER);
}

static void test_pulse_length(void)
{
    // Arrange
    const PortReloadFeelFigures f = {100, 40, 300, 120, 0, 0, 8, 30, 1, 1};

    // Act / Assert
    EXPECT(portTrigClickPulseLength(&f, 1) == 40);
    EXPECT(portTrigClickPulseLength(&f, 2) == 120);
}

static void test_second_before_first_plays_both_in_time_order(void)
{
    // Arrange: pulse 2 set to start before pulse 1.
    const PortReloadFeelFigures f = {520, 80, 160, 40, 0, 0, 8, 30, 1, 1};

    // Act / Assert: the earlier plays first, each with its own length.
    EXPECT(portTrigClickPulseAt(&f, 160) == 1);
    EXPECT(portTrigClickPulseLength(&f, 1) == 40);
    EXPECT(portTrigClickPulseAt(&f, 200) == 0);
    EXPECT(portTrigClickPulseAt(&f, 520) == 2);
    EXPECT(portTrigClickPulseLength(&f, 2) == 80);
    EXPECT(portTrigClickPulseAt(&f, 600) == PORT_TRIG_CLICK_OVER);
}

static void test_thud_resent_for_what_is_left(void)
{
    // Act / Assert: a thud sent at 175 ms for 80 ms has 80 ms left at
    // 175 and 1 ms at 254.
    EXPECT(portTrigThudLeftMs(175, 255) == 80);
    EXPECT(portTrigThudLeftMs(254, 255) == 1);
}

static void test_thud_over_is_not_resent(void)
{
    // Act / Assert: none at or after its end, and none when never sent.
    EXPECT(portTrigThudLeftMs(255, 255) == 0);
    EXPECT(portTrigThudLeftMs(400, 255) == 0);
    EXPECT(portTrigThudLeftMs(400, 0) == 0);
}

static void test_thud_left_across_the_clock_wrap(void)
{
    // Act / Assert: SDL's millisecond clock wraps after 49 days.
    EXPECT(portTrigThudLeftMs(0xFFFFFFF0u, 0x00000040u) == 0x50);
}

static void test_rumble_in_effect_new_firmware(void)
{
    // Arrange: a right-trigger effect report.
    uint8_t report[PORT_TRIG_DS5_EFFECTS_SIZE] = {0};
    report[0] = 0x04;

    // Act: firmware 2.24 and later.
    portTrigDs5AddRumble(report, 0x9000, 0x3000, 0x0224);

    // Assert: as SDL 2.32's own rumble: improved emulation, haptics off,
    // full strength, the trigger's bit kept.
    EXPECT(report[0] == (0x04 | 0x02));
    EXPECT(report[38] == 0x04);
    EXPECT(report[3] == 0x90);
    EXPECT(report[2] == 0x30);
}

static void test_rumble_in_effect_old_firmware(void)
{
    // Arrange
    uint8_t report[PORT_TRIG_DS5_EFFECTS_SIZE] = {0};
    report[0] = 0x08;

    // Act: firmware before 2.24.
    portTrigDs5AddRumble(report, 0x9000, 0x3000, 0x0223);

    // Assert: the older emulation, at half strength as SDL sends it.
    EXPECT(report[0] == (0x08 | 0x01 | 0x02));
    EXPECT(report[38] == 0);
    EXPECT(report[3] == 0x48);
    EXPECT(report[2] == 0x18);
}
