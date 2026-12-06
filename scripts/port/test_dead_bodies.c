/* Included by test_ads.c (through test_tracers.c): Visual Dead Bodies Kept
 * (FORK-114). The two settings and their stored numbers, the stage latch, the
 * pool figures each level adds, the ring of kept bodies and the choice of the
 * nearest. The game hooks (port_dead_bodies_game.c) need the engine and are
 * checked in game with GE_DEAD_BODIES_LOG. */
#include "../../port/src/port_dead_bodies.c"
#include "port_model_hit_pool.h"
#include "port_reinforcements.h"

static void testDeadBodiesSettings(void)
{
    const s32 kept = portOptFind("dead_bodies_kept");
    const s32 shootable = portOptFind("dead_bodies_shootable");
    s32 value = -1;

    /* A desktop build someone plays starts at 100. One that draws nothing,
     * the comparison build and the browser build start at Original. */
    assert(PORT_DEAD_BODIES_PLAYED_DEFAULT == 1 && portDeadBodiesCount(PORT_DEAD_BODIES_PLAYED_DEFAULT) == 100);
    assert(PORT_DEAD_BODIES_DEFAULT_FOR(1, 0, 0) == PORT_DEAD_BODIES_PLAYED_DEFAULT);
    assert(PORT_DEAD_BODIES_DEFAULT_FOR(0, 0, 0) == PORT_DEAD_BODIES_ORIGINAL);
    assert(PORT_DEAD_BODIES_DEFAULT_FOR(1, 1, 0) == PORT_DEAD_BODIES_ORIGINAL);
    assert(PORT_DEAD_BODIES_DEFAULT_FOR(0, 1, 0) == PORT_DEAD_BODIES_ORIGINAL);
    assert(PORT_DEAD_BODIES_DEFAULT_FOR(1, 0, 1) == PORT_DEAD_BODIES_ORIGINAL);
    assert(PORT_DEAD_BODIES_DEFAULT_FOR(1, 1, 1) == PORT_DEAD_BODIES_ORIGINAL);
    assert(PORT_DEAD_BODIES_DEFAULT == PORT_DEAD_BODIES_DEFAULT_FOR(PORT_DEAD_BODIES_BUILD_DRAWS,
        PORT_DEAD_BODIES_BUILD_COMPARES, PORT_DEAD_BODIES_BUILD_BROWSER));

    /* This build's default and Shootable on by default, both Gameplay rows. */
    assert(kept >= 0 && portOptCategoryOf(kept) == PORTOPT_CAT_GAMEPLAY);
    assert(shootable >= 0 && portOptCategoryOf(shootable) == PORTOPT_CAT_GAMEPLAY);
    assert(portJoyPortOptionGet("dead_bodies_kept", &value) && value == PORT_DEAD_BODIES_DEFAULT);
    assert(portJoyPortOptionGet("dead_bodies_shootable", &value) && value == PORT_DEAD_BODIES_SHOOTABLE_DEFAULT && value == 1);
    assert(strcmp(portOptValueText(shootable), "ON\n") == 0);

    /* The row steps through the five levels by name and wraps. */
    assert(portJoyPortSetOption("dead_bodies_kept", "0") && portDeadBodiesSetting() == PORT_DEAD_BODIES_ORIGINAL);
    assert(strcmp(portOptValueText(kept), "Original\n") == 0);
    portOptStep(kept, 1);
    assert(portDeadBodiesSetting() == 1 && strcmp(portOptValueText(kept), "100\n") == 0);
    portOptStep(kept, 1);
    assert(portDeadBodiesSetting() == 2 && strcmp(portOptValueText(kept), "500\n") == 0);
    portOptStep(kept, 1);
    assert(portDeadBodiesSetting() == 3 && strcmp(portOptValueText(kept), "1000\n") == 0);
    portOptStep(kept, 1);
    assert(portDeadBodiesSetting() == 4 && strcmp(portOptValueText(kept), "5000 (unstable)\n") == 0);
    portOptStep(kept, 1);
    assert(portDeadBodiesSetting() == PORT_DEAD_BODIES_ORIGINAL);

    /* midas.ini values outside 0..4 are kept to the nearest level. */
    assert(portJoyPortSetOption("dead_bodies_kept", "9") && portDeadBodiesSetting() == PORT_DEAD_BODIES_MAX);
    assert(portJoyPortSetOption("dead_bodies_kept", "-3") && portDeadBodiesSetting() == PORT_DEAD_BODIES_ORIGINAL);
    assert(portJoyPortSetOption("dead_bodies_shootable", "0") && portDeadBodiesShootableSetting() == 0);
    assert(strcmp(portOptValueText(shootable), "OFF\n") == 0);
    assert(portJoyPortSetOption("dead_bodies_shootable", "7") && portDeadBodiesShootableSetting() == 1);
    assert(strcmp(portOptValueText(shootable), "ON\n") == 0);
}

static void testDeadBodiesLevels(void)
{
    s32 level;

    /* The names are the counts. */
    assert(portDeadBodiesCount(0) == 0 && portDeadBodiesCount(1) == 100 && portDeadBodiesCount(2) == 500);
    assert(portDeadBodiesCount(3) == 1000 && portDeadBodiesCount(4) == 5000 && portDeadBodiesCount(4) == PORT_DEAD_BODIES_MOST);
    assert(portDeadBodiesCount(-1) == 0 && portDeadBodiesCount(99) == PORT_DEAD_BODIES_MOST);

    /* A stage reads the setting for one player only, never in demo playback
     * or on the title screen. */
    assert(portDeadBodiesStageLevel(3, 1, FALSE, FALSE) == 3);
    assert(portDeadBodiesStageLevel(3, 2, FALSE, FALSE) == PORT_DEAD_BODIES_ORIGINAL);
    assert(portDeadBodiesStageLevel(3, 0, FALSE, FALSE) == PORT_DEAD_BODIES_ORIGINAL);
    assert(portDeadBodiesStageLevel(3, 1, TRUE, FALSE) == PORT_DEAD_BODIES_ORIGINAL);
    assert(portDeadBodiesStageLevel(3, 1, FALSE, TRUE) == PORT_DEAD_BODIES_ORIGINAL);
    assert(portDeadBodiesStageLevel(77, 1, FALSE, FALSE) == PORT_DEAD_BODIES_MAX);

    /* Original adds nothing to any pool. */
    assert(portDeadBodiesSlotsFor(0) == 0 && portDeadBodiesDrawnFor(0) == 0);
    assert(portDeadBodiesBloodVerticesFor(0) == 0 && portDeadBodiesBloodBatchesFor(0) == 0);

    for (level = 1; level <= PORT_DEAD_BODIES_MAX; level++)
    {
        const s32 count = portDeadBodiesCount(level);
        const s32 slots = portDeadBodiesSlotsFor(count);

        /* A slot for every kept body and for those fading out beside them,
         * within the largest the static pools are built for. */
        assert(slots == count + PORT_DEAD_BODIES_FADING && slots <= PORT_DEAD_BODIES_MOST_SLOTS);
        assert(PORT_DEAD_BODIES_PROPS_PER_BODY * slots <= PORT_DEAD_BODIES_MOST_PROPS);
        /* Reinforcements' tables reach every slot a body or a guard can take. */
        assert(PORT_REINFORCEMENTS_OWN_SLOTS + slots <= PORT_REINFORCEMENTS_MAX_SLOTS);

        /* No more are drawn than are kept, and never past the frame's limit,
         * which the hit entry pool is sized for. */
        assert(portDeadBodiesDrawnFor(count) <= count && portDeadBodiesDrawnFor(count) <= PORT_DEAD_BODIES_DRAWN_MOST);

        /* The stain store's counters are 16 bits, Rare's 1000 and 40 included. */
        assert(1000 + portDeadBodiesBloodVerticesFor(count) < 0x8000);
        assert(40 + portDeadBodiesBloodBatchesFor(count) < 0x8000);
    }
    assert(portDeadBodiesDrawnFor(100) == 100 && portDeadBodiesDrawnFor(5000) == PORT_DEAD_BODIES_DRAWN_MOST);
    assert(portDeadBodiesBloodVerticesFor(100) == 10000 && portDeadBodiesBloodVerticesFor(5000) == PORT_DEAD_BODIES_BLOOD_VERTICES_MOST);
    assert(PORT_MODEL_HIT_ENTRIES >= PORT_MODEL_HIT_ENTRIES_STOCK
        + PORT_MODEL_HIT_ENTRIES_PER_CHR * (PORT_MODEL_HIT_EXTRA_CHRS + PORT_DEAD_BODIES_DRAWN_MOST));

    /* Slot numbers fit the ring's 16 bits, and prop numbers the game's. */
    assert(PORT_REINFORCEMENTS_MAX_SLOTS < 0x8000);
    assert(PORT_PROPS_STOCK + PORT_DEAD_BODIES_MOST_PROPS < 0x8000);
}

static void testDeadBodiesQueue(void)
{
    static PortDeadBodiesQueue queue;
    s32 i;

    memset(&queue, 0, sizeof(queue));
    assert(portDeadBodiesQueuePop(&queue) == -1 && portDeadBodiesQueueAt(&queue, 0) == -1);

    /* Oldest first. */
    for (i = 0; i < 5; i++) assert(portDeadBodiesQueuePush(&queue, 10 + i));
    assert(queue.count == 5 && portDeadBodiesQueueAt(&queue, 0) == 10 && portDeadBodiesQueueAt(&queue, 4) == 14);
    assert(portDeadBodiesQueueAt(&queue, 5) == -1 && portDeadBodiesQueueAt(&queue, -1) == -1);

    /* One taken from the middle leaves the rest in order. */
    assert(portDeadBodiesQueueRemove(&queue, 12));
    assert(!portDeadBodiesQueueRemove(&queue, 12));
    assert(queue.count == 4);
    assert(portDeadBodiesQueueAt(&queue, 0) == 10 && portDeadBodiesQueueAt(&queue, 1) == 11);
    assert(portDeadBodiesQueueAt(&queue, 2) == 13 && portDeadBodiesQueueAt(&queue, 3) == 14);
    assert(portDeadBodiesQueuePop(&queue) == 10 && portDeadBodiesQueuePop(&queue) == 11);
    assert(portDeadBodiesQueueRemove(&queue, 14) && queue.count == 1 && portDeadBodiesQueuePop(&queue) == 13);
    assert(queue.count == 0);

    /* The ring wraps: fill it, turn it over twice, and the order holds. */
    for (i = 0; i < PORT_DEAD_BODIES_MOST; i++) assert(portDeadBodiesQueuePush(&queue, i));
    assert(!portDeadBodiesQueuePush(&queue, 7));
    for (i = 0; i < 2 * PORT_DEAD_BODIES_MOST + 123; i++)
    {
        const s32 slot = portDeadBodiesQueuePop(&queue);
        assert(slot == i % PORT_DEAD_BODIES_MOST);
        assert(portDeadBodiesQueuePush(&queue, slot));
    }
    assert(queue.count == PORT_DEAD_BODIES_MOST && portDeadBodiesQueueAt(&queue, 0) == 123);
    /* A removal across the wrap. */
    assert(portDeadBodiesQueueRemove(&queue, 0));
    assert(queue.count == PORT_DEAD_BODIES_MOST - 1);
    assert(portDeadBodiesQueueAt(&queue, PORT_DEAD_BODIES_MOST - 124) == PORT_DEAD_BODIES_MOST - 1);
    assert(portDeadBodiesQueueAt(&queue, PORT_DEAD_BODIES_MOST - 123) == 1);
    assert(portDeadBodiesQueueAt(&queue, queue.count - 1) == 122);
}

static void testDeadBodiesNearest(void)
{
    f32 dist[257];
    s32 i, keep;

    /* The cutoff is the keep-th smallest whatever the order given. */
    for (keep = 1; keep <= 257; keep += 16)
    {
        s32 within = 0;
        f32 cutoff;
        for (i = 0; i < 257; i++) dist[i] = (f32)((i * 97) % 257);
        cutoff = portDeadBodiesNearestCutoff(dist, 257, keep);
        assert(cutoff == (f32)(keep - 1));
        for (i = 0; i < 257; i++) if (dist[i] <= cutoff) within++;
        assert(within == keep);
    }

    /* Equal distances, and one body. */
    for (i = 0; i < 8; i++) dist[i] = 5.0f;
    assert(portDeadBodiesNearestCutoff(dist, 8, 3) == 5.0f);
    dist[0] = 9.0f;
    assert(portDeadBodiesNearestCutoff(dist, 1, 1) == 9.0f);
}

static void testDeadBodies(void)
{
    testDeadBodiesSettings();
    testDeadBodiesLevels();
    testDeadBodiesQueue();
    testDeadBodiesNearest();
}
