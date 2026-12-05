/* Visual Dead Bodies Kept (FORK-114): the sizes the game's pools take from
 * it. Macros and plain declarations only, so the game's own headers
 * (src/game/chrai.h) and the other pool headers can include it.
 * port_dead_bodies.h has the feature and its rules.
 *
 * A static array is sized for the largest level (5000). What a stage may use
 * of it is the stage's own figure, latched when the stage's pools are sized
 * (portDeadBodiesStageBegin, from dynInitMemory), so a mission at Original
 * has exactly Rare's pools. */
#ifndef PORT_DEAD_BODIES_POOLS_H
#define PORT_DEAD_BODIES_POOLS_H

/* the largest level's bodies */
#define PORT_DEAD_BODIES_MOST 5000
/* Bodies past the count that are still fading out. A level's pools hold its
 * count plus these; past them the oldest goes at once, without a fade. */
#define PORT_DEAD_BODIES_FADING 32
#define PORT_DEAD_BODIES_MOST_SLOTS (PORT_DEAD_BODIES_MOST + PORT_DEAD_BODIES_FADING)
/* A kept body holds its own prop and, while it wears one, its hat's. */
#define PORT_DEAD_BODIES_PROPS_PER_BODY 2
#define PORT_DEAD_BODIES_MOST_PROPS (PORT_DEAD_BODIES_PROPS_PER_BODY * PORT_DEAD_BODIES_MOST_SLOTS)
/* Kept bodies drawn in one frame at most, the nearest in view first. Each
 * one drawn takes matrices and display list commands from the frame's two
 * buffers and hit entries from their pool, all sized for this many. */
#define PORT_DEAD_BODIES_DRAWN_MOST 1000

/* Rare's sizes (src/game/chrai.h) */
#define PORT_PROPS_STOCK 600
#define PORT_HAT_SLOTS_STOCK 10

/* This stage's figures; all 0 (or Rare's size) at Original. */
int portDeadBodiesStageSlots(void);   /* character, animated model and plain model slots added */
int portDeadBodiesStageProps(void);   /* the prop pool's size: Rare's 600 plus two a slot */
int portDeadBodiesHatSlots(void);     /* hats made at run time: Rare's 10 plus one a slot */

#endif
