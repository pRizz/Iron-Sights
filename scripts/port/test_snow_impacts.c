/* Included by test_tracers.c (in test_ads.c): Visual Snow Impacts (FORK-144).
 * Its setting, the puff's colour, how a puff leaves the surface, hangs,
 * drifts down, rests on the ground and fades, and the pool's limits. No
 * randomGetNext is linked into this test, so a draw from the game RNG would
 * fail to build. The game hooks and the drawing
 * (port_snow_impacts_game.c) need the engine and are checked in game. */
#include "../../port/src/port_snow_impacts.c"

static const coord3d snowUp = { { { 0.0f, 1.0f, 0.0f } } };
static const coord3d snowWall = { { { 1.0f, 0.0f, 0.0f } } };
static const coord3d snowAt = { { { 100.0f, 50.0f, -200.0f } } };
static const u8 snowWhite[3] = { 255, 255, 255 };

static void testSnowImpactsSetting(void)
{
    const s32 option = portOptFind("snow_impacts");
    s32 value = -1;

    /* On by default: a toggle on the Gameplay options. */
    assert(option >= 0 && portOptCategoryOf(option) == PORTOPT_CAT_GAMEPLAY && portOptIsToggle(option));
    assert(portJoyPortOptionGet("snow_impacts", &value) && value == PORT_SNOW_IMPACTS_DEFAULT && value == 1);
    assert(portSnowImpactsEnabled());
    assert(portJoyPortSetOption("snow_impacts", "0") && !portSnowImpactsEnabled());
    assert(portJoyPortOptionSet("snow_impacts", 7) && portJoyPortOptionGet("snow_impacts", &value) && value == 1);
    assert(!portSnowImpactsOptionGet("explosive_rounds", &value));
    assert(portJoyPortOptionSet("snow_impacts", PORT_SNOW_IMPACTS_DEFAULT) && portSnowImpactsEnabled());
}

static void testSnowTextures(void)
{
    /* Surface's snow, which Rare classed as stone, and whatever Rare classed
     * as snow; nothing else. */
    assert(portSnowTexture(1263, FALSE) && portSnowTexture(1264, FALSE) && portSnowTexture(1265, FALSE));
    assert(portSnowTexture(1267, FALSE) && !portSnowTexture(1266, FALSE) && !portSnowTexture(0, FALSE));
    assert(!portSnowTexture(1202, FALSE) && !portSnowTexture(-1, FALSE));
    assert(portSnowTexture(1157, TRUE) && portSnowTexture(5, TRUE));
}

static void testSnowTint(void)
{
    u8 day[3], night[3], unlit[3], floor[3];

    /* The puff follows the snow's shade, a little brighter than it. */
    portSnowTint(255, 255, 255, day);
    portSnowTint(60, 70, 110, night);
    assert(day[0] == 255 && day[1] == 255 && day[2] == 255);
    assert(night[0] > 60 && night[0] < 130 && night[2] > 110 && night[2] < 160);
    assert(night[2] > night[1] && night[1] > night[0]);
    /* A black vertex is not lit snow: the puff keeps a floor. */
    portSnowTint(0, 0, 0, unlit);
    portSnowTint(TINT_FLOOR, TINT_FLOOR, TINT_FLOOR, floor);
    assert(unlit[0] == floor[0] && unlit[0] > 60);
}

static void testSnowFog(void)
{
    const u8 tint[3] = { 240, 240, 250 };
    const f32 night[3] = { 16.0f / 255.0f, 24.0f / 255.0f, 48.0f / 255.0f };
    u8 close[3], half[3], deep[3], past[3];

    /* Outside the fog a puff keeps its tint and its share of it. */
    assert(portSnowFog(tint, night, 0.0f, 190, close) == 190 && close[0] == 240 && close[2] == 250);
    assert(portSnowFog(tint, night, -3.0f, 190, close) == 190 && close[1] == 240);
    /* Part of the way in, part of the way to the fog's colour. */
    assert(portSnowFog(tint, night, 0.5f, 190, half) > 190 && half[0] == 128 && half[1] == 132 && half[2] == 149);
    /* Deep in it the puff is the fog's colour alone, and no brighter beyond. */
    assert(portSnowFog(tint, night, 1.0f, 190, deep) == 255 && deep[0] == 16 && deep[1] == 24 && deep[2] == 48);
    assert(portSnowFog(tint, night, 7.0f, 190, past) == 255 && past[0] == 16 && past[2] == 48);
}

static f32 snowDot(const coord3d *a, const coord3d *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static void testSnowPuffStart(void)
{
    PortSnowPuff floor, wall;
    u32 rng = 1;
    s32 i;

    portSnowPuffStart(&floor, &snowAt, &snowUp, snowWhite, &rng);
    portSnowPuffStart(&wall, &snowAt, &snowWall, snowWhite, &rng);
    /* Ground holds what falls on it; a wall has no ground. */
    assert(floor.live && floor.floorY == snowAt.y && wall.floorY == PORT_SNOW_NO_FLOOR);
    for (i = 0; i < PORT_SNOW_BITS; i++)
    {
        const PortSnowBit *a = &floor.bits[i];
        const PortSnowBit *b = &wall.bits[i];

        /* The first half are clouds; every piece leaves the surface. */
        assert(a->clump == (i >= PORT_SNOW_CLOUDS) && a->life > 0 && a->age == 0);
        assert(snowDot(&a->vel, &snowUp) > 0.0f && snowDot(&b->vel, &snowWall) > 0.0f);
        assert(a->pos.x == snowAt.x && a->pos.y == snowAt.y && a->pos.z == snowAt.z);
        /* Clumps are small and opaque; clouds are larger, softer and grow. */
        assert(a->clump ? a->size < 4.0f && a->alpha >= CLUMP_ALPHA_MIN && a->grow == 0.0f
                        : a->size >= CLOUD_SIZE_MIN && a->alpha >= CLOUD_ALPHA_MIN
                              && a->alpha <= CLOUD_ALPHA_MIN + CLOUD_ALPHA_RANGE && a->grow > 0.0f);
    }
}

static void testSnowPuffMotion(void)
{
    PortSnowPuff puff;
    PortSnowBitView view;
    const PortSnowBit *cloud = &puff.bits[0];
    u32 rng = 7;
    f32 peak = 0.0f, startSize, last;
    s32 fields = 0, peakField = 0, fell = FALSE, rested = FALSE;
    s32 firstAlpha, midAlpha = 0, i;

    portSnowPuffStart(&puff, &snowAt, &snowUp, snowWhite, &rng);
    startSize = cloud->size;
    /* A cloud starts unseen and appears over its first fields. */
    assert(!portSnowBitView(&puff, cloud, 0.0f, &view));
    assert(portSnowBitView(&puff, cloud, 0.5f, &view));
    firstAlpha = view.alpha;
    assert(view.pos.y > snowAt.y && view.size > startSize);

    last = snowAt.y;
    while (portSnowPuffStep(&puff))
    {
        fields++;
        assert(fields <= CLOUD_LIFE_MIN + CLOUD_LIFE_RANGE);
        if (cloud->life != 0)
        {
            /* never under the ground it came from */
            assert(cloud->pos.y >= puff.floorY);
            if (cloud->pos.y > peak) { peak = cloud->pos.y; peakField = fields; }
            if (cloud->pos.y < last) fell = TRUE;
            last = cloud->pos.y;
            if (fields == 20 && portSnowBitView(&puff, cloud, 0.0f, &view)) midAlpha = view.alpha;
        }
        for (i = PORT_SNOW_CLOUDS; i < PORT_SNOW_BITS; i++)
        {
            const PortSnowBit *clump = &puff.bits[i];

            if (clump->life != 0 && clump->pos.y == puff.floorY && clump->vel.y == 0.0f) rested = TRUE;
        }
    }
    /* The cloud bursts up in its first two thirds of a second, hangs within
     * about 30 units of the hit, then drifts back down; it lives over a second. */
    assert(peak > snowAt.y + 4.0f && peak < snowAt.y + 70.0f && peakField < 45 && fell);
    assert(fields >= CLOUD_LIFE_MIN - 1);
    assert(midAlpha > firstAlpha && midAlpha >= CLOUD_ALPHA_MIN - 1);
    /* A clump arcs and comes to rest on the ground before it fades. */
    assert(rested);
    assert(!puff.live && !portSnowBitView(&puff, cloud, 0.0f, &view));
}

static void testSnowFade(void)
{
    PortSnowPuff puff;
    PortSnowBitView view;
    PortSnowBit *cloud = &puff.bits[0];
    u32 rng = 3;
    s32 previous = 256, age;

    portSnowPuffStart(&puff, &snowAt, &snowUp, snowWhite, &rng);
    /* From 35% of its life a cloud only fades, to nothing at its end. */
    for (age = (s32) (cloud->life * CLOUD_FADE_FROM) + 1; age < cloud->life; age++)
    {
        cloud->age = (s16) age;
        if (!portSnowBitView(&puff, cloud, 0.0f, &view)) view.alpha = 0;
        assert(view.alpha <= previous);
        previous = view.alpha;
    }
    assert(previous < 8);
}

static void testSnowPool(void)
{
    PortSnowBit first;
    const PortSnowBit *again;
    s32 i;

    portSnowImpactsReset();
    assert(portSnowImpactsLive() == 0);
    portSnowImpactsAdd(&snowAt, &snowUp, snowWhite);
    first = portSnowImpactsPuff(0)->bits[0];
    /* A paused tick moves nothing. */
    portSnowImpactsAdvance(0);
    assert(portSnowImpactsLive() == 1 && portSnowImpactsPuff(0)->bits[0].age == 0);
    /* A new hit takes the oldest slot once the pool is full. */
    for (i = 0; i < PORT_SNOW_PUFFS + 3; i++) portSnowImpactsAdd(&snowAt, &snowWall, snowWhite);
    assert(portSnowImpactsLive() == PORT_SNOW_PUFFS);
    /* A long frame steps PORT_SNOW_MAX_FIELDS at most; all are spent in time. */
    portSnowImpactsAdvance(1000);
    assert(portSnowImpactsPuff(0)->bits[0].age == PORT_SNOW_MAX_FIELDS);
    for (i = 0; i < 20 && portSnowImpactsLive() > 0; i++) portSnowImpactsAdvance(PORT_SNOW_MAX_FIELDS);
    assert(portSnowImpactsLive() == 0);
    /* A new stage draws the same puff for the same shot. */
    portSnowImpactsReset();
    portSnowImpactsAdd(&snowAt, &snowUp, snowWhite);
    again = &portSnowImpactsPuff(0)->bits[0];
    assert(again->vel.x == first.vel.x && again->vel.y == first.vel.y && again->vel.z == first.vel.z);
    assert(again->life == first.life && again->size == first.size && again->alpha == first.alpha);
    portSnowImpactsReset();
}

static void testSnowImpacts(void)
{
    testSnowImpactsSetting();
    testSnowTextures();
    testSnowTint();
    testSnowFog();
    testSnowPuffStart();
    testSnowPuffMotion();
    testSnowFade();
    testSnowPool();
}
