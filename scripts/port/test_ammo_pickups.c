/* Included by test_ads.c (after test_ads_accuracy.c, whose ramromFlag stands
 * in for demo playback, and test_ads.c's currentPlayer behind
 * get_cur_playernum): Ammo Pickups (FORK-135) scales each weapon ammo pickup,
 * explosives included, carries the share below one round under a divisor per
 * player and type, and leaves gadgets and demos alone. */
#include "../../port/src/port_ammo_pickups.c"

static void testAmmoPickupsRules(void)
{
    s32 carry = 0;

    /* Original, a multiplier and None. */
    assert(portAmmoPickupsScaleFor(1, FALSE, AMMO_9MM, 10, &carry) == 10);
    assert(portAmmoPickupsScaleFor(2, FALSE, AMMO_9MM, 10, &carry) == 20);
    assert(portAmmoPickupsScaleFor(5, FALSE, AMMO_SHOTGUN, 5, &carry) == 25);
    assert(portAmmoPickupsScaleFor(5, FALSE, AMMO_ROCKETS, 1, &carry) == 5);
    assert(portAmmoPickupsScaleFor(5, FALSE, AMMO_GGUN, 3, &carry) == 15);
    assert(portAmmoPickupsScaleFor(PORT_AMMO_PICKUPS_NONE, FALSE, AMMO_RIFLE, 10, &carry) == 0);
    assert(portAmmoPickupsScaleFor(PORT_AMMO_PICKUPS_NONE, FALSE, AMMO_GRENADE, 1, &carry) == 0);
    assert(carry == 0);

    /* A divisor carries the remainder: two 5-shell pickups at 1/2x give 2,
     * then 3; single grenades at 1/2x give one every second pickup; 1/4x of
     * 10 rounds gives 2, 3, 2, 3. */
    assert(portAmmoPickupsScaleFor(-2, FALSE, AMMO_SHOTGUN, 5, &carry) == 2 && carry == 1);
    assert(portAmmoPickupsScaleFor(-2, FALSE, AMMO_SHOTGUN, 5, &carry) == 3 && carry == 0);
    assert(portAmmoPickupsScaleFor(-2, FALSE, AMMO_GRENADE, 1, &carry) == 0 && carry == 1);
    assert(portAmmoPickupsScaleFor(-2, FALSE, AMMO_GRENADE, 1, &carry) == 1 && carry == 0);
    assert(portAmmoPickupsScaleFor(-4, FALSE, AMMO_9MM, 10, &carry) == 2 && carry == 2);
    assert(portAmmoPickupsScaleFor(-4, FALSE, AMMO_9MM, 10, &carry) == 3 && carry == 0);
    assert(portAmmoPickupsScaleFor(-4, FALSE, AMMO_9MM, 10, &carry) == 2 && carry == 2);
    assert(portAmmoPickupsScaleFor(-4, FALSE, AMMO_9MM, 10, &carry) == 3 && carry == 0);
    assert(portAmmoPickupsScaleFor(-3, FALSE, AMMO_MAGNUM, 5, &carry) == 1 && carry == 2);
    carry = 0;

    /* Gadgets and mission items, an empty pickup and demo playback keep the
     * original amount and leave the carry alone. */
    assert(portAmmoPickupsScaleFor(PORT_AMMO_PICKUPS_NONE, FALSE, AMMO_DARTS, 4, &carry) == 4);
    assert(portAmmoPickupsScaleFor(5, FALSE, AMMO_WATCH_LASER, 1, &carry) == 1);
    assert(portAmmoPickupsScaleFor(-2, FALSE, AMMO_TANK, 5, &carry) == 5);
    assert(portAmmoPickupsScaleFor(-2, FALSE, 0, 3, &carry) == 3);
    assert(portAmmoPickupsScaleFor(5, FALSE, AMMO_9MM, 0, &carry) == 0);
    assert(portAmmoPickupsScaleFor(PORT_AMMO_PICKUPS_NONE, TRUE, AMMO_9MM, 10, &carry) == 10);
    assert(portAmmoPickupsScaleFor(-2, TRUE, AMMO_SHOTGUN, 5, &carry) == 5);
    assert(carry == 0);
}

static void testAmmoPickups(void)
{
    const s32 opt = portOptFind("ammo_pickups");
    const s32 savedRamrom = ramromFlag;
    const s32 savedPlayer = currentPlayer;
    s32 setting = -9;

    /* The setting: Original by default, on the Gameplay options, None as 0,
     * and any midas.ini number kept to the values the menu can name. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(portOptValueCount(opt) == 6);
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == PORT_AMMO_PICKUPS_DEFAULT);
    assert(portJoyPortSetOption("ammo_pickups", "5"));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == 5);
    assert(portJoyPortSetOption("ammo_pickups", "99"));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == PORT_AMMO_PICKUPS_MAX);
    assert(portJoyPortSetOption("ammo_pickups", "-9"));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == PORT_AMMO_PICKUPS_MIN);
    assert(portJoyPortSetOption("ammo_pickups", "-1"));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == PORT_AMMO_PICKUPS_DEFAULT);
    assert(portJoyPortSetOption("ammo_pickups", "-3"));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == -2);
    assert(portJoyPortSetOption("ammo_pickups", "0"));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == PORT_AMMO_PICKUPS_NONE);

    testAmmoPickupsRules();

    /* The propobj.c hook: each player has a carry per ammo type, the setting
     * changing clears them, and demo playback is untouched. */
    ramromFlag = 0;
    assert(portAmmoPickupsScale(AMMO_9MM, 10) == 0);
    assert(portJoyPortSetOption("ammo_pickups", "-2"));
    currentPlayer = 0;
    assert(portAmmoPickupsScale(AMMO_GRENADE, 1) == 0);
    assert(portAmmoPickupsScale(AMMO_ROCKETS, 1) == 0);
    currentPlayer = 1;
    assert(portAmmoPickupsScale(AMMO_GRENADE, 1) == 0);
    currentPlayer = 0;
    assert(portAmmoPickupsScale(AMMO_GRENADE, 1) == 1);
    assert(portAmmoPickupsScale(AMMO_ROCKETS, 1) == 1);
    currentPlayer = 1;
    assert(portAmmoPickupsScale(AMMO_GRENADE, 1) == 1);
    assert(portAmmoPickupsScale(AMMO_SHOTGUN, 5) == 2);
    assert(portJoyPortSetOption("ammo_pickups", "-4"));
    assert(portJoyPortSetOption("ammo_pickups", "-2"));
    assert(portAmmoPickupsScale(AMMO_SHOTGUN, 5) == 2);
    ramromFlag = 1;
    assert(portAmmoPickupsScale(AMMO_SHOTGUN, 5) == 5);
    ramromFlag = 0;
    assert(portAmmoPickupsScale(AMMO_SHOTGUN, 5) == 3);
    assert(portAmmoPickupsScale(AMMO_DARTS, 4) == 4);

    /* Swop 'n' Pop: what is owed goes with the body. */
    assert(portAmmoPickupsOptionSet("ammo_pickups", PORT_AMMO_PICKUPS_DEFAULT));
    assert(portAmmoPickupsOptionSet("ammo_pickups", -2));
    currentPlayer = 0;
    assert(portAmmoPickupsScale(AMMO_GRENADE, 1) == 0);
    portAmmoPickupsSwap(0, 1);
    assert(portAmmoPickupsScale(AMMO_GRENADE, 1) == 0);
    currentPlayer = 1;
    assert(portAmmoPickupsScale(AMMO_GRENADE, 1) == 1);
    portAmmoPickupsSwap(1, PORT_AMMO_PICKUPS_PLAYERS);

    /* Each choice is reachable from the options list, in order. */
    assert(portOptSetIndex(opt, 0));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == PORT_AMMO_PICKUPS_NONE);
    assert(portOptSetIndex(opt, 1));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == -4);
    assert(portOptSetIndex(opt, 2));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == -2);
    assert(portOptSetIndex(opt, 4));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == 2);
    assert(portAmmoPickupsScale(AMMO_RIFLE, 10) == 20);
    assert(portOptSetIndex(opt, 5));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == 5);
    assert(portOptSetIndex(opt, 3));
    assert(portJoyPortOptionGet("ammo_pickups", &setting) && setting == PORT_AMMO_PICKUPS_DEFAULT);
    assert(portAmmoPickupsScale(AMMO_RIFLE, 10) == 10);
    ramromFlag = savedRamrom;
    currentPlayer = savedPlayer;
}
