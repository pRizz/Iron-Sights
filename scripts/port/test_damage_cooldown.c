/* Included by test_ads.c (after test_ads_accuracy.c, whose ramromFlag stands
 * in for demo playback): Damage Cooldown (FORK-143) scales how long a hit
 * protects the player from the next, on a timer apart from the damage flash,
 * and leaves Original and demos to the game's own timer. */
#include "../../port/src/port_damage_cooldown.c"

/* One solo player hit at every chance for TICKS ticks, as bondview2.c runs
 * it: a hit that is not blocked counts and starts the flash if none is
 * running, then both timers step. Returns the hits that counted; *flashes
 * gets the flashes started. */
static s32 cooldownSimulate(s32 ticks, s32 base, s32 *flashes)
{
    s32 showtime = -1;
    s32 hits = 0;

    *flashes = 0;
    portDamageCooldownReset(0);
    while (ticks-- > 0)
    {
        if (!portDamageCooldownBlocks(0, 1, showtime))
        {
            hits++;
            portDamageCooldownHit(0);
            if (showtime < 0) { showtime = 0; (*flashes)++; }
        }
        portDamageCooldownTick(0, base, 1);
        showtime = portDamageCooldownStepFor(showtime, base, 1); /* the game's own step */
    }
    return hits;
}

static void testDamageCooldownRules(void)
{
    s32 flashes, originalFlashes, original;

    assert(portDamageCooldownLimitFor(PORT_DAMAGE_COOLDOWN_DEFAULT, 30) == 30);
    assert(portDamageCooldownLimitFor(PORT_DAMAGE_COOLDOWN_HALF, 35) == 17);
    assert(portDamageCooldownLimitFor(3, 60) == 180);
    assert(portDamageCooldownLimitFor(PORT_DAMAGE_COOLDOWN_NONE, 60) == -1);
    assert(portDamageCooldownStepFor(-1, 30, 1) == -1);
    assert(portDamageCooldownStepFor(30, 30, 2) == 32 && portDamageCooldownStepFor(32, 30, 2) == -1);

    /* Ten seconds under constant fire at high health: a hit each 32 ticks at
     * Original, about twice and half as many at 1/2x and 2x, every tick at
     * None. The flash, and so the time a player cannot fire, never grows. */
    portDamageCooldownOptionSet("damage_cooldown", 1);
    original = cooldownSimulate(600, 30, &originalFlashes);
    assert(original == 19 && originalFlashes == 19);
    portDamageCooldownOptionSet("damage_cooldown", -2);
    assert(cooldownSimulate(600, 30, &flashes) == 36 && flashes <= originalFlashes);
    portDamageCooldownOptionSet("damage_cooldown", 2);
    assert(cooldownSimulate(600, 30, &flashes) == 10 && flashes == 10);
    portDamageCooldownOptionSet("damage_cooldown", 3);
    assert(cooldownSimulate(600, 30, &flashes) == 7 && flashes == 7);
    portDamageCooldownOptionSet("damage_cooldown", 0);
    assert(cooldownSimulate(600, 30, &flashes) == 600 && flashes <= originalFlashes);
}

static void testDamageCooldownHooks(void)
{
    s32 showtime;

    /* Original and demos: the game's timer alone, with multiplayer's first tick. */
    portDamageCooldownHit(0);
    for (ramromFlag = 0; ramromFlag <= 1; ramromFlag++)
    {
        portDamageCooldownOptionSet("damage_cooldown", ramromFlag ? 3 : 1);
        assert(!portDamageCooldownChanged());
        for (showtime = -1; showtime <= 2; showtime++)
        {
            assert(portDamageCooldownRunning(0, showtime) == (showtime >= 0));
            assert(portDamageCooldownBlocks(0, 1, showtime) == !(showtime < 0));
            assert(portDamageCooldownBlocks(0, 2, showtime) == !(showtime < 0 || showtime == 0));
        }
    }
    ramromFlag = 0;

    /* Changed: its own timer, whatever the flash does, each player's apart. */
    portDamageCooldownOptionSet("damage_cooldown", 2);
    portDamageCooldownReset(0);
    portDamageCooldownReset(1);
    assert(portDamageCooldownChanged() && !portDamageCooldownBlocks(0, 1, 5));
    portDamageCooldownHit(1);
    assert(portDamageCooldownBlocks(1, 1, -1) && !portDamageCooldownBlocks(1, 2, -1));
    assert(portDamageCooldownRunning(1, -1) && !portDamageCooldownRunning(0, 5));
    portDamageCooldownTick(1, 30, 1);
    assert(portDamageCooldownBlocks(1, 2, -1) && !portDamageCooldownBlocks(0, 2, 5));
    /* the length is the hit's: a later change of health does not move it */
    portDamageCooldownTick(1, 60, 60);
    assert(portDamageCooldownRunning(1, -1));
    portDamageCooldownTick(1, 60, 1);
    assert(!portDamageCooldownRunning(1, -1));

    /* death and a new player end it; None never protects, even mid-timer */
    portDamageCooldownHit(1);
    portDamageCooldownTick(1, -1, 1);
    assert(!portDamageCooldownRunning(1, -1));
    portDamageCooldownHit(1);
    portDamageCooldownReset(1);
    assert(!portDamageCooldownRunning(1, -1));
    portDamageCooldownHit(1);
    portDamageCooldownTick(1, 30, 1);
    portDamageCooldownOptionSet("damage_cooldown", 0);
    assert(!portDamageCooldownRunning(1, 5) && !portDamageCooldownBlocks(1, 1, 5));
    portDamageCooldownReset(0);
    portDamageCooldownReset(1);
}

/* Swop 'n' Pop: the protection goes with the body, and a seat that is none is refused. */
static void testDamageCooldownSwap(void)
{
    portDamageCooldownOptionSet("damage_cooldown", 2);
    portDamageCooldownReset(0);
    portDamageCooldownReset(1);
    portDamageCooldownHit(0);
    portDamageCooldownSwap(0, 1);
    assert(!portDamageCooldownRunning(0, 5) && portDamageCooldownRunning(1, -1));
    portDamageCooldownSwap(1, PORT_DAMAGE_COOLDOWN_PLAYERS);
    portDamageCooldownSwap(-1, 1);
    assert(portDamageCooldownRunning(1, -1));
    portDamageCooldownReset(1);
}

static void testDamageCooldown(void)
{
    static const s32 choices[] = { 0, -2, 1, 2, 3 };
    static const struct { const char *text; s32 value; } inis[] = {
        { "3", 3 }, { "99", PORT_DAMAGE_COOLDOWN_MAX }, { "-1", 1 }, { "-7", PORT_DAMAGE_COOLDOWN_HALF }, { "0", 0 },
    };
    const s32 opt = portOptFind("damage_cooldown");
    const s32 savedRamrom = ramromFlag;
    s32 setting = -9;
    s32 i;

    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY && portOptValueCount(opt) == 5);
    assert(portJoyPortOptionGet("damage_cooldown", &setting) && setting == PORT_DAMAGE_COOLDOWN_DEFAULT);
    for (i = 0; i < 5; i++)
    {
        assert(portJoyPortSetOption("damage_cooldown", inis[i].text));
        assert(portJoyPortOptionGet("damage_cooldown", &setting) && setting == inis[i].value);
    }
    for (i = 0; i < 5; i++)
    {
        assert(portOptSetIndex(opt, i));
        assert(portJoyPortOptionGet("damage_cooldown", &setting) && setting == choices[i]);
    }
    ramromFlag = 0;
    testDamageCooldownRules();
    testDamageCooldownHooks();
    testDamageCooldownSwap();
    portDamageCooldownOptionSet("damage_cooldown", PORT_DAMAGE_COOLDOWN_DEFAULT);
    ramromFlag = savedRamrom;
}
