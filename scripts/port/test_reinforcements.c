/* Included by test_ads.c: Reinforcements (FORK-081). The setting and its
 * stored numbers, the pool sizes each level adds, which guards may clone, the
 * per-guard limit and cooldown, the free slots a clone Rare would not make
 * leaves for the level, and the director's timing, caps and pad spots. The game hooks (port_reinforcements_game.c) need the engine and are
 * checked in game with GE_REINFORCEMENTS_LOG. */
#include "../../port/src/port_reinforcements.c"
#include "port_reinforcements_director.h"
#include "port_mission_options_line.h"
#include "port_model_hit_pool.h"
#include "port_boss_toughness.h"

static void testReinforcementsSetting(void)
{
    const s32 opt = portOptFind("reinforcements");
    s32 value = -1;

    /* Original by default, five levels on the Gameplay options. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(portOptValueCount(opt) == 5);
    assert(portJoyPortOptionGet("reinforcements", &value) && value == PORT_REINFORCEMENTS_DEFAULT && value == 0);
    assert(strcmp(portOptValueText(opt), "Original\n") == 0);

    /* midas.ini values outside 0..5 are kept to the nearest level. */
    assert(portJoyPortSetOption("reinforcements", "9"));
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_RELENTLESS_10X);
    assert(portJoyPortSetOption("reinforcements", "-3"));
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_ORIGINAL);

    /* A stored 1 was More, which is gone: it reads as Relentless, and every
     * other stored number means what it always did. */
    assert(portJoyPortSetOption("reinforcements", "1"));
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_RELENTLESS && PORT_REINFORCEMENTS_RELENTLESS == 2);
    assert(strcmp(portOptValueText(opt), "Relentless\n") == 0);
    assert(portJoyPortSetOption("reinforcements", "0"));

    /* The difficulty page's confirm press steps through the levels and wraps. */
    portOptStep(opt, 1);
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_RELENTLESS);
    assert(strcmp(portOptValueText(opt), "Relentless\n") == 0);
    portOptStep(opt, 1);
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_RELENTLESS_2X);
    assert(strcmp(portOptValueText(opt), "Relentless 2x\n") == 0);
    portOptStep(opt, 1);
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_RELENTLESS_5X);
    assert(strcmp(portOptValueText(opt), "Relentless 5x\n") == 0);
    portOptStep(opt, 1);
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_RELENTLESS_10X);
    assert(strcmp(portOptValueText(opt), "Relentless 10x\n") == 0);
    portOptStep(opt, 1);
    assert(portReinforcementsSetting() == PORT_REINFORCEMENTS_ORIGINAL);

    /* A mission record names the level it was played at; an old More run
     * keeps its name, and Original has none. */
    assert(portReinforcementsRecordName(PORT_REINFORCEMENTS_ORIGINAL) == NULL);
    assert(strcmp(portReinforcementsRecordName(PORT_REINFORCEMENTS_RETIRED_MORE), "More") == 0);
    assert(strcmp(portReinforcementsRecordName(PORT_REINFORCEMENTS_RELENTLESS), "Relentless") == 0);
    assert(strcmp(portReinforcementsRecordName(PORT_REINFORCEMENTS_RELENTLESS_10X), "Relentless 10x") == 0);
    assert(portReinforcementsRecordName(6) == NULL);
}

static void testReinforcementsStage(void)
{
    PortReinforcementRules original = portReinforcementRulesFor(PORT_REINFORCEMENTS_ORIGINAL);
    PortReinforcementRules relentless = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS);
    PortReinforcementRules x2 = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS_2X);
    PortReinforcementRules x5 = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS_5X);
    PortReinforcementRules x10 = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS_10X);
    PortReinforcementRules retired = portReinforcementRulesFor(PORT_REINFORCEMENTS_RETIRED_MORE);

    /* Original adds nothing and leaves Rare's clone rule alone. */
    assert(original.extraChrs == 0 && original.clonesPerGuard == 0 && !original.afterSeen);
    assert(portReinforcementsExtraModels(original.extraChrs) == 0);
    assert(portReinforcementsExtraAnimModels(original.extraChrs) == 0);
    /* and Rare's run-time gear pools: 30 guns, no added hats or props */
    assert(portReinforcementsWeaponSlotsFor(original.extraChrs) == 30);
    assert(portReinforcementsHatSlotsFor(original.extraChrs) == 0 && portReinforcementsPropsFor(original.extraChrs) == 0);

    /* Relentless adds slots, models for each guard, two guns and a hat,
     * three clones a guard and a clone from a seen guard off screen. */
    assert(relentless.extraChrs == 24);
    assert(portReinforcementsExtraAnimModels(relentless.extraChrs) == 24);
    assert(portReinforcementsExtraModels(relentless.extraChrs) == 72);
    /* Each added guard's gear has room in the run-time pools: two gun
     * records, a hat record, and props for it, its guns and its hat. Rare's
     * 30 gun records alone left every spawn past them unarmed. */
    assert(portReinforcementsWeaponSlotsFor(relentless.extraChrs) == 30 + 48);
    assert(portReinforcementsHatSlotsFor(relentless.extraChrs) == 24);
    assert(portReinforcementsPropsFor(relentless.extraChrs) == 96);
    assert(relentless.clonesPerGuard == 3 && relentless.cooldownTicks == 4 * 60 && relentless.afterSeen);

    /* The multiples scale the slots; the clone rule stays Relentless's. */
    assert(x2.extraChrs == 48 && x5.extraChrs == 120 && x10.extraChrs == 240);
    assert(x10.clonesPerGuard == 3 && x10.cooldownTicks == 4 * 60 && x10.afterSeen);
    assert(portReinforcementsExtraAnimModels(x10.extraChrs) == 240 && portReinforcementsExtraModels(x10.extraChrs) == 720);
    /* The gear pools' arrays hold the heaviest level (10x). */
    assert(x10.extraChrs == PORT_REINFORCEMENTS_MOST_CHRS);
    assert(portReinforcementsWeaponSlotsFor(x10.extraChrs) == PORT_WEAPON_SLOTS_STOCK + PORT_REINFORCEMENTS_MOST_GUNS);
    assert(portReinforcementsHatSlotsFor(x10.extraChrs) == PORT_REINFORCEMENTS_MOST_HATS);
    assert(portReinforcementsPropsFor(x10.extraChrs) == PORT_REINFORCEMENTS_MOST_PROPS);
    /* The director's cap at every level is armed: its guards alone never
     * hold more gun records than the level adds. */
    assert(x10.directorCap * PORT_REINFORCEMENTS_GUNS_PER_CHR <= portReinforcementsWeaponSlotsFor(x10.extraChrs) - 30);
    assert(relentless.directorCap * PORT_REINFORCEMENTS_GUNS_PER_CHR <= portReinforcementsWeaponSlotsFor(relentless.extraChrs) - 30);
    /* The side tables hold 10x's slots beside a level of 250 placed guards. */
    assert(250 + PORT_REINFORCEMENTS_UPSTREAM_SPARE_CHRS + x10.extraChrs <= PORT_REINFORCEMENTS_OWN_SLOTS); /* FORK-114 adds its bodies' slots to these */

    /* The retired More plays as Relentless. */
    assert(retired.extraChrs == relentless.extraChrs && retired.directorCap == relentless.directorCap
        && retired.directorTicks == relentless.directorTicks && retired.clonesPerGuard == relentless.clonesPerGuard);

    /* Multiplayer (no placed guards) and demo playback stay Original. */
    assert(portReinforcementsStageLevel(PORT_REINFORCEMENTS_RELENTLESS, 30, FALSE) == PORT_REINFORCEMENTS_RELENTLESS);
    assert(portReinforcementsStageLevel(PORT_REINFORCEMENTS_RELENTLESS_5X, 30, FALSE) == PORT_REINFORCEMENTS_RELENTLESS_5X);
    assert(portReinforcementsStageLevel(PORT_REINFORCEMENTS_RELENTLESS, 0, FALSE) == PORT_REINFORCEMENTS_ORIGINAL);
    assert(portReinforcementsStageLevel(PORT_REINFORCEMENTS_RELENTLESS_10X, 30, TRUE) == PORT_REINFORCEMENTS_ORIGINAL);
    assert(portReinforcementsStageLevel(7, 30, FALSE) == PORT_REINFORCEMENTS_RELENTLESS_10X);
    assert(portReinforcementsStageLevel(PORT_REINFORCEMENTS_RETIRED_MORE, 30, FALSE) == PORT_REINFORCEMENTS_RELENTLESS);
}

static void testReinforcementsEligible(void)
{
    PortReinforcementRules original = portReinforcementRulesFor(PORT_REINFORCEMENTS_ORIGINAL);
    PortReinforcementRules relentless = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS);
    PortReinforcementGuard soldier = { TRUE, FALSE, FALSE, FALSE, TRUE };
    PortReinforcementGuard guard;

    /* Original never widens Rare's rule, even for a flagged guard. */
    guard = soldier;
    guard.cloneFlag = TRUE;
    assert(!portReinforcementsEligible(&original, &guard));

    /* A placed soldier may clone; a flagged guard may whatever its body. */
    assert(portReinforcementsEligible(&relentless, &soldier));
    guard = soldier;
    guard.soldierBody = FALSE;
    assert(!portReinforcementsEligible(&relentless, &guard));
    guard.cloneFlag = TRUE;
    assert(portReinforcementsEligible(&relentless, &guard));

    /* Spawned guards, clones and invincible characters never clone. */
    guard = soldier;
    guard.placed = FALSE;
    assert(!portReinforcementsEligible(&relentless, &guard));
    guard = soldier;
    guard.isClone = TRUE;
    assert(!portReinforcementsEligible(&relentless, &guard));
    guard = soldier;
    guard.invincible = TRUE;
    guard.cloneFlag = TRUE;
    assert(!portReinforcementsEligible(&relentless, &guard));

    /* Soldiers' uniforms count; named characters, Bond and civilians do not. */
    assert(portReinforcementsSoldierBody(BODY_Russian_Soldier));
    assert(portReinforcementsSoldierBody(BODY_Janus_Special_Forces));
    assert(portReinforcementsSoldierBody(BODY_Moonraker_Elite_2_Female));
    assert(!portReinforcementsSoldierBody(BODY_Ourumov));
    assert(!portReinforcementsSoldierBody(BODY_Natalya_Skirt));
    assert(!portReinforcementsSoldierBody(BODY_Brosnan_Tuxedo));
    assert(!portReinforcementsSoldierBody(BODY_Scientist_1_Male));
    assert(!portReinforcementsSoldierBody(BODY_Civilian_1_Female));
}

static void testReinforcementsCloneDue(void)
{
    PortReinforcementRules relentless = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS);

    /* The first clone comes at once; the next after the cooldown. */
    assert(portReinforcementsCloneDue(&relentless, 0, -1, 1000));
    assert(!portReinforcementsCloneDue(&relentless, 1, 1000, 1000 + relentless.cooldownTicks - 1));
    assert(portReinforcementsCloneDue(&relentless, 1, 1000, 1000 + relentless.cooldownTicks));
    /* No more than the limit stay alive at once. */
    assert(portReinforcementsCloneDue(&relentless, 2, -1, 100000));
    assert(!portReinforcementsCloneDue(&relentless, 3, -1, 100000));

    /* A clone Rare would not make leaves Rare's 10 spare slots to the level. */
    assert(portReinforcementsFreeChrsNeeded(FALSE) == PORT_REINFORCEMENTS_UPSTREAM_FREE_CHRS);
    assert(portReinforcementsFreeChrsNeeded(TRUE) == PORT_REINFORCEMENTS_UPSTREAM_SPARE_CHRS);
}

static void testReinforcementsDirector(void)
{
    PortReinforcementRules original = portReinforcementRulesFor(PORT_REINFORCEMENTS_ORIGINAL);
    PortReinforcementRules relentless = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS);
    PortReinforcementRules x2 = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS_2X);
    PortReinforcementRules x5 = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS_5X);
    PortReinforcementRules x10 = portReinforcementRulesFor(PORT_REINFORCEMENTS_RELENTLESS_10X);
    const s32 roomy = PORT_REINFORCEMENTS_UPSTREAM_SPARE_CHRS;
    f32 dx, dz, dx2, dz2;
    s32 i, j;

    /* Off at Original; every 10 s up to 8 at Relentless; the multiples send
     * that many times as often and keep that many times as many alive. */
    assert(original.directorTicks == 0 && !portDirectorDue(&original, TRUE, 0, -1, 1000, 50));
    assert(relentless.directorTicks == 10 * 60 && relentless.directorCap == 8);
    assert(x2.directorTicks == 5 * 60 && x2.directorCap == 16);
    assert(x5.directorTicks == 2 * 60 && x5.directorCap == 40);
    assert(x10.directorTicks == 60 && x10.directorCap == 80);
    /* 10x sends as often as the director searches, and no level oftener. */
    assert(x10.directorTicks >= PORT_DIRECTOR_TRY_TICKS);
    /* The slots a level adds hold its director's guards with room for clones. */
    assert(x10.extraChrs >= x10.directorCap * 3 && relentless.extraChrs >= relentless.directorCap * 3);

    /* It sends only for 20 s after Bond was last noticed. */
    assert(!portDirectorActive(-1, 500));
    assert(portDirectorActive(100, 100 + PORT_DIRECTOR_NOTICED_TICKS - 1));
    assert(!portDirectorActive(100, 100 + PORT_DIRECTOR_NOTICED_TICKS));

    /* First guard at once, then the interval, the cap and Rare's spare slots. */
    assert(portDirectorDue(&relentless, TRUE, 0, -1, 1000, roomy));
    assert(!portDirectorDue(&relentless, FALSE, 0, -1, 1000, roomy));
    assert(!portDirectorDue(&relentless, TRUE, 0, 1000, 1000 + relentless.directorTicks - 1, roomy));
    assert(portDirectorDue(&relentless, TRUE, 0, 1000, 1000 + relentless.directorTicks, roomy));
    assert(!portDirectorDue(&relentless, TRUE, relentless.directorCap, -1, 1000, roomy));
    assert(portDirectorDue(&x10, TRUE, relentless.directorCap, -1, 1000, roomy));
    assert(!portDirectorDue(&x10, TRUE, x10.directorCap, -1, 1000, roomy));
    assert(!portDirectorDue(&relentless, TRUE, 0, -1, 1000, roomy - 1));

    /* Pads: 600 to 6000 units across the floor, within 400 up or down. */
    assert(!portDirectorPadInRange(300.0f, 0.0f, 300.0f));
    assert(portDirectorPadInRange(600.0f, 0.0f, 0.0f));
    assert(portDirectorPadInRange(3000.0f, -399.0f, 3000.0f));
    assert(!portDirectorPadInRange(3000.0f, 401.0f, 0.0f));
    assert(!portDirectorPadInRange(5000.0f, 0.0f, 5000.0f));

    /* Routes of 2 to 14 waypoint steps; 0 means no route at all. */
    assert(!portDirectorRouteInRange(0) && !portDirectorRouteInRange(1));
    assert(portDirectorRouteInRange(2) && portDirectorRouteInRange(14));
    assert(!portDirectorRouteInRange(15));

    /* Spawn clearance: 60 units across, ignoring other floors. */
    assert(portSpawnTooClose(40.0f, 0.0f, 40.0f, PORT_SPAWN_CLEARANCE));
    assert(!portSpawnTooClose(60.0f, 0.0f, 0.0f, PORT_SPAWN_CLEARANCE));
    assert(!portSpawnTooClose(10.0f, 250.0f, 10.0f, PORT_SPAWN_CLEARANCE));
    /* A director guard may start beside a fallen character (30 units), not
     * beside a living one; a clone keeps 60 from both. */
    assert(portSpawnClearanceFrom(TRUE, TRUE) == PORT_SPAWN_FALLEN_CLEARANCE && PORT_SPAWN_FALLEN_CLEARANCE == 30.0f);
    assert(portSpawnClearanceFrom(TRUE, FALSE) == PORT_SPAWN_CLEARANCE);
    assert(portSpawnClearanceFrom(FALSE, TRUE) == PORT_SPAWN_CLEARANCE && portSpawnClearanceFrom(FALSE, FALSE) == PORT_SPAWN_CLEARANCE);

    /* A pad's spots: the pad, 8 at 70 units and 12 at 140. */
    portDirectorSpotOffset(0, &dx, &dz);
    assert(dx == 0.0f && dz == 0.0f);
    for (i = 1; i < PORT_DIRECTOR_PAD_SPOTS; i++)
    {
        const f32 want = i <= 8 ? 70.0f : 140.0f;
        portDirectorSpotOffset(i, &dx, &dz);
        assert(fabsf(sqrtf(dx * dx + dz * dz) - want) < 0.1f);
        /* a guard on any spot leaves the pad itself free */
        assert(!portSpawnTooClose(dx, 0.0f, dz, PORT_SPAWN_CLEARANCE));
    }
    /* No two spots coincide, and only inner-ring neighbours (54 units apart)
     * are too close for two living guards. */
    for (i = 1; i < PORT_DIRECTOR_PAD_SPOTS; i++)
    {
        for (j = i + 1; j < PORT_DIRECTOR_PAD_SPOTS; j++)
        {
            const s32 innerNeighbours = j <= 8 && (j - i == 1 || j - i == 7);
            portDirectorSpotOffset(i, &dx, &dz);
            portDirectorSpotOffset(j, &dx2, &dz2);
            assert(portSpawnTooClose(dx - dx2, 0.0f, dz - dz2, PORT_SPAWN_CLEARANCE) == innerNeighbours);
            assert(!portSpawnTooClose(dx - dx2, 0.0f, dz - dz2, 50.0f));
        }
    }
    /* A spot number off the list is the pad. */
    portDirectorSpotOffset(PORT_DIRECTOR_PAD_SPOTS, &dx, &dz);
    assert(dx == 0.0f && dz == 0.0f);
}

/* The difficulty page's line: its text shrinks only when the two rows'
 * widest texts would not fit, and then by just enough. */
static void testReinforcementsMenuLine(void)
{
    const s32 room = PORT_OPTIONS_LINE_RIGHT_X - PORT_OPTIONS_LINE_LEFT_X
        - 2 * PORT_OPTIONS_LINE_PAD_X - PORT_OPTIONS_LINE_GAP;
    char widest[64];
    s32 level;
    f32 scale;

    assert(portMissionOptionsLineFit(100, 150) == 1.0f);
    assert(portMissionOptionsLineFit(room, 0) == 1.0f);
    scale = portMissionOptionsLineFit(129, 196);
    assert(scale < 1.0f && scale > 0.85f);
    assert((129 + 196) * scale <= (f32)room + 0.01f);

    /* The hit entry pool has room for every guard the heaviest level adds. */
    assert(PORT_MODEL_HIT_EXTRA_CHRS >= portReinforcementRulesFor(PORT_REINFORCEMENTS_MAX).extraChrs);
    assert(PORT_MODEL_HIT_ENTRIES >= PORT_MODEL_HIT_ENTRIES_STOCK
        + PORT_MODEL_HIT_ENTRIES_PER_CHR * portReinforcementRulesFor(PORT_REINFORCEMENTS_MAX).extraChrs);

    /* The row's widest text is its longest level's. */
    snprintf(widest, sizeof(widest), "Reinforcements: %s\n", portReinforcementsRecordName(PORT_REINFORCEMENTS_MAX));
    assert(strcmp(widest, PORT_OPTIONS_LINE_RIGHT_WIDEST) == 0);
    for (level = PORT_REINFORCEMENTS_RELENTLESS; level <= PORT_REINFORCEMENTS_MAX; level++)
        assert(strlen(portReinforcementsRecordName(level)) <= strlen(portReinforcementsRecordName(PORT_REINFORCEMENTS_MAX)));
}

/* Relentless bosses (FORK-119): that there is no setting, which characters
 * are covered, the multiple each Reinforcements level gives, and the health a
 * boss's script comparison is made against. The game hooks
 * (port_boss_toughness.c) need the engine and are checked in game with
 * GE_REINFORCEMENTS_LOG. */
static void testRelentlessBosses(void)
{
    s32 value = -1;
    s32 level;

    /* Part of the level: the setting of the first day is gone, and its
     * midas.ini key is no longer a key. */
    assert(portOptFind("relentless_bosses") < 0);
    assert(!portJoyPortOptionGet("relentless_bosses", &value));
    assert(!portReinforcementsOptionSet("relentless_bosses", 0));

    /* The multiple is the level's own: Original and Relentless leave bosses
     * as they are. */
    assert(portBossToughnessMultiple(PORT_REINFORCEMENTS_ORIGINAL) == 1);
    assert(portBossToughnessMultiple(PORT_REINFORCEMENTS_RETIRED_MORE) == 1);
    assert(portBossToughnessMultiple(PORT_REINFORCEMENTS_RELENTLESS) == 1);
    assert(portBossToughnessMultiple(PORT_REINFORCEMENTS_RELENTLESS_2X) == 2);
    assert(portBossToughnessMultiple(PORT_REINFORCEMENTS_RELENTLESS_5X) == 5);
    assert(portBossToughnessMultiple(PORT_REINFORCEMENTS_RELENTLESS_10X) == 10);
    /* Demo playback and multiplayer latch Original, so their bosses are Rare's. */
    assert(portBossToughnessMultiple(portReinforcementsStageLevel(PORT_REINFORCEMENTS_RELENTLESS_10X, 40, TRUE)) == 1);
    assert(portBossToughnessMultiple(portReinforcementsStageLevel(PORT_REINFORCEMENTS_RELENTLESS_10X, 0, FALSE)) == 1);

    /* Four bosses, each only in its own mission. */
    assert(portBossToughnessIsBoss(LEVELID_AZTEC, BODY_Jaws));
    assert(portBossToughnessIsBoss(LEVELID_JUNGLE, BODY_Xenia));
    assert(portBossToughnessIsBoss(LEVELID_EGYPT, BODY_Baron_Samedi));
    assert(portBossToughnessIsBoss(LEVELID_CRADLE, BODY_Trevelyan_Janus));
    /* Xenia and Trevelyan on the Train, Trevelyan in Caverns and Control and
     * Ourumov in Silo are scenes, not fights; guards are never bosses. */
    assert(!portBossToughnessIsBoss(LEVELID_TRAIN, BODY_Xenia));
    assert(!portBossToughnessIsBoss(LEVELID_TRAIN, BODY_Trevelyan_Janus));
    assert(!portBossToughnessIsBoss(LEVELID_TRAIN, BODY_Ourumov));
    assert(!portBossToughnessIsBoss(LEVELID_CAVERNS, BODY_Trevelyan_Janus));
    assert(!portBossToughnessIsBoss(LEVELID_CONTROL, BODY_Trevelyan_Janus));
    assert(!portBossToughnessIsBoss(LEVELID_SILO, BODY_Ourumov));
    assert(!portBossToughnessIsBoss(LEVELID_AZTEC, BODY_Moonraker_Elite_1_Male));
    assert(!portBossToughnessIsBoss(LEVELID_CRADLE, BODY_Janus_Special_Forces));
    assert(!portBossToughnessIsBoss(LEVELID_JUNGLE, BODY_Jaws));

    /* Jaws's 50 health and 50 armour at each multiple, and what that adds. */
    assert(portBossToughnessScaled(1, 50.0f) == 50.0f && portBossToughnessAdded(1, 50.0f) == 0.0f);
    assert(portBossToughnessScaled(2, 50.0f) == 100.0f && portBossToughnessAdded(2, 50.0f) == 50.0f);
    assert(portBossToughnessScaled(10, 50.0f) == 500.0f && portBossToughnessAdded(10, 50.0f) == 450.0f);

    /* Trevelyan: 17 health and 2 armour, and a script that ends the chase at
     * 9 or less. The line moves by all he was given on top, so the chase is
     * always the script's 10 damage and the last fight has the rest. */
    for (level = PORT_REINFORCEMENTS_RELENTLESS; level <= PORT_REINFORCEMENTS_MAX; level++)
    {
        const s32 multiple = portBossToughnessMultiple(level);
        const f32 total = portBossToughnessScaled(multiple, 17.0f) + portBossToughnessScaled(multiple, 2.0f);
        const f32 line = portBossToughnessHealthLine(9.0f, portBossToughnessAdded(multiple, 17.0f),
            portBossToughnessAdded(multiple, 2.0f));
        assert(total - line == 10.0f);
        assert(line == 19.0f * (f32)multiple - 10.0f);
    }
    assert(portBossToughnessHealthLine(9.0f, 0.0f, 0.0f) == 9.0f);
    assert(portBossToughnessHealthLine(9.0f, portBossToughnessAdded(2, 17.0f), portBossToughnessAdded(2, 2.0f)) == 28.0f);
    assert(portBossToughnessHealthLine(9.0f, portBossToughnessAdded(5, 17.0f), portBossToughnessAdded(5, 2.0f)) == 85.0f);
    assert(portBossToughnessHealthLine(9.0f, portBossToughnessAdded(10, 17.0f), portBossToughnessAdded(10, 2.0f)) == 180.0f);
}

static void testReinforcements(void)
{
    testRelentlessBosses();
    testReinforcementsMenuLine();
    testReinforcementsSetting();
    testReinforcementsStage();
    testReinforcementsEligible();
    testReinforcementsCloneDue();
    testReinforcementsDirector();
}
