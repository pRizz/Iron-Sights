/**
 * port_bench_weapon.c - GE_BENCH_WEAPON=<item>: player 1 holds one gun.
 *
 * A benchmark aid (scripts/port/benchmarks.md). The routes start with the
 * stage's own weapon, which is a pistol on most stages, so a cost that only a
 * long gun shows (Hip-Fire Arms, FORK-075) needs another gun in hand for the
 * whole run. <item> is an ITEM_IDS number (9 the ZMG, 14 the RC-P90).
 *
 * GE_CHEATS=dualzmg could not do this: it equips once, about 5 s in, and a
 * stage with a start sequence (Dam) then hands Bond its own weapon. Here the
 * gun is asked for again whenever player 1's right hand is not holding it,
 * or about to, so it survives the stage's own equip. The left hand is
 * emptied, and the ammo topped up at each request.
 *
 * Runs from lvlRender's fork tick block (src/game/lv.c), where player 1's
 * context is live. Off, it costs one cached test a frame.
 */
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>
#include "game/bondinv.h"
#include "game/bondview.h"
#include "game/gun.h"
#include "game/player.h"

void portBenchWeaponTick(void)
{
    static int item = -1;
    struct hand *right;

    if (item < 0)
    {
        const char *value = getenv("GE_BENCH_WEAPON");
        item = (value != NULL && *value != '\0') ? atoi(value) : 0;
    }
    if (item <= ITEM_UNARMED || g_CurrentPlayer == NULL || get_cur_playernum() != 0)
    {
        return;
    }
    right = &g_CurrentPlayer->hands[GUNRIGHT];
    if (right->weapon_next_weapon == item)
    {
        return; /* held, or on its way into the hand */
    }
    bondinvAddInvItem(item);
    set_max_ammo_for_cur_player();
    currentPlayerEquipWeaponWrapper(GUNLEFT, ITEM_UNARMED);
    currentPlayerEquipWeaponWrapper(GUNRIGHT, item);
    printf("ge: bench: weapon %d requested (right hand held %d)\n", item,
           (int) getCurrentPlayerWeaponId(GUNRIGHT));
}
