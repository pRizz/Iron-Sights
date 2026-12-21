/* Included by test_ads.c (after test_ads_accuracy.c, whose ramromFlag stands
 * in for demo playback): Knockback (FORK-137) scales how far a hit pushes the
 * player, keeps the push's duration, leaves demos alone and lets a leftover
 * push fade under None. */
#include "../../port/src/port_knockback.c"

/* bondview2.c's push and fade, along one axis: the push a hit adds, then
 * 0.06666667 x decay a tick off it until it is gone. Returns the ticks it
 * lasts; *distance gets the ground it covers. */
static s32 knockbackSimulate(f32 scale, f32 decay, f32 *distance)
{
    f32 speed = 2.0f * scale;
    s32 ticks = 0;

    *distance = 0.0f;
    while (speed > 0.0f && ticks < 1000)
    {
        *distance += speed;
        speed -= 0.06666667f * decay; /* speed / norm is 1 along one axis */
        ticks++;
    }
    return ticks;
}

static s32 knockbackNear(f32 a, f32 b)
{
    const f32 d = a > b ? a - b : b - a;

    return d <= 0.02f * (b > 0.0f ? b : 1.0f);
}

/* Whether two durations match within the tick a float remainder can add. */
static s32 knockbackTicksNear(s32 a, s32 b)
{
    return a - b <= 1 && b - a <= 1;
}

static void testKnockbackRules(void)
{
    f32 original;
    f32 distance;
    s32 ticks;

    /* Scales: Original and demos keep 1, None 0, 1/2x a half. */
    assert(portKnockbackScaleFor(PORT_KNOCKBACK_DEFAULT, FALSE) == 1.0f);
    assert(portKnockbackScaleFor(PORT_KNOCKBACK_NONE, FALSE) == 0.0f);
    assert(portKnockbackScaleFor(PORT_KNOCKBACK_HALF, FALSE) == 0.5f);
    assert(portKnockbackScaleFor(5, FALSE) == 5.0f);
    assert(portKnockbackScaleFor(5, TRUE) == 1.0f);
    assert(portKnockbackScaleFor(PORT_KNOCKBACK_NONE, TRUE) == 1.0f);
    assert(portKnockbackDecayFor(3, FALSE) == 3.0f);
    assert(portKnockbackDecayFor(PORT_KNOCKBACK_HALF, FALSE) == 0.5f);
    assert(portKnockbackDecayFor(PORT_KNOCKBACK_NONE, FALSE) == 1.0f);
    assert(portKnockbackDecayFor(5, TRUE) == 1.0f);

    /* Each strength lasts as long as the original push and goes that many
     * times as far; scaling the push alone would go k squared as far. */
    ticks = knockbackSimulate(1.0f, 1.0f, &original);
    assert(knockbackTicksNear(ticks, 30));
    assert(knockbackTicksNear(knockbackSimulate(2.0f, 2.0f, &distance), ticks) && knockbackNear(distance, 2.0f * original));
    assert(knockbackTicksNear(knockbackSimulate(3.0f, 3.0f, &distance), ticks) && knockbackNear(distance, 3.0f * original));
    assert(knockbackTicksNear(knockbackSimulate(5.0f, 5.0f, &distance), ticks) && knockbackNear(distance, 5.0f * original));
    assert(knockbackTicksNear(knockbackSimulate(0.5f, 0.5f, &distance), ticks) && knockbackNear(distance, 0.5f * original));
    assert(knockbackTicksNear(knockbackSimulate(2.0f, 1.0f, &distance), 60) && knockbackNear(distance, 4.0f * original));
    /* Under None a push left from before fades in the original time. */
    assert(knockbackTicksNear(knockbackSimulate(1.0f, portKnockbackDecayFor(PORT_KNOCKBACK_NONE, FALSE), &distance), ticks));
}

static void testKnockback(void)
{
    const s32 opt = portOptFind("knockback");
    const s32 savedRamrom = ramromFlag;
    s32 setting = -9;

    /* The setting: Original by default, on the Gameplay options, None as 0,
     * 1/2x as -2, and any midas.ini number kept to the values the menu names. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(portOptValueCount(opt) == 6);
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_DEFAULT);
    assert(portJoyPortSetOption("knockback", "3"));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == 3);
    assert(portJoyPortSetOption("knockback", "99"));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_MAX);
    assert(portJoyPortSetOption("knockback", "-1"));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_DEFAULT);
    assert(portJoyPortSetOption("knockback", "-7"));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_HALF);
    assert(portJoyPortSetOption("knockback", "0"));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_NONE);

    testKnockbackRules();

    /* The bondview2.c hooks follow the setting and demo playback. */
    ramromFlag = 0;
    assert(portKnockbackScale() == 0.0f && portKnockbackDecay() == 1.0f);
    ramromFlag = 1;
    assert(portKnockbackScale() == 1.0f && portKnockbackDecay() == 1.0f);
    ramromFlag = 0;

    /* Each choice is reachable from the options list, in order. */
    assert(portOptSetIndex(opt, 0));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_NONE);
    assert(portOptSetIndex(opt, 1));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_HALF);
    assert(portKnockbackScale() == 0.5f && portKnockbackDecay() == 0.5f);
    assert(portOptSetIndex(opt, 3));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == 2);
    assert(portOptSetIndex(opt, 4));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == 3);
    assert(portOptSetIndex(opt, 5));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == 5);
    assert(portKnockbackScale() == 5.0f && portKnockbackDecay() == 5.0f);
    assert(portOptSetIndex(opt, 2));
    assert(portJoyPortOptionGet("knockback", &setting) && setting == PORT_KNOCKBACK_DEFAULT);
    assert(portKnockbackScale() == 1.0f && portKnockbackDecay() == 1.0f);
    ramromFlag = savedRamrom;
}
