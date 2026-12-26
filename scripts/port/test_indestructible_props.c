/* Included by test_ads.c (after test_ads_accuracy.c, whose ramromFlag stands
 * in for demo playback): Indestructible Props (FORK-141) keeps crates,
 * barrels and clutter whole, a crate that holds a gun included, never an
 * object a tag points at, one that holds a key or a tagged object, a route
 * blocker, one the tank hits, a kind other than a prop or monitor, or any
 * object while a demo plays. */
#include "../../port/src/port_indestructible_props.c"

static LEVELID propsStage = LEVELID_DAM;
LEVELID bossGetStageNum(void) { return propsStage; }

static void testIndestructiblePropsRule(void)
{
    const s32 off = PORT_INDESTRUCTIBLE_PROPS_OFF;
    const s32 crates = PORT_INDESTRUCTIBLE_PROPS_CRATES;
    const s32 clutter = PORT_INDESTRUCTIBLE_PROPS_CLUTTER;

    /* clamp: any ini value reads as one of the three choices */
    assert(portIndestructiblePropsClamp(-5) == off);
    assert(portIndestructiblePropsClamp(0) == off);
    assert(portIndestructiblePropsClamp(1) == crates);
    assert(portIndestructiblePropsClamp(2) == clutter);
    assert(portIndestructiblePropsClamp(9) == clutter);

    /* the lists: crates and barrels, then clutter, and models no list names */
    assert(portIndestructiblePropsModelLevel(PROP_WOOD_SM_CRATE4) == crates);
    assert(portIndestructiblePropsModelLevel(PROP_CARD_BOX1) == crates);
    assert(portIndestructiblePropsModelLevel(PROP_OIL_DRUM7) == crates);
    assert(portIndestructiblePropsModelLevel(PROP_AMMO_CRATE1) == crates);
    assert(portIndestructiblePropsModelLevel(PROP_DESK1) == clutter);
    assert(portIndestructiblePropsModelLevel(PROP_PLANT2B) == clutter);
    assert(portIndestructiblePropsModelLevel(PROP_TV1) == clutter);
    assert(portIndestructiblePropsModelLevel(PROP_LANDMINE) == off);
    assert(portIndestructiblePropsModelLevel(PROP_HATCHBOLT) == off);
    assert(portIndestructiblePropsModelLevel(PROP_BARRICADE) == off);
    assert(portIndestructiblePropsModelLevel(PROP_SEC_PANEL) == off);
    assert(portIndestructiblePropsModelLevel(PROP_PADLOCK) == off);
    assert(portIndestructiblePropsModelLevel(PROP_CONSOLE_SEV_GEA) == off);
    assert(portIndestructiblePropsModelLevel(PROP_ALARM2) == off);
    assert(portIndestructiblePropsModelLevel(PROP_CCTV) == off);
    assert(portIndestructiblePropsModelLevel(PROP_WINDOW) == off);

    /* each setting covers its own list and the ones below it */
    assert(!portIndestructiblePropsFor(off, 0, PROPDEF_PROP, PROP_OIL_DRUM7, 0, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(crates, 0, PROPDEF_PROP, PROP_OIL_DRUM7, 0, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(crates, 0, PROPDEF_PROP, PROP_DESK1, 0, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_DESK1, 0, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_OIL_DRUM7, 0, 0, 0, ITEM_ROCKETROUND));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_MONITOR, PROP_TVSCREEN, 0, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_MULTI_MONITOR, PROP_TV4SCREEN, 0, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_RACK, PROP_TV_HOLDER, 0, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_LANDMINE, 0, 0, 0, ITEM_AK47));

    /* what always breaks: a tagged object, one holding something the mission
     * needs, a route blocker, the tank, other kinds of object, demo playback */
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_MAINFRAME1, 1, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_WOOD_SM_CRATE4, 0, 1, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_MONITOR, PROP_CONSOLE_SEV2B, 0, 0, 1, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_MONITOR, PROP_CONSOLE_SEV2B, 0, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_WOOD_SM_CRATE4, 0, 0, 0, ITEM_TANKSHELLS));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_GLASS, PROP_WINDOW, 0, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_AMMO, PROP_AMMO_CRATE1, 0, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_ALARM, PROP_ALARM2, 0, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_GAS_RELEASING, PROP_OIL_DRUM7, 0, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 1, PROPDEF_PROP, PROP_WOOD_SM_CRATE4, 0, 0, 0, ITEM_AK47));

    /* what a prop holds: a key or a tagged object keeps it breakable, a gun,
     * ammo or another prop does not */
    assert(portIndestructiblePropsHeldNeeded(PROPDEF_KEY, 0));
    assert(portIndestructiblePropsHeldNeeded(PROPDEF_COLLECTABLE, 1));
    assert(!portIndestructiblePropsHeldNeeded(PROPDEF_COLLECTABLE, 0));
    assert(!portIndestructiblePropsHeldNeeded(PROPDEF_MAGAZINE, 0));
    assert(!portIndestructiblePropsHeldNeeded(PROPDEF_ARMOUR, 0));
    assert(!portIndestructiblePropsHeldNeeded(PROPDEF_PROP, 0));

    /* route blockers: Aztec's two vent consoles, by pad, in that level only */
    assert(portIndestructiblePropsRouteBlocker(LEVELID_AZTEC, 10030));
    assert(portIndestructiblePropsRouteBlocker(LEVELID_AZTEC, 10031));
    assert(!portIndestructiblePropsRouteBlocker(LEVELID_AZTEC, 10129));
    assert(!portIndestructiblePropsRouteBlocker(LEVELID_AZTEC, 30));
    assert(!portIndestructiblePropsRouteBlocker(LEVELID_CAVERNS, 10030));
    assert(!portIndestructiblePropsRouteBlocker(LEVELID_DAM, 10031));
}

/* The game hook reads the object's own fields: type, model, pad, the tag bit
 * and what its prop holds, and the level being played. */
static void testIndestructiblePropsHook(void)
{
    ObjectRecord obj, gun, key;
    PropRecord prop, held, deeper;
    s32 value = -1;

    memset(&obj, 0, sizeof(obj));
    memset(&gun, 0, sizeof(gun));
    memset(&key, 0, sizeof(key));
    memset(&prop, 0, sizeof(prop));
    memset(&held, 0, sizeof(held));
    memset(&deeper, 0, sizeof(deeper));
    gun.type = PROPDEF_COLLECTABLE;
    key.type = PROPDEF_KEY;
    obj.type = PROPDEF_PROP;
    obj.obj = PROP_OIL_DRUM7;
    obj.prop = &prop;

    assert(portIndestructiblePropsOptionGet("indestructible_props", &value) && value == 0);
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    assert(!portIndestructiblePropsOptionSet("knockback", 1));
    assert(portIndestructiblePropsOptionSet("indestructible_props", 7));
    assert(portIndestructiblePropsOptionGet("indestructible_props", &value) && value == 2);
    assert(portIndestructibleProp(&obj, ITEM_AK47));
    assert(!portIndestructibleProp(NULL, ITEM_AK47));

    obj.runtime_bitflags |= RUNTIMEBITFLAG_TAGGED;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    obj.runtime_bitflags &= ~RUNTIMEBITFLAG_TAGGED;

    /* a crate that holds a gun stays whole, and so does one whose child is
     * no object record; a held key, a held tagged object, and either of
     * those a level deeper or behind a newer child keep it breakable */
    prop.child = &held;
    held.type = PROP_TYPE_WEAPON;
    held.obj = &gun;
    assert(portIndestructibleProp(&obj, ITEM_AK47));
    held.type = PROP_TYPE_EXPLOSION;
    assert(portIndestructibleProp(&obj, ITEM_AK47));
    held.type = PROP_TYPE_WEAPON;
    gun.runtime_bitflags |= RUNTIMEBITFLAG_TAGGED;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    gun.runtime_bitflags &= ~RUNTIMEBITFLAG_TAGGED;
    held.type = PROP_TYPE_OBJ;
    held.obj = &key;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    held.obj = &gun;
    held.child = &deeper;
    deeper.type = PROP_TYPE_OBJ;
    deeper.obj = &key;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    held.child = NULL;
    held.prev = &deeper;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    deeper.obj = &gun;
    assert(portIndestructibleProp(&obj, ITEM_AK47));
    held.prev = NULL;
    prop.child = NULL;

    /* Aztec's vent consoles break there and nowhere else */
    obj.type = PROPDEF_MONITOR;
    obj.obj = PROP_CONSOLE_SEV2B;
    obj.pad = 10030;
    assert(portIndestructibleProp(&obj, ITEM_AK47));
    propsStage = LEVELID_AZTEC;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    obj.pad = 10129;
    assert(portIndestructibleProp(&obj, ITEM_AK47));
    propsStage = LEVELID_DAM;
    obj.type = PROPDEF_PROP;
    obj.obj = PROP_OIL_DRUM7;
    obj.pad = 0;

    ramromFlag = 1;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    ramromFlag = 0;

    assert(portIndestructiblePropsOptionSet("indestructible_props", 1));
    assert(portIndestructibleProp(&obj, ITEM_AK47));
    obj.obj = PROP_DESK1;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    assert(portIndestructiblePropsOptionSet("indestructible_props", 0));
}

static void testIndestructibleProps(void)
{
    testIndestructiblePropsRule();
    testIndestructiblePropsHook();
}
