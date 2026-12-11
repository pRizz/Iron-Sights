/* Reinforcements (FORK-081): the run-time pools the added guards' gear comes
 * from. Macros and plain declarations only, so the game's own headers
 * (src/game/chrai.h) can include it; port_reinforcements.h has the feature.
 *
 * A guard the level places carries guns and a hat from the setup file. A
 * clone or a director guard is given its guns by chrGiveWeapon and its hat by
 * hatCreateForChr, which take records from Rare's run-time pools: 30 guns and
 * 10 hats, sized for Rare's few clones. A record a living guard holds is never
 * reused, so once the pool was held, every later spawn came without a gun or
 * hat (at 10x from about the thirtieth director guard). Each slot a level
 * adds therefore brings its own share of every pool its gear takes from: two
 * gun records, a hat record, and props for itself, two guns and a hat (plain
 * models for the guns and hat are in port_reinforcements.h).
 *
 * A static array is sized for the heaviest level (Relentless 10x); a stage
 * uses only its own share, latched with the level in
 * portReinforcementsBeginStage, so a mission at Original has exactly Rare's
 * pools. */
#ifndef PORT_REINFORCEMENTS_POOLS_H
#define PORT_REINFORCEMENTS_POOLS_H

/* Slots the heaviest level adds: 24 at Relentless, times 10 at 10x
 * (port_reinforcements.h asserts it against its own figures). */
#define PORT_REINFORCEMENTS_MOST_CHRS 240
/* What one added guard may take: a gun in each hand and a hat. */
#define PORT_REINFORCEMENTS_GUNS_PER_CHR 2
#define PORT_REINFORCEMENTS_HATS_PER_CHR 1
/* its own prop, its two guns' and its hat's */
#define PORT_REINFORCEMENTS_PROPS_PER_CHR (1 + PORT_REINFORCEMENTS_GUNS_PER_CHR + PORT_REINFORCEMENTS_HATS_PER_CHR)

/* Rare's run-time gun records (src/game/chrai.h) */
#define PORT_WEAPON_SLOTS_STOCK 30

#define PORT_REINFORCEMENTS_MOST_GUNS (PORT_REINFORCEMENTS_GUNS_PER_CHR * PORT_REINFORCEMENTS_MOST_CHRS)
#define PORT_REINFORCEMENTS_MOST_HATS (PORT_REINFORCEMENTS_HATS_PER_CHR * PORT_REINFORCEMENTS_MOST_CHRS)
#define PORT_REINFORCEMENTS_MOST_PROPS (PORT_REINFORCEMENTS_PROPS_PER_CHR * PORT_REINFORCEMENTS_MOST_CHRS)

/* This stage's figures (port_reinforcements_game.c); Rare's or 0 at Original. */
int portReinforcementsWeaponSlots(void);   /* gun records searched: Rare's 30 plus two a slot */
int portReinforcementsHatSlots(void);      /* hat records added: one a slot */
int portReinforcementsStageProps(void);    /* props added to the free list: four a slot */

#endif
