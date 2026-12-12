/* Included by test_trigger_feel.c: each pad's effect, whether it is sent,
 * and the fire point's latch (FORK-127). */
static const int32_t kThreshold = 3276;

static PortTrigInput readyInput(int32_t item, int32_t axis)
{
    PortTrigInput in;
    memset(&in, 0, sizeof in);
    in.dualsense = 1;
    in.inPlay = 1;
    in.hasFireAxis = 1;
    in.gun.item = item;
    in.gun.canFire = 1;
    in.gun.loadout = item;
    in.axis = axis;
    in.threshold = kThreshold;
    in.apple = PORT_TRIG_APPLE_UNKNOWN;
    return in;
}

static PortTrigPad freshPad(void)
{
    PortTrigPad pad;
    portTrigPadForget(&pad);
    return pad;
}

static int32_t pistolStartAxis(void)
{
    return portTrigZoneAxis(portTrigWeaponFx(PORT_TRIG_PISTOL,
                                             &kStandardMiddle).start);
}

static int32_t pistolBreakAxis(void)
{
    const PortTrigFx pull = portTrigWeaponFx(PORT_TRIG_PISTOL, &kStandardMiddle);
    return portTrigFireAxis(&pull);
}

static void test_idle_when_not_in_play(void)
{
    // Arrange
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.inPlay = 0;

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_OFF);
    EXPECT(out.send == 1);
}

static void test_ready_sends_weapon_once(void)
{
    // Arrange
    PortTrigPad pad = freshPad();
    const PortTrigInput in = readyInput(ITEM_WPPK, 0);

    // Act
    const PortTrigOutput first = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    const PortTrigOutput second = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(first.fx.mode == PORT_TRIG_FX_WEAPON && first.send == 1);
    EXPECT(second.fx.mode == PORT_TRIG_FX_WEAPON && second.send == 0);
}

static void test_slack_when_cannot_fire(void)
{
    // Arrange
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.gun.canFire = 0;

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_OFF);
}

static void test_rattle_when_auto_firing(void)
{
    // Arrange: between two automatic shots the gun cannot fire, and the
    // trigger still rattles.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_AK47, 32767);
    in.gun.autoFiring = 1;
    in.gun.canFire = 0;
    in.gun.shotsPerSecond = 10;

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_VIBRATION);
    EXPECT(out.fx.frequency == 10);
}

static void test_rattle_off_setting_keeps_weapon(void)
{
    // Arrange
    const PortTrigSettings noRattle = {2, 0, 0};
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_AK47, 32767);
    in.gun.autoFiring = 1;
    in.gun.shotsPerSecond = 10;

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &noRattle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_WEAPON);
}

static void test_fire_at_break_not_threshold(void)
{
    // Arrange
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = (kThreshold + pistolBreakAxis()) / 2;
    const PortTrigOutput before = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolBreakAxis();
    const PortTrigOutput at = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(before.fireDown == 0);
    EXPECT(at.fireDown == 1);
}

static void test_release_below_start_rearms(void)
{
    // Arrange: fire once, ease back above the start zone, pull again.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolBreakAxis();
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = pistolStartAxis();
    const PortTrigOutput heldAtStart = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolStartAxis() - 1;
    const PortTrigOutput released = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolBreakAxis();
    const PortTrigOutput again = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(heldAtStart.fireDown == 1);
    EXPECT(released.fireDown == 0);
    EXPECT(again.fireDown == 1);
}

static void test_slack_fires_at_break_position(void)
{
    // Arrange
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.gun.canFire = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = pistolBreakAxis() - 1;
    const PortTrigOutput before = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolBreakAxis();
    const PortTrigOutput at = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(before.fireDown == 0);
    EXPECT(at.fireDown == 1);
}

static void test_free_class_uses_threshold(void)
{
    // Arrange
    PortTrigPad pad = freshPad();
    const PortTrigInput in = readyInput(ITEM_FIST, kThreshold + 1);

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_OFF);
    EXPECT(out.fireDown == 1);
}

static void test_not_dualsense_uses_threshold(void)
{
    // Arrange
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, kThreshold + 1);
    in.dualsense = 0;

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_OFF);
    EXPECT(out.fireDown == 1);
}

static void test_forget_resends(void)
{
    // Arrange: a pad that already has the Weapon effect reconnects.
    PortTrigPad pad = freshPad();
    const PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    portTrigPadForget(&pad);
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_WEAPON);
    EXPECT(out.send == 1);
}

static void test_two_slots_independent(void)
{
    // Arrange: player 1 holds a pistol, player 2 a shotgun.
    PortTrigPad one = freshPad(), two = freshPad();
    PortTrigInput inOne = readyInput(ITEM_WPPK, 0);
    const PortTrigInput inTwo = readyInput(ITEM_SHOTGUN, 0);
    portTrigPadUpdate(&one, &inOne, &kStandardMiddle);
    portTrigPadUpdate(&two, &inTwo, &kStandardMiddle);

    // Act
    inOne.axis = pistolBreakAxis();
    const PortTrigOutput firedOne = portTrigPadUpdate(&one, &inOne, &kStandardMiddle);
    const PortTrigOutput stillTwo = portTrigPadUpdate(&two, &inTwo, &kStandardMiddle);

    // Assert
    EXPECT(firedOne.fireDown == 1);
    EXPECT(stillTwo.fireDown == 0 && stillTwo.send == 0);
    EXPECT(stillTwo.fx.strength == 8 && firedOne.fx.strength == 5);
}

static void test_disable_sends_off_and_restores_threshold(void)
{
    // Arrange: the trigger rests between the threshold and the break.
    const PortTrigSettings off = {0, 0, 1};
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = kThreshold + 1;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    const PortTrigOutput first = portTrigPadUpdate(&pad, &in, &off);
    const PortTrigOutput second = portTrigPadUpdate(&pad, &in, &off);

    // Assert
    EXPECT(first.fx.mode == PORT_TRIG_FX_OFF && first.send == 1);
    EXPECT(first.fireDown == 1);
    EXPECT(second.send == 0);
}

static void test_no_phantom_shot_when_held_through_state_change(void)
{
    // Arrange: the trigger is pulled through a reload, then held past the
    // break as the gun becomes ready.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.gun.canFire = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.gun.canFire = 1;
    const PortTrigOutput ready = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.gun.item = ITEM_SHOTGUN;
    const PortTrigOutput switched = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    const PortTrigOutput pulled = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(ready.fireDown == 0);
    EXPECT(switched.fireDown == 0);
    EXPECT(pulled.fireDown == 1);
}

static void test_no_phantom_shot_when_play_resumes_held(void)
{
    // Arrange: the trigger is held through a pause.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 32767);
    in.inPlay = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.inPlay = 1;
    const PortTrigOutput resumed = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(resumed.fireDown == 0);
}

static void test_hold_survives_wait_between_shots(void)
{
    // Arrange: an automatic gun fires its first shot at the break, then
    // waits (slack) before automatic fire starts.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_AK47, 0);
    in.gun.automatic = 1;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.gun.canFire = 0;
    const PortTrigOutput waiting = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.gun.canFire = 1;
    const PortTrigOutput ready = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(waiting.fireDown == 1);
    EXPECT(ready.fireDown == 1);
}

static void test_no_fire_axis_means_off(void)
{
    // Arrange: fire is on a button, or on an axis that is not this one.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, kThreshold + 1);
    in.hasFireAxis = 0;

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_OFF);
    EXPECT(out.fireDown == 1);
}

static void test_apple_fired_status_fires(void)
{
    // Arrange: Apple reports the break before the axis reaches the table's
    // break position.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = pistolBreakAxis() - 1000;
    in.apple = PORT_TRIG_APPLE_FIRED;
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fireDown == 1);
}
