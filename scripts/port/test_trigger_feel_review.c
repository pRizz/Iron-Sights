/* Included by test_trigger_feel.c: cases the whole-branch review found
 * (FORK-127). */

static void test_switch_held_through_slack_needs_release(void)
{
    // Arrange: an automatic's break felt and broken, then a switch to a
    // shotgun, which passes through slack while the finger stays down.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_AK47, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.gun.canFire = 0;
    in.gun.item = ITEM_SHOTGUN;
    in.gun.loadout = ITEM_SHOTGUN;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.gun.canFire = 1;
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fireDown == 0);
}

static void test_dual_hold_without_a_gun_to_fire_is_slack(void)
{
    // Arrange: both guns empty or reloading, trigger held.
    PortTrigGun gun = {ITEM_WPPK, 0, 0, 0, ITEM_WPPK, 0};

    // Act
    portTrigApplyDualHold(&gun, 1, 0);

    // Assert
    EXPECT(gun.autoFiring == 0);
}

static void test_dual_hold_rattles_while_a_gun_fires(void)
{
    // Arrange: one gun mid-shot, neither idle.
    PortTrigGun gun = {ITEM_WPPK, 0, 0, 0, ITEM_WPPK, 0};

    // Act
    portTrigApplyDualHold(&gun, 1, 1);

    // Assert
    EXPECT(gun.autoFiring == 1 && gun.shotsPerSecond > 0);
}

static void test_feature_off_writes_nothing_to_the_pad(void)
{
    // Arrange
    const PortTrigSettings off = {0, 0, 1};
    PortTrigPad pad = freshPad();
    const PortTrigInput in = readyInput(ITEM_WPPK, 0);

    // Act
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &off);

    // Assert
    EXPECT(out.fx.mode == PORT_TRIG_FX_OFF && out.send == 0);
}

static void test_apple_ready_status_holds_the_shot(void)
{
    // Arrange: Apple says the trigger is still in the resistance, though
    // the axis has reached the table's break position.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = pistolBreakAxis();
    in.apple = PORT_TRIG_APPLE_NONE;
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fireDown == 0);
}

static void test_full_pull_fires_when_apple_never_reports(void)
{
    // Arrange: a status that never reaches Fired must not lock the gun.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = 32767;
    in.apple = PORT_TRIG_APPLE_NONE;
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fireDown == 1);
}

static void test_hold_past_zone_edge_waits_for_the_click(void)
{
    // Arrange: over Bluetooth a pistol's resistance held R2 at 23386 with
    // its break at zone 6 (21844) before the click came (2026-12-11).
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = 23386;
    const PortTrigOutput out = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(out.fireDown == 0);
}

static void test_pistol_needs_a_new_pull_through_the_click(void)
{
    // Arrange: a pistol's shot taken at the break; the owner then let R2
    // up only part way (above the start zone) and squeezed again, with no
    // resistance to feel (2026-12-11).
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.gun.canFire = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = pistolStartAxis() + 2000;
    const PortTrigOutput eased = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.gun.canFire = 1;
    const PortTrigOutput ready = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    const PortTrigOutput squeezed = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    const PortTrigOutput pulled = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(eased.fireDown == 0);
    EXPECT(ready.fireDown == 0);
    EXPECT(squeezed.fireDown == 0);
    EXPECT(pulled.fireDown == 1);
}

static void test_stale_apple_fired_does_not_fire_again(void)
{
    // Arrange: on Apple TV a pistol's shot is taken as Apple reports the
    // break; the owner lets R2 up halfway, below the start zone, but not
    // far enough for the pad to reset its break, so Apple still reports
    // Fired (2026-12-11).
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    in.apple = PORT_TRIG_APPLE_NONE;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolBreakAxis();
    in.apple = PORT_TRIG_APPLE_FIRED;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.gun.canFire = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolStartAxis() - 1000;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.gun.canFire = 1;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = pistolBreakAxis();
    const PortTrigOutput squeezed = portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 0;
    in.apple = PORT_TRIG_APPLE_NONE;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = pistolBreakAxis();
    in.apple = PORT_TRIG_APPLE_FIRED;
    const PortTrigOutput pulled = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(squeezed.fireDown == 0);
    EXPECT(pulled.fireDown == 1);
}

static void test_stuck_apple_fired_rearms_at_full_release(void)
{
    // Arrange: a status that stays Fired must not lock the gun.
    PortTrigPad pad = freshPad();
    PortTrigInput in = readyInput(ITEM_WPPK, 0);
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    in.apple = PORT_TRIG_APPLE_FIRED;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Act
    in.axis = 0;
    portTrigPadUpdate(&pad, &in, &kStandardMiddle);
    in.axis = 32767;
    const PortTrigOutput pulled = portTrigPadUpdate(&pad, &in, &kStandardMiddle);

    // Assert
    EXPECT(pulled.fireDown == 1);
}
