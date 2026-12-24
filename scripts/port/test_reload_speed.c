/* Included by test_ads.c (after test_ads_accuracy.c, whose ramromFlag stands
 * in for demo playback): Reload Speed (FORK-071) scales only the reload
 * states' timers, slow speeds carry a remainder and draw the pose between
 * fields, Instant ends them at once, and demos keep the native reload. */
#include "../../port/src/port_reload_speed.c"

/* Ticks a 60 Hz reload state of `fields` fields takes at `setting`, through
 * the same carried remainder the game uses. */
static s32 reloadTicksFor(s32 setting, s32 fields)
{
    s32 timer = 0, remainder = 0, ticks = 0;

    while (timer < fields)
    {
        timer += portReloadSpeedFieldsFor(setting, FALSE, GUN_ANIM_STATE_RELOAD_LOWER, 1, &remainder);
        ticks++;
    }
    return ticks;
}

static void testReloadSpeedSlow(void)
{
    s32 remainder = 0, ticks;
    f32 pose, lastPose = -1.0f;

    /* midas.ini: -2, -3, -4 and -8 are the slow choices; -1 is the original
     * speed, -5 the nearer quarter, and anything slower an eighth. */
    assert(portReloadSpeedClamp(-1) == PORT_RELOAD_SPEED_DEFAULT);
    assert(portReloadSpeedClamp(-2) == -2 && portReloadSpeedClamp(-3) == -3 && portReloadSpeedClamp(-4) == -4);
    assert(portReloadSpeedClamp(-5) == -4 && portReloadSpeedClamp(-6) == -8);
    assert(portReloadSpeedClamp(-8) == -8 && portReloadSpeedClamp(-100) == PORT_RELOAD_SPEED_SLOWEST);
    assert(portReloadSpeedDivisor(-8) == 8 && portReloadSpeedDivisor(3) == 1 && portReloadSpeedDivisor(0) == 1);

    /* A slow state takes the divisor's times the ticks, the remainder carrying
     * across ticks and across a two-field tick. */
    assert(reloadTicksFor(1, 16) == 16);
    assert(reloadTicksFor(-2, 16) == 32);
    assert(reloadTicksFor(-3, 16) == 48);
    assert(reloadTicksFor(-4, 23) == 92);
    assert(reloadTicksFor(-8, 17) == 136);
    assert(portReloadSpeedFieldsFor(-3, FALSE, GUN_ANIM_STATE_RELOAD_RAISE, 2, &remainder) == 0 && remainder == 2);
    assert(portReloadSpeedFieldsFor(-3, FALSE, GUN_ANIM_STATE_RELOAD_RAISE, 2, &remainder) == 1 && remainder == 1);
    /* Demo playback, the original speed and other states keep none. */
    assert(portReloadSpeedFieldsFor(-3, TRUE, GUN_ANIM_STATE_RELOAD_RAISE, 2, &remainder) == 2 && remainder == 0);
    remainder = 2;
    assert(portReloadSpeedFieldsFor(-3, FALSE, GUN_ANIM_STATE_SWITCH_RAISE, 1, &remainder) == 1 && remainder == 0);
    remainder = 2;
    assert(portReloadSpeedFieldsFor(1, FALSE, GUN_ANIM_STATE_RELOAD_RAISE, 1, &remainder) == 1 && remainder == 0);

    /* The pose moves every tick instead of holding for the divisor's ticks. */
    assert(portReloadSpeedPoseFieldsFor(-4, 3, 2) == 3.5f);
    assert(portReloadSpeedPoseFieldsFor(5, 3, 0) == 3.0f);
    remainder = 0;
    for (ticks = 0, pose = 0.0f; ticks < 16; ticks++)
    {
        s32 timer = (s32) pose + portReloadSpeedFieldsFor(-8, FALSE, GUN_ANIM_STATE_RELOAD_LOWER, 1, &remainder);

        pose = portReloadSpeedPoseFieldsFor(-8, timer, remainder);
        assert(pose > lastPose);
        lastPose = pose;
    }
    assert(pose == 2.0f);
}

static void testReloadSpeedSlowHooks(s32 opt)
{
    s32 setting = 0, tick, timer = 0;

    /* The gunfire.c hooks keep each player's hands apart and start each
     * state with no remainder. */
    assert(portJoyPortSetOption("reload_speed", "-4"));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == -4);
    currentPlayer = 0;
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 1) == 0);
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 1) == 0);
    assert(portReloadSpeedPoseFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 0) == 0.5f);
    assert(portReloadSpeedPoseFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_SWAP, 0) == 0.0f);
    assert(portReloadSpeedPoseFields(GUNLEFT, GUN_ANIM_STATE_RELOAD_LOWER, 0) == 0.0f);
    currentPlayer = 1;
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 1) == 0);
    assert(portReloadSpeedPoseFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 0) == 0.25f);
    currentPlayer = 0;
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 2) == 1);
    assert(portReloadSpeedPoseFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 1) == 1.0f);
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 1) == 0);
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_SWAP, 1) == 0);
    assert(portReloadSpeedPoseFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_SWAP, 0) == 0.25f);
    /* An out-of-range player or hand still advances, without a remainder. */
    currentPlayer = 7;
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 4) == 1);
    assert(portReloadSpeedPoseFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_LOWER, 1) == 1.0f);
    currentPlayer = 0;
    /* A whole RAISE at a quarter: 23 fields in 92 ticks. */
    for (tick = 0; timer < 23; tick++)
    {
        timer += portReloadSpeedFields(GUNLEFT, GUN_ANIM_STATE_RELOAD_RAISE, 1);
    }
    assert(tick == 92);
    /* Demo playback keeps the native fields. */
    ramromFlag = 1;
    assert(portReloadSpeedFields(GUNLEFT, GUN_ANIM_STATE_RELOAD_LOWER, 1) == 1);
    ramromFlag = 0;

    /* The slow choices come first in the options list. */
    assert(portOptSetIndex(opt, 0));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_SLOWEST);
    assert(portOptSetIndex(opt, 3));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == -2);
}

static void testReloadSpeed(void)
{
    const s32 opt = portOptFind("reload_speed");
    const s32 savedRamrom = ramromFlag;
    const s32 savedPlayer = currentPlayer;
    s32 setting = -1;
    s32 remainder = 0;

    /* The setting: Original by default, on the Gameplay options, with
     * Instant as 0, the slow choices negative and any midas.ini number kept
     * to -8..10. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(portOptValueCount(opt) == 10);
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_DEFAULT);
    assert(portJoyPortSetOption("reload_speed", "5"));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == 5);
    assert(portJoyPortSetOption("reload_speed", "50"));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_MAX);
    assert(portJoyPortSetOption("reload_speed", "-1"));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_DEFAULT);
    assert(portJoyPortSetOption("reload_speed", "-20"));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_SLOWEST);
    assert(portJoyPortSetOption("reload_speed", "0"));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_INSTANT);

    /* The pure rules: only LOWER, SWAP and RAISE advance faster. START ends
     * on the tick it starts anyway; switches, the watch and firing keep
     * theirs. */
    assert(portReloadSpeedFieldsFor(1, FALSE, GUN_ANIM_STATE_RELOAD_LOWER, 2, &remainder) == 2);
    assert(portReloadSpeedFieldsFor(10, FALSE, GUN_ANIM_STATE_RELOAD_LOWER, 2, &remainder) == 20);
    assert(portReloadSpeedFieldsFor(3, FALSE, GUN_ANIM_STATE_RELOAD_SWAP, 1, &remainder) == 3);
    assert(portReloadSpeedFieldsFor(5, FALSE, GUN_ANIM_STATE_RELOAD_RAISE, 1, &remainder) == 5);
    assert(portReloadSpeedFieldsFor(10, FALSE, GUN_ANIM_STATE_RELOAD_START, 1, &remainder) == 1);
    assert(portReloadSpeedFieldsFor(10, FALSE, GUN_ANIM_STATE_SWITCH_LOWER, 1, &remainder) == 1);
    assert(portReloadSpeedFieldsFor(10, FALSE, GUN_ANIM_STATE_WATCH_RAISE, 1, &remainder) == 1);
    assert(portReloadSpeedFieldsFor(10, FALSE, GUN_ANIM_STATE_FIRE, 1, &remainder) == 1);
    assert(portReloadSpeedFieldsFor(10, TRUE, GUN_ANIM_STATE_RELOAD_LOWER, 2, &remainder) == 2);
    assert(portReloadSpeedFieldsFor(PORT_RELOAD_SPEED_INSTANT, FALSE, GUN_ANIM_STATE_RELOAD_LOWER, 2, &remainder) == 2);
    assert(portReloadInstantFor(PORT_RELOAD_SPEED_INSTANT, FALSE));
    assert(!portReloadInstantFor(PORT_RELOAD_SPEED_INSTANT, TRUE));
    assert(!portReloadInstantFor(10, FALSE));

    /* The gunfire.c hooks follow the setting and demo playback. */
    ramromFlag = 0;
    assert(portReloadInstant());
    ramromFlag = 1;
    assert(!portReloadInstant());
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_RAISE, 1) == 1);
    ramromFlag = 0;
    assert(portJoyPortOptionSet("reload_speed", 10));
    assert(!portReloadInstant());
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_RELOAD_RAISE, 1) == 10);
    assert(portReloadSpeedFields(GUNRIGHT, GUN_ANIM_STATE_SWITCH_RAISE, 1) == 1);

    testReloadSpeedSlow();
    testReloadSpeedSlowHooks(opt);

    /* Each choice is reachable from the options list. */
    assert(portOptSetIndex(opt, 9));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_INSTANT);
    assert(portOptSetIndex(opt, 4));
    assert(portJoyPortOptionGet("reload_speed", &setting) && setting == PORT_RELOAD_SPEED_DEFAULT);
    ramromFlag = savedRamrom;
    currentPlayer = savedPlayer;
}
#include "test_ammo_capacity.c" /* FORK-099 */
#include "test_ammo_pickups.c" /* FORK-135 */
#include "test_knockback.c" /* FORK-137 */
#include "test_damage_cooldown.c" /* FORK-143 */
#include "test_indestructible_props.c" /* FORK-141 */
#include "test_number_format.c" /* FORK-100 */
#include "test_ads_aim_assist.c" /* FORK-109 */
#include "test_wallhack.c" /* FORK-110 */
