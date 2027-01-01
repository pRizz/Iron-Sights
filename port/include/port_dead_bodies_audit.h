/* Visual Dead Bodies Kept (FORK-114): what an audit run can ask of it.
 *
 * GE_DEAD_BODIES_LOG=1 prints the stage's level and pool sizes when it loads
 * and a status line every 5 seconds: bodies kept, fading and drawn, free
 * character slots and props, the stage bank's free bytes, and the hits that
 * Dead Bodies Shootable has recorded on kept bodies, and the character model
 * records whose display list is no longer their file's, which must be 0.
 *
 * GE_DEAD_BODIES_KILL=N kills the living guard nearest Bond every N game
 * ticks, as an explosion would, so a soak fills a level with bodies without
 * anyone playing it. With GE_REINFORCEMENTS_FORCE=1 and a Relentless level
 * the director keeps the guards coming. GE_DEAD_BODIES_KILL_WITHIN=D kills
 * only a guard within D game units of Bond, so the bodies lie around him
 * where they are drawn, and GE_DEAD_BODIES_KILL_SEEN=1 only a guard drawn
 * that frame, so they lie in view.
 *
 * GE_DEAD_BODIES_STAINS=1 stains a guard on every part before it kills him, so
 * the blood store is full within seconds and kept bodies must give theirs up.
 *
 * GE_DEAD_BODIES_HIDE=1 keeps the bodies and draws none. Kept bodies change
 * nothing the game plays by, so two runs of one seed, with and without it,
 * differ only by the bodies' drawing: that is how its cost is measured.
 *
 * GE_DEAD_BODIES_STATE=S,L writes a quick suspend point at tick S and loads
 * it, once, at tick L, to check that the kept bodies come back with the
 * world they belong to.
 *
 * GE_DEAD_BODIES_LEVEL=N (0 to 4) is the level a stage loads at, in place of
 * the setting: a headless build reads no midas.ini and starts at Original,
 * as the comparison build does, so this is how a run of either keeps bodies.
 * Multiplayer, demos and the title screen stay at Original.
 *
 * Audits only: nothing is on unless its variable is set. */
#ifndef PORT_DEAD_BODIES_AUDIT_H
#define PORT_DEAD_BODIES_AUDIT_H

#include <ultra64.h>

s32 portDeadBodiesAuditLevel(s32 setting);
void portDeadBodiesAuditStage(s32 stageCount);
void portDeadBodiesAuditFrame(void);
s32 portDeadBodiesAuditHidden(void);
/* port_dead_bodies_game.c: the bodies kept, with those fading, those drawn
 * last frame and the hits recorded on kept bodies since the stage loaded */
s32 portDeadBodiesAuditCounts(s32 *fading, s32 *drawn, s32 *shots);

#endif
