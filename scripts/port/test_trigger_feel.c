/* DualSense adaptive triggers (FORK-127): weapon classes, the settings'
 * effect on each class's pull, and the bytes the controller is sent.
 * ROM-free; run by test_trigger_feel.sh. The module is included whole so
 * its static helpers are in reach. */
#include <stdio.h>
#include <string.h>

#include "../../port/src/port_trigger_feel.c"

static int sFailures;

#define EXPECT(cond)                                                         \
    do                                                                       \
    {                                                                        \
        if (!(cond))                                                         \
        {                                                                    \
            printf("FAIL %s:%d: %s\n", __func__, __LINE__, #cond);           \
            sFailures++;                                                     \
        }                                                                    \
    } while (0)

static const PortTrigSettings kStandardMiddle = {2, 0, 1};

static void expectFx(const char *what, PortTrigFx got, PortTrigFxMode mode,
                     int start, int end, int strength)
{
    const int same = got.mode == mode &&
        (mode == PORT_TRIG_FX_OFF || (got.start == start && got.end == end &&
                                      got.strength == strength));
    if (same) return;
    printf("FAIL %s: got mode %d {%d,%d,%d}, want mode %d {%d,%d,%d}\n", what,
           (int) got.mode, got.start, got.end, got.strength, (int) mode,
           start, end, strength);
    sFailures++;
}

static void expectBytes(const char *what, const uint8_t got[11],
                        const uint8_t want[11])
{
    if (memcmp(got, want, 11) == 0) return;
    printf("FAIL %s: got", what);
    for (int i = 0; i < 11; i++) printf(" %02x", got[i]);
    printf(", want");
    for (int i = 0; i < 11; i++) printf(" %02x", want[i]);
    printf("\n");
    sFailures++;
}

static void test_classes(void)
{
    // Arrange
    static const int32_t pistols[] = {ITEM_WPPK, ITEM_WPPKSIL, ITEM_TT33,
        ITEM_RUGER, ITEM_GOLDENGUN, ITEM_SILVERWPPK, ITEM_GOLDWPPK,
        ITEM_FLAREPISTOL, ITEM_TASER, ITEM_PITONGUN};
    static const int32_t rifles[] = {ITEM_SKORPION, ITEM_AK47, ITEM_UZI,
        ITEM_MP5K, ITEM_MP5KSIL, ITEM_SPECTRE, ITEM_M16, ITEM_FNP90,
        ITEM_SNIPERRIFLE, ITEM_LASER, ITEM_WATCHLASER};
    static const int32_t shotguns[] = {ITEM_SHOTGUN, ITEM_AUTOSHOT};
    static const int32_t launchers[] = {ITEM_GRENADELAUNCH,
        ITEM_ROCKETLAUNCH, ITEM_TANKSHELLS};
    static const int32_t free_[] = {ITEM_UNARMED, ITEM_FIST, ITEM_KNIFE,
        ITEM_THROWKNIFE, ITEM_GRENADE, 9999, ITEM_NOTHING};

    // Act / Assert
    for (size_t i = 0; i < sizeof pistols / sizeof *pistols; i++)
        EXPECT(portTrigClassForItem(pistols[i]) == PORT_TRIG_PISTOL);
    for (size_t i = 0; i < sizeof rifles / sizeof *rifles; i++)
        EXPECT(portTrigClassForItem(rifles[i]) == PORT_TRIG_RIFLE);
    for (size_t i = 0; i < sizeof shotguns / sizeof *shotguns; i++)
        EXPECT(portTrigClassForItem(shotguns[i]) == PORT_TRIG_SHOTGUN);
    for (size_t i = 0; i < sizeof launchers / sizeof *launchers; i++)
        EXPECT(portTrigClassForItem(launchers[i]) == PORT_TRIG_LAUNCHER);
    for (size_t i = 0; i < sizeof free_ / sizeof *free_; i++)
        EXPECT(portTrigClassForItem(free_[i]) == PORT_TRIG_FREE);
}

static void test_weapon_fx_standard_middle(void)
{
    // Arrange
    const PortTrigSettings *s = &kStandardMiddle;

    // Act / Assert
    expectFx("pistol", portTrigWeaponFx(PORT_TRIG_PISTOL, s),
             PORT_TRIG_FX_WEAPON, 4, 6, 5);
    expectFx("rifle", portTrigWeaponFx(PORT_TRIG_RIFLE, s),
             PORT_TRIG_FX_WEAPON, 4, 6, 6);
    expectFx("shotgun", portTrigWeaponFx(PORT_TRIG_SHOTGUN, s),
             PORT_TRIG_FX_WEAPON, 3, 6, 8);
    expectFx("launcher", portTrigWeaponFx(PORT_TRIG_LAUNCHER, s),
             PORT_TRIG_FX_WEAPON, 3, 7, 8);
    expectFx("free", portTrigWeaponFx(PORT_TRIG_FREE, s), PORT_TRIG_FX_OFF,
             0, 0, 0);
}

static void test_level_scales_strength(void)
{
    // Arrange
    const PortTrigSettings light = {1, 0, 1}, heavy = {3, 0, 1},
                           off = {0, 0, 1};

    // Act
    const PortTrigFx pistolLight = portTrigWeaponFx(PORT_TRIG_PISTOL, &light);
    const PortTrigFx pistolHeavy = portTrigWeaponFx(PORT_TRIG_PISTOL, &heavy);
    const PortTrigFx rifleLight = portTrigWeaponFx(PORT_TRIG_RIFLE, &light);
    const PortTrigFx shotgunHeavy = portTrigWeaponFx(PORT_TRIG_SHOTGUN, &heavy);

    // Assert
    EXPECT(pistolLight.strength == 3);
    EXPECT(pistolHeavy.strength == 8);
    EXPECT(rifleLight.strength == 3);
    EXPECT(shotgunHeavy.strength == 8);
    for (int c = PORT_TRIG_FREE; c <= PORT_TRIG_LAUNCHER; c++)
        EXPECT(portTrigWeaponFx((PortTrigClass) c, &off).mode ==
               PORT_TRIG_FX_OFF);
}

static void test_break_shift(void)
{
    // Arrange
    const PortTrigSettings early = {2, -1, 1}, late = {2, 1, 1};

    // Act
    const PortTrigFx pistolEarly = portTrigWeaponFx(PORT_TRIG_PISTOL, &early);
    const PortTrigFx pistolLate = portTrigWeaponFx(PORT_TRIG_PISTOL, &late);

    // Assert
    EXPECT(pistolEarly.start == 3 && pistolEarly.end == 5);
    EXPECT(pistolLate.start == 5 && pistolLate.end == 7);
    for (int c = PORT_TRIG_PISTOL; c <= PORT_TRIG_LAUNCHER; c++)
    {
        for (int shift = -1; shift <= 1; shift++)
        {
            const PortTrigSettings s = {2, shift, 1};
            const PortTrigFx fx = portTrigWeaponFx((PortTrigClass) c, &s);
            EXPECT(fx.start >= 2 && fx.start < fx.end && fx.end <= 8);
        }
    }
}

static void test_rattle_fx(void)
{
    // Arrange
    const PortTrigSettings noRattle = {2, 0, 0};
    const PortTrigFx weapon = portTrigWeaponFx(PORT_TRIG_RIFLE,
                                               &kStandardMiddle);

    // Act
    const PortTrigFx rattle = portTrigRattleFx(PORT_TRIG_RIFLE,
                                               &kStandardMiddle, 10);
    const PortTrigFx slow = portTrigRattleFx(PORT_TRIG_RIFLE,
                                             &kStandardMiddle, 0);
    const PortTrigFx fast = portTrigRattleFx(PORT_TRIG_RIFLE,
                                             &kStandardMiddle, 300);
    const PortTrigFx off = portTrigRattleFx(PORT_TRIG_RIFLE, &noRattle, 10);

    // Assert
    EXPECT(rattle.mode == PORT_TRIG_FX_VIBRATION);
    EXPECT(rattle.start == weapon.end);
    EXPECT(rattle.strength == 4);
    EXPECT(rattle.frequency == 10);
    EXPECT(slow.frequency == 1);
    EXPECT(fast.frequency == 40);
    EXPECT(portTrigFxEqual(&off, &weapon));
}

static void test_encode_off(void)
{
    // Arrange
    const PortTrigFx fx = {PORT_TRIG_FX_OFF, 0, 0, 0, 0};
    const uint8_t want[11] = {0x05};
    uint8_t got[11];
    memset(got, 0xAA, sizeof got);

    // Act
    portTrigEncodeDs5(&fx, got);

    // Assert
    expectBytes("off", got, want);
}

static void test_encode_weapon(void)
{
    // Arrange
    const PortTrigFx fx = {PORT_TRIG_FX_WEAPON, 4, 6, 5, 0};
    const uint8_t want[11] = {0x25, 0x50, 0x00, 0x04};
    uint8_t got[11];
    memset(got, 0xAA, sizeof got);

    // Act
    portTrigEncodeDs5(&fx, got);

    // Assert
    expectBytes("weapon", got, want);
}

static void test_encode_vibration(void)
{
    // Arrange: zones 6..9 at amplitude 4 (stored as 3) in 3 bits a zone.
    const PortTrigFx fx = {PORT_TRIG_FX_VIBRATION, 6, 9, 4, 10};
    const uint32_t amp = (3u << 18) | (3u << 21) | (3u << 24) | (3u << 27);
    const uint8_t want[11] = {0x26, 0xC0, 0x03, (uint8_t) amp,
        (uint8_t) (amp >> 8), (uint8_t) (amp >> 16), (uint8_t) (amp >> 24),
        0, 0, 10, 0};
    uint8_t got[11];
    memset(got, 0xAA, sizeof got);

    // Act
    portTrigEncodeDs5(&fx, got);

    // Assert
    expectBytes("vibration", got, want);
}

static void test_zone_axis_monotonic(void)
{
    // Act / Assert
    EXPECT(portTrigZoneAxis(0) == 0);
    EXPECT(portTrigZoneAxis(9) == 32767);
    for (int z = 1; z <= 9; z++)
        EXPECT(portTrigZoneAxis(z) > portTrigZoneAxis(z - 1));
}

/* ---- Task 2: the per-pad state machine and fire point ---- */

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
    return portTrigZoneAxis(portTrigWeaponFx(PORT_TRIG_PISTOL,
                                             &kStandardMiddle).end);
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

int main(void)
{
    test_classes();
    test_weapon_fx_standard_middle();
    test_level_scales_strength();
    test_break_shift();
    test_rattle_fx();
    test_encode_off();
    test_encode_weapon();
    test_encode_vibration();
    test_zone_axis_monotonic();
    test_idle_when_not_in_play();
    test_ready_sends_weapon_once();
    test_slack_when_cannot_fire();
    test_rattle_when_auto_firing();
    test_rattle_off_setting_keeps_weapon();
    test_fire_at_break_not_threshold();
    test_release_below_start_rearms();
    test_slack_fires_at_break_position();
    test_free_class_uses_threshold();
    test_not_dualsense_uses_threshold();
    test_forget_resends();
    test_two_slots_independent();
    test_disable_sends_off_and_restores_threshold();
    test_no_phantom_shot_when_held_through_state_change();
    test_no_phantom_shot_when_play_resumes_held();
    test_hold_survives_wait_between_shots();
    test_no_fire_axis_means_off();
    test_apple_fired_status_fires();
    if (sFailures != 0)
    {
        printf("test_trigger_feel: %d failure(s)\n", sFailures);
        return 1;
    }
    return 0;
}
