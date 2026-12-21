/* Included by test_ads.c (after test_ads_accuracy.c, whose ramromFlag stands
 * in for demo playback): Ammo Capacity (FORK-099) scales every weapon ammo
 * type's cap alike, explosives included, leaves gadgets and demos alone, and
 * Unlimited lifts the caps past anything a level holds. */
#include "../../port/src/port_ammo_capacity.c"

static void testAmmoCapacity(void)
{
    const s32 opt = portOptFind("ammo_capacity");
    const s32 savedRamrom = ramromFlag;
    s32 setting = -1;

    /* The setting: Original by default, on the Gameplay options, Unlimited
     * as 0, the divisors as -2 and -4, and any midas.ini number kept to the
     * values the menu can name. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(portOptValueCount(opt) == 6);
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == PORT_AMMO_CAPACITY_DEFAULT);
    assert(portJoyPortSetOption("ammo_capacity", "5"));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == 5);
    assert(portJoyPortSetOption("ammo_capacity", "99"));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == PORT_AMMO_CAPACITY_MAX);
    assert(portJoyPortSetOption("ammo_capacity", "-1"));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == PORT_AMMO_CAPACITY_DEFAULT);
    assert(portJoyPortSetOption("ammo_capacity", "-2"));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == -2);
    assert(portJoyPortSetOption("ammo_capacity", "-3"));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == -2);
    assert(portJoyPortSetOption("ammo_capacity", "-9"));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == PORT_AMMO_CAPACITY_MIN);
    assert(portJoyPortSetOption("ammo_capacity", "0"));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == PORT_AMMO_CAPACITY_UNLIMITED);

    /* The pure rules: Original keeps gun.c's caps; a multiplier scales the
     * guns and the explosives alike; Unlimited lifts each; gadgets, mission
     * items and demo playback keep theirs. */
    assert(portAmmoCapacityMaxFor(1, FALSE, AMMO_9MM, 800) == 800);
    assert(portAmmoCapacityMaxFor(2, FALSE, AMMO_9MM, 800) == 1600);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_RIFLE, 400) == 2000);
    assert(portAmmoCapacityMaxFor(2, FALSE, AMMO_ROCKETS, 3) == 6);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_ROCKETS, 3) == 15);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_GRENADE, 12) == 60);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_REMOTEMINE, 10) == 50);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_PROXMINE, 10) == 50);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_TIMEDMINE, 10) == 50);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_KNIFE, 10) == 50);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_GRENADEROUND, 12) == 60);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_GGUN, 100) == 500);
    assert(portAmmoCapacityMaxFor(PORT_AMMO_CAPACITY_UNLIMITED, FALSE, AMMO_ROCKETS, 3) == PORT_AMMO_CAPACITY_UNLIMITED_MAX);
    assert(portAmmoCapacityMaxFor(PORT_AMMO_CAPACITY_UNLIMITED, FALSE, AMMO_9MM, 800) == PORT_AMMO_CAPACITY_UNLIMITED_MAX);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_DARTS, 10) == 10);
    assert(portAmmoCapacityMaxFor(5, FALSE, AMMO_WATCH_LASER, 1000) == 1000);
    assert(portAmmoCapacityMaxFor(PORT_AMMO_CAPACITY_UNLIMITED, FALSE, AMMO_TANK, 50) == 50);
    assert(portAmmoCapacityMaxFor(5, FALSE, 0, 0) == 0);
    assert(portAmmoCapacityMaxFor(5, TRUE, AMMO_9MM, 800) == 800);

    /* A divisor lowers every weapon ammo cap, rounding down but never
     * below one; gadgets and demos keep theirs. */
    assert(portAmmoCapacityMaxFor(-2, FALSE, AMMO_9MM, 800) == 400);
    assert(portAmmoCapacityMaxFor(-4, FALSE, AMMO_9MM, 800) == 200);
    assert(portAmmoCapacityMaxFor(-4, FALSE, AMMO_SHOTGUN, 100) == 25);
    assert(portAmmoCapacityMaxFor(-2, FALSE, AMMO_GRENADE, 12) == 6);
    assert(portAmmoCapacityMaxFor(-4, FALSE, AMMO_GRENADEROUND, 12) == 3);
    assert(portAmmoCapacityMaxFor(-4, FALSE, AMMO_REMOTEMINE, 10) == 2);
    assert(portAmmoCapacityMaxFor(-2, FALSE, AMMO_KNIFE, 10) == 5);
    assert(portAmmoCapacityMaxFor(-2, FALSE, AMMO_ROCKETS, 3) == 1);
    assert(portAmmoCapacityMaxFor(-4, FALSE, AMMO_ROCKETS, 3) == 1);
    assert(portAmmoCapacityMaxFor(-4, FALSE, AMMO_DARTS, 10) == 10);
    assert(portAmmoCapacityMaxFor(-4, FALSE, AMMO_TANK, 50) == 50);
    assert(portAmmoCapacityMaxFor(-4, FALSE, 0, 0) == 0);
    assert(portAmmoCapacityMaxFor(-4, TRUE, AMMO_9MM, 800) == 800);
    assert(portAmmoCapacityMaxFor(PORT_AMMO_CAPACITY_UNLIMITED, TRUE, AMMO_ROCKETS, 3) == 3);

    /* The gunfire.c hook follows the setting and demo playback. */
    ramromFlag = 0;
    assert(portAmmoCapacityMax(AMMO_ROCKETS, 3) == PORT_AMMO_CAPACITY_UNLIMITED_MAX);
    ramromFlag = 1;
    assert(portAmmoCapacityMax(AMMO_ROCKETS, 3) == 3);
    ramromFlag = 0;

    /* Each choice is reachable from the options list, in order. */
    assert(portOptSetIndex(opt, 0));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == -4);
    assert(portAmmoCapacityMax(AMMO_SHOTGUN, 100) == 25);
    assert(portOptSetIndex(opt, 1));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == -2);
    assert(portAmmoCapacityMax(AMMO_SHOTGUN, 100) == 50);
    assert(portOptSetIndex(opt, 3));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == 2);
    assert(portAmmoCapacityMax(AMMO_SHOTGUN, 100) == 200);
    assert(portOptSetIndex(opt, 4));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == 5);
    assert(portOptSetIndex(opt, 5));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == PORT_AMMO_CAPACITY_UNLIMITED);
    assert(portOptSetIndex(opt, 2));
    assert(portJoyPortOptionGet("ammo_capacity", &setting) && setting == PORT_AMMO_CAPACITY_DEFAULT);
    assert(portAmmoCapacityMax(AMMO_SHOTGUN, 100) == 100);
    ramromFlag = savedRamrom;
}
