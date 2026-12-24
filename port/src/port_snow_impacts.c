/* Visual Snow Impacts (FORK-144): the setting and the puffs' motion. The
 * rules are in port_snow_impacts.h; the game hooks and the drawing are in
 * port_snow_impacts_game.c. Nothing here reads engine state or the game RNG. */
#include <string.h>
#include "port_snow_impacts.h"

extern f32 sqrtf(f32);

/* Motion, in world units and fields (about a centimetre and a 60th of a
 * second). A cloud leaves at up to 2.2 units a field and loses 8% of its
 * speed each field, so it travels about 25 units and hangs; gravity then
 * settles it at about 8 units a second. A clump keeps its speed and falls
 * like Rare's debris, half as heavy, landing within about 30 units. */
#define CLOUD_SPEED_MIN 1.6f
#define CLOUD_SPEED_RANGE 2.6f
#define CLOUD_SPREAD 0.5f
#define CLOUD_DRAG 0.92f
#define CLOUD_GRAVITY 0.03f
#define CLOUD_SIZE_MIN 9.0f
#define CLOUD_SIZE_RANGE 5.0f
#define CLOUD_GROW 0.55f
#define CLOUD_GROW_DECAY 0.97f
#define CLOUD_LIFE_MIN 100
#define CLOUD_LIFE_RANGE 50
#define CLOUD_ALPHA_MIN 150
#define CLOUD_ALPHA_RANGE 60
#define CLOUD_SPIN 0.03f
/* a cloud appears over this many fields and fades over the last 70% */
#define CLOUD_APPEAR 3.0f
#define CLOUD_FADE_FROM 0.3f

#define CLUMP_SPEED_MIN 1.8f
#define CLUMP_SPEED_RANGE 2.0f
#define CLUMP_SPREAD 0.6f
#define CLUMP_DRAG 0.985f
#define CLUMP_GRAVITY 0.14f
#define CLUMP_SIZE_MIN 1.5f
#define CLUMP_SIZE_RANGE 2.0f
#define CLUMP_LIFE_MIN 60
#define CLUMP_LIFE_RANGE 30
#define CLUMP_ALPHA_MIN 200
#define CLUMP_ALPHA_RANGE 55
#define CLUMP_FADE_FROM 0.7f
/* a clump that has landed fades over this many fields */
#define CLUMP_REST_FIELDS 10

/* Kicked-up snow is a little brighter than the snow it left. */
#define TINT_GROUND 0.8f
#define TINT_WHITE (255.0f * (1.0f - TINT_GROUND))
/* A shade this dark or darker is not lit snow (an unlit or odd vertex). */
#define TINT_FLOOR 48

#define TAU 6.2831853f
#define PUFF_SEED 0x51F15EEDu

/* The snow Rare classed as stone (hitTexture 1), found by a scan of what a
 * ray from above meets across Surface 1 and 2 and by darkening each texture
 * in turn: 1264 the plain (three quarters of the ground), 1263 the banks,
 * 1265 the rutted track, 1267 the path. */
static const s16 snowTextures[] = { 1263, 1264, 1265, 1267 };

static s32 snowImpacts = PORT_SNOW_IMPACTS_DEFAULT;
static PortSnowPuff puffs[PORT_SNOW_PUFFS];
static s32 nextPuff;
static s32 livePuffs;
static u32 puffRng = PUFF_SEED;

s32 portSnowImpactsOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "snow_impacts") != 0) return FALSE;
    *value = snowImpacts;
    return TRUE;
}

s32 portSnowImpactsOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "snow_impacts") != 0) return FALSE;
    snowImpacts = value != 0;
    return TRUE;
}

s32 portSnowImpactsEnabled(void)
{
    return snowImpacts;
}

s32 portSnowTexture(s32 texturenum, s32 classedSnow)
{
    u32 i;

    if (classedSnow) return TRUE;
    for (i = 0; i < sizeof(snowTextures) / sizeof(snowTextures[0]); i++)
    {
        if (snowTextures[i] == texturenum) return TRUE;
    }
    return FALSE;
}

/* xorshift32 in [0, 1). */
static f32 snowRandom(u32 *rng)
{
    u32 x = *rng ? *rng : PUFF_SEED;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *rng = x;
    return (f32) (x >> 8) * (1.0f / 16777216.0f);
}

static u8 tintChannel(s32 ground)
{
    const s32 lit = ground < TINT_FLOOR ? TINT_FLOOR : ground;
    const f32 value = (f32) lit * TINT_GROUND + TINT_WHITE;

    return value > 255.0f ? 255 : (u8) value;
}

void portSnowTint(s32 r, s32 g, s32 b, u8 out[3])
{
    out[0] = tintChannel(r);
    out[1] = tintChannel(g);
    out[2] = tintChannel(b);
}

s32 portSnowFog(const u8 tint[3], const f32 fog[3], f32 amount, s32 whiten, u8 out[3])
{
    s32 i;

    if (amount <= 0.0f)
    {
        out[0] = tint[0];
        out[1] = tint[1];
        out[2] = tint[2];
        return whiten;
    }
    if (amount > 1.0f) amount = 1.0f;
    for (i = 0; i < 3; i++)
    {
        const f32 value = (f32) tint[i] + (fog[i] * 255.0f - (f32) tint[i]) * amount;

        out[i] = value < 0.0f ? 0 : value > 255.0f ? 255 : (u8) (value + 0.5f);
    }
    return whiten + (s32) ((f32) (255 - whiten) * amount + 0.5f);
}

/* Two unit vectors that lie in the surface whose unit normal is n. */
static void surfaceAxes(const coord3d *n, coord3d *a, coord3d *b)
{
    /* cross n with the world axis it is least along */
    const s32 upright = n->y > 0.9f || n->y < -0.9f;
    const f32 kx = upright ? 1.0f : 0.0f;
    const f32 ky = upright ? 0.0f : 1.0f;
    f32 len;

    a->x = -n->z * ky;
    a->y = n->z * kx;
    a->z = n->x * ky - n->y * kx;
    len = sqrtf(a->x * a->x + a->y * a->y + a->z * a->z);
    a->x /= len;
    a->y /= len;
    a->z /= len;
    b->x = n->y * a->z - n->z * a->y;
    b->y = n->z * a->x - n->x * a->z;
    b->z = n->x * a->y - n->y * a->x;
}

static void bitStart(PortSnowBit *bit, s32 clump, const coord3d *pos, const coord3d *n, const coord3d *a,
                     const coord3d *b, u32 *rng)
{
    const f32 speed = clump ? CLUMP_SPEED_MIN + snowRandom(rng) * CLUMP_SPEED_RANGE
                            : CLOUD_SPEED_MIN + snowRandom(rng) * CLOUD_SPEED_RANGE;
    const f32 spread = clump ? CLUMP_SPREAD : CLOUD_SPREAD;
    const f32 u = (snowRandom(rng) * 2.0f - 1.0f) * spread;
    const f32 v = (snowRandom(rng) * 2.0f - 1.0f) * spread;

    bit->pos = *pos;
    bit->vel.x = n->x * speed + a->x * u + b->x * v;
    bit->vel.y = n->y * speed + a->y * u + b->y * v;
    bit->vel.z = n->z * speed + a->z * u + b->z * v;
    bit->rot = snowRandom(rng) * TAU;
    bit->age = 0;
    bit->clump = (u8) clump;
    if (clump)
    {
        bit->size = CLUMP_SIZE_MIN + snowRandom(rng) * CLUMP_SIZE_RANGE;
        bit->grow = 0.0f;
        bit->spin = 0.0f;
        bit->life = (s16) (CLUMP_LIFE_MIN + (s32) (snowRandom(rng) * CLUMP_LIFE_RANGE));
        bit->alpha = (u8) (CLUMP_ALPHA_MIN + (s32) (snowRandom(rng) * CLUMP_ALPHA_RANGE));
        return;
    }
    bit->size = CLOUD_SIZE_MIN + snowRandom(rng) * CLOUD_SIZE_RANGE;
    bit->grow = CLOUD_GROW;
    bit->spin = (snowRandom(rng) - 0.5f) * CLOUD_SPIN;
    bit->life = (s16) (CLOUD_LIFE_MIN + (s32) (snowRandom(rng) * CLOUD_LIFE_RANGE));
    bit->alpha = (u8) (CLOUD_ALPHA_MIN + (s32) (snowRandom(rng) * CLOUD_ALPHA_RANGE));
}

void portSnowPuffStart(PortSnowPuff *puff, const coord3d *pos, const coord3d *normal, const u8 tint[3], u32 *rng)
{
    coord3d a, b;
    s32 i;

    surfaceAxes(normal, &a, &b);
    puff->origin = *pos;
    puff->floorY = normal->y > PORT_SNOW_FLOOR_NORMAL_Y ? pos->y : PORT_SNOW_NO_FLOOR;
    puff->r = tint[0];
    puff->g = tint[1];
    puff->b = tint[2];
    puff->live = TRUE;
    for (i = 0; i < PORT_SNOW_BITS; i++)
    {
        bitStart(&puff->bits[i], i >= PORT_SNOW_CLOUDS, pos, normal, &a, &b, rng);
    }
}

/* One field of one piece; FALSE once it is spent. */
static s32 bitStep(PortSnowBit *bit, f32 floorY)
{
    const f32 drag = bit->clump ? CLUMP_DRAG : CLOUD_DRAG;

    if (bit->life == 0) return FALSE;
    bit->vel.y -= bit->clump ? CLUMP_GRAVITY : CLOUD_GRAVITY;
    bit->vel.x *= drag;
    bit->vel.y *= drag;
    bit->vel.z *= drag;
    bit->pos.x += bit->vel.x;
    bit->pos.y += bit->vel.y;
    bit->pos.z += bit->vel.z;
    if (bit->pos.y < floorY)
    {   /* landed: it stays where it fell */
        bit->pos.y = floorY;
        bit->vel.x = bit->vel.y = bit->vel.z = 0.0f;
        if (bit->clump && bit->age < bit->life - CLUMP_REST_FIELDS) bit->age = bit->life - CLUMP_REST_FIELDS;
    }
    bit->size += bit->grow;
    bit->grow *= CLOUD_GROW_DECAY;
    bit->rot += bit->spin;
    bit->age++;
    if (bit->age >= bit->life) bit->life = 0;
    return bit->life != 0;
}

s32 portSnowPuffStep(PortSnowPuff *puff)
{
    s32 live = FALSE;
    s32 i;

    for (i = 0; i < PORT_SNOW_BITS; i++)
    {
        if (bitStep(&puff->bits[i], puff->floorY)) live = TRUE;
    }
    puff->live = (u8) live;
    return live;
}

s32 portSnowBitView(const PortSnowPuff *puff, const PortSnowBit *bit, f32 phase, PortSnowBitView *out)
{
    const f32 age = (f32) bit->age + phase;
    const f32 fadeFrom = (f32) bit->life * (bit->clump ? CLUMP_FADE_FROM : CLOUD_FADE_FROM);
    f32 alpha = (f32) bit->alpha;

    if (bit->life == 0) return FALSE;
    out->pos.x = bit->pos.x + bit->vel.x * phase;
    out->pos.y = bit->pos.y + bit->vel.y * phase;
    out->pos.z = bit->pos.z + bit->vel.z * phase;
    if (out->pos.y < puff->floorY) out->pos.y = puff->floorY;
    out->size = bit->size + bit->grow * phase;
    out->rot = bit->rot + bit->spin * phase;
    if (!bit->clump && age < CLOUD_APPEAR) alpha *= age / CLOUD_APPEAR;
    if (age > fadeFrom) alpha *= ((f32) bit->life - age) / ((f32) bit->life - fadeFrom);
    if (alpha < 1.0f) return FALSE;
    out->alpha = (u8) alpha;
    return TRUE;
}

void portSnowImpactsAdd(const coord3d *pos, const coord3d *normal, const u8 tint[3])
{
    PortSnowPuff *puff = &puffs[nextPuff];

    if (!puff->live) livePuffs++;
    portSnowPuffStart(puff, pos, normal, tint, &puffRng);
    nextPuff = (nextPuff + 1) % PORT_SNOW_PUFFS;
}

void portSnowImpactsAdvance(s32 fields)
{
    s32 i, f;

    if (livePuffs == 0 || fields <= 0) return;
    if (fields > PORT_SNOW_MAX_FIELDS) fields = PORT_SNOW_MAX_FIELDS;
    for (i = 0; i < PORT_SNOW_PUFFS; i++)
    {
        PortSnowPuff *puff = &puffs[i];

        for (f = 0; f < fields && puff->live; f++)
        {
            if (!portSnowPuffStep(puff)) livePuffs--;
        }
    }
}

void portSnowImpactsReset(void)
{
    memset(puffs, 0, sizeof(puffs));
    nextPuff = 0;
    livePuffs = 0;
    puffRng = PUFF_SEED; /* each stage draws the same puffs for the same shots */
}

s32 portSnowImpactsLive(void)
{
    return livePuffs;
}

const PortSnowPuff *portSnowImpactsPuff(s32 slot)
{
    return &puffs[slot];
}
