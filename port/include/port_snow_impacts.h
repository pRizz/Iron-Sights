/* Visual Snow Impacts (FORK-144): a bullet that lands in snow kicks up a
 * small puff and leaves a smaller hole.
 *
 * Rare has a snow surface class (HIT_SNOW, bondconstants.h), but the ROM
 * gives it to one texture (1157). The snow of Surface 1 and 2 (textures 1263,
 * 1264, 1265 and 1267: the banks, the plain, the rutted track and the path)
 * is classed as stone, so a shot there leaves stone's hole and throws stone's
 * burst: a flash, dark tumbling chips and smoke that rises. With the setting
 * on, a hit on any of those textures is a snow hit: its hole is drawn at half
 * size, and in place of the burst it throws a puff of soft clouds that leave
 * the surface, slow, drift back down and fade, and a few small clumps that
 * arc and drop. The puff takes the shade of the snow it came from, and the
 * level's fog by its distance as a prop does, so a far puff darkens with the
 * ground around it.
 *
 * A snow hit throws no spark either. Drawing only: the sound and what the
 * bullet does are Rare's. The puff has its own random generator. Leaving out Rare's burst leaves out
 * its draws from the game RNG, so demo playback, whose recorded input expects
 * them, keeps Rare's impacts whatever the setting. Only Bond's shots mark
 * the level, as before. Paintball's splats keep their size.
 *
 * The puffs are not part of a suspend point: a loaded one starts with none. */
#ifndef PORT_SNOW_IMPACTS_H
#define PORT_SNOW_IMPACTS_H

#include <ultra64.h>
#include <bondtypes.h>

#define PORT_SNOW_IMPACTS_DEFAULT 1

/* Hits alive at once; a new hit takes the oldest slot. Two RC-P90s land about
 * 34 shots a second and a puff has faded within two and a half seconds, so
 * the puffs given up are the faintest. */
#define PORT_SNOW_PUFFS 24
/* Pieces of one hit: the first half are clouds, the rest clumps. */
#define PORT_SNOW_BITS 8
#define PORT_SNOW_CLOUDS (PORT_SNOW_BITS / 2)
/* Fields (60 a second) stepped in one tick at most, as Rare's effects do. */
#define PORT_SNOW_MAX_FIELDS 15
/* A snow hole's size against Rare's hole. */
#define PORT_SNOW_HOLE_SCALE 0.5f
/* A surface this upright or flatter is ground the pieces come to rest on. */
#define PORT_SNOW_FLOOR_NORMAL_Y 0.5f
#define PORT_SNOW_NO_FLOOR (-1.0e9f)

typedef struct PortSnowBit {
    coord3d pos;
    coord3d vel;    /* world units a field */
    f32 size;       /* half the quad's diagonal */
    f32 grow;       /* added to size each field; decays */
    f32 rot;
    f32 spin;
    s16 age;        /* fields lived */
    s16 life;       /* fields it lives; 0 = unused */
    u8 alpha;       /* at its most opaque */
    u8 clump;       /* a small clump, not a cloud */
} PortSnowBit;

typedef struct PortSnowPuff {
    coord3d origin;
    f32 floorY;     /* pieces rest here; PORT_SNOW_NO_FLOOR on a wall */
    u8 r, g, b;
    u8 live;
    PortSnowBit bits[PORT_SNOW_BITS];
} PortSnowPuff;

/* What a piece looks like part of the way to its next field. */
typedef struct PortSnowBitView {
    coord3d pos;
    f32 size;
    f32 rot;
    u8 alpha;
} PortSnowBitView;

/* Setting (port_snow_impacts.c). */
s32 portSnowImpactsOptionGet(const char *key, s32 *value);
s32 portSnowImpactsOptionSet(const char *key, s32 value);
s32 portSnowImpactsEnabled(void);

/* The puffs (port_snow_impacts.c); no engine state. */
/* Whether a texture is snow: one Rare classed as snow, or one of the snow
 * textures Rare classed as stone. */
s32 portSnowTexture(s32 texturenum, s32 classedSnow);
/* The puff's colour from the snow's vertex shade. */
void portSnowTint(s32 r, s32 g, s32 b, u8 out[3]);
/* A puff `amount` (0 to 1) of the way into fog of colour `fog` (each 0 to 1):
 * its tint goes that far to the fog's colour, and the share of its colour
 * taken from the tint, `whiten` of 255, goes that far to all of it, so that a
 * puff deep in fog is the fog's colour as the ground beside it is. Returns
 * the share. */
s32 portSnowFog(const u8 tint[3], const f32 fog[3], f32 amount, s32 whiten, u8 out[3]);
/* Starts a puff at pos on a surface with unit normal. */
void portSnowPuffStart(PortSnowPuff *puff, const coord3d *pos, const coord3d *normal, const u8 tint[3], u32 *rng);
/* One field; FALSE once every piece is spent. */
s32 portSnowPuffStep(PortSnowPuff *puff);
/* A piece `phase` (0 to 1) of the way to its next field; FALSE if spent. */
s32 portSnowBitView(const PortSnowPuff *puff, const PortSnowBit *bit, f32 phase, PortSnowBitView *out);
/* The pool: start a puff, advance all by `fields`, forget all. */
void portSnowImpactsAdd(const coord3d *pos, const coord3d *normal, const u8 tint[3]);
void portSnowImpactsAdvance(s32 fields);
void portSnowImpactsReset(void);
s32 portSnowImpactsLive(void);
const PortSnowPuff *portSnowImpactsPuff(s32 slot);

/* Game hooks (port_snow_impacts_game.c). */
/* chrprop.c: the hole of Bond's bullet on a triangle with this texture was
 * just created; a snow hit's is made smaller. */
void portSnowImpactHole(s32 texturenum);
/* chrprop.c, where Rare's dust burst is made: TRUE when the hit is a snow hit
 * and threw its puff at pos, so the dust is left out. */
s32 portSnowImpactPuff(const HitThing *hit, const coord3d *pos);
/* chrprop.c, where the bullet's spark is made: TRUE when the hit is a snow
 * hit, which throws no spark. */
s32 portSnowImpactNoSpark(s32 texturenum);
/* lv.c: once a tick, beside Rare's debris. */
void portSnowImpactsTick(void);
/* lv.c: each view, after Rare's debris. */
Gfx *portSnowImpactsDraw(Gfx *gdl);

#endif
