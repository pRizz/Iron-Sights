/* Included by test_ads.c (after test_ads_accuracy.c, whose ramromFlag stands
 * in for demo playback): Indestructible Props (FORK-141) keeps crates,
 * barrels and clutter whole, never an object a tag points at, one that holds
 * another, one the tank hits, a kind other than a prop or monitor, or any
 * object while a demo plays. */
#include "../../port/src/port_indestructible_props.c"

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
    assert(!portIndestructiblePropsFor(off, 0, PROPDEF_PROP, PROP_OIL_DRUM7, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(crates, 0, PROPDEF_PROP, PROP_OIL_DRUM7, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(crates, 0, PROPDEF_PROP, PROP_DESK1, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_DESK1, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_OIL_DRUM7, 0, 0, ITEM_ROCKETROUND));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_MONITOR, PROP_TVSCREEN, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_MULTI_MONITOR, PROP_TV4SCREEN, 0, 0, ITEM_AK47));
    assert(portIndestructiblePropsFor(clutter, 0, PROPDEF_RACK, PROP_TV_HOLDER, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_LANDMINE, 0, 0, ITEM_AK47));

    /* what always breaks: a tagged object, one holding another, the tank,
     * other kinds of object, demo playback */
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_MAINFRAME1, 1, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_WOOD_SM_CRATE4, 0, 1, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_PROP, PROP_WOOD_SM_CRATE4, 0, 0, ITEM_TANKSHELLS));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_GLASS, PROP_WINDOW, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_AMMO, PROP_AMMO_CRATE1, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_ALARM, PROP_ALARM2, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 0, PROPDEF_GAS_RELEASING, PROP_OIL_DRUM7, 0, 0, ITEM_AK47));
    assert(!portIndestructiblePropsFor(clutter, 1, PROPDEF_PROP, PROP_WOOD_SM_CRATE4, 0, 0, ITEM_AK47));
}

/* The game hook reads the object's own fields: type, model, the tag bit and
 * its prop's children. */
static void testIndestructiblePropsHook(void)
{
    ObjectRecord obj;
    PropRecord prop, held;
    s32 value = -1;

    memset(&obj, 0, sizeof(obj));
    memset(&prop, 0, sizeof(prop));
    memset(&held, 0, sizeof(held));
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

    prop.child = &held;
    assert(!portIndestructibleProp(&obj, ITEM_AK47));
    prop.child = NULL;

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
