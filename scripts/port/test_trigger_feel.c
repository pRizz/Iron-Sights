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

#include "test_trigger_feel_pad.c"
#include "test_trigger_feel_notes.c"
#include "test_trigger_feel_review.c"
#include "test_trigger_feel_reload.c"
#include "test_trigger_feel_owner.c"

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
    test_note_gun_reaches_slot();
    test_fire_on_a_reports_no_mask();
    test_second_pad_style_maps_to_its_slot();
    test_twin_stick_fires_with_left_trigger_on_own_pad();
    test_two_one_fires_with_own_z();
    test_switch_held_through_slack_needs_release();
    test_dual_hold_without_a_gun_to_fire_is_slack();
    test_dual_hold_rattles_while_a_gun_fires();
    test_feature_off_writes_nothing_to_the_pad();
    test_apple_ready_status_holds_the_shot();
    test_full_pull_fires_when_apple_never_reports();
    test_hold_past_zone_edge_waits_for_the_click();
    test_pistol_needs_a_new_pull_through_the_click();
    test_stale_apple_fired_does_not_fire_again();
    test_stuck_apple_fired_rearms_at_full_release();
    test_tick_fx_is_a_sharp_whole_pull_vibration();
    test_tick_off_when_feature_off();
    test_tick_replaces_slack_then_returns();
    test_tick_needs_play();
    test_click_taken_once_per_player();
    test_notes_reset_clears_clicks();
    test_click_expires_when_no_pad_takes_it();
    test_click_survives_its_own_gun_tick();
    test_pull_during_tick_needs_a_new_pull();
    test_ready_during_tick_needs_a_new_pull();
    test_no_thud_out_of_play();
    test_no_thud_without_click_feel_or_free_motors();
    test_click_pulses_twice_with_a_clear_gap();
    test_click_pulses_end_after_the_second();
    test_shipped_figures();
    test_unequal_lengths();
    test_overlap_second_takes_over();
    test_pulse_length();
    test_second_before_first_plays_both_in_time_order();
    test_thud_resent_for_what_is_left();
    test_thud_over_is_not_resent();
    test_thud_left_across_the_clock_wrap();
    test_rumble_in_effect_new_firmware();
    test_rumble_in_effect_old_firmware();
    test_each_pairing_has_one_owner();
    test_leaving_play_or_focus_frees_either();
    test_hand_over_in_play_never_strands_an_effect();
    test_a_settled_pad_is_not_written_again();
    test_both_off_writes_nothing();
    test_thud_follows_rumble_strength();
    if (sFailures != 0)
    {
        printf("test_trigger_feel: %d failure(s)\n", sFailures);
        return 1;
    }
    return 0;
}
