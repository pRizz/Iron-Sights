/* The pool of hit entries (ModelHitEntry, src/game/objecthandler.c).
 *
 * Every character on screen takes one entry for each drawn part of its body,
 * hat and held guns; the list is what is drawn and what a shot is tested
 * against. Rare's pool is 600. A Dam guard was measured at 19 entries (693
 * for 37 on screen), so 31 guards on screen use the pool up: the next one
 * gets no list, is not drawn, and the first shot tested against it read a
 * null pointer. Reinforcements (FORK-081) at Relentless 10x put more than 40
 * on screen at the Dam's start and stopped the game there.
 *
 * The pool grows by room for every guard the heaviest level can add, so all
 * of them can be on screen at once; 24 a guard leaves room for a second gun
 * and for the level's own guards beyond Rare's 31.
 *
 * Visual Dead Bodies Kept (FORK-114) draws up to 1000 kept bodies in a frame
 * beside them, each with a list of its own. */
#ifndef PORT_MODEL_HIT_POOL_H
#define PORT_MODEL_HIT_POOL_H

#include "port_dead_bodies_pools.h"

#define PORT_MODEL_HIT_ENTRIES_STOCK 600
#define PORT_MODEL_HIT_ENTRIES_PER_CHR 24
/* at least the guards Reinforcements' heaviest level adds
 * (portReinforcementRulesFor; test_reinforcements.c holds the two together) */
#define PORT_MODEL_HIT_EXTRA_CHRS 240
#define PORT_MODEL_HIT_ENTRIES \
    (PORT_MODEL_HIT_ENTRIES_STOCK \
        + PORT_MODEL_HIT_ENTRIES_PER_CHR * (PORT_MODEL_HIT_EXTRA_CHRS + PORT_DEAD_BODIES_DRAWN_MOST))

#endif
