/* Indestructible Props (FORK-141): crates, barrels and clutter that shots and
 * explosions cannot break.
 *
 * Every way of damaging an object (gunfire, explosions, rockets, the watch
 * laser, guards' shots, the tank) goes through objApplyDamage (propobj.c).
 * The setting has it ignore damage to a prop whose model is on the chosen
 * list, so the prop keeps its shape and an oil drum no longer explodes:
 *
 *   Crates and Barrels  wooden, metal, cardboard and ammo crates, crate
 *                       stacks, oil drums, bins and fuel cans
 *   All Clutter         those, and furniture, plants and trees, desk things,
 *                       computers, consoles and monitors
 *
 * Whatever the setting, a prop still breaks when
 *   - a setup tag points at it: objectives and level scripts reach objects
 *     only through tags, so every object a mission checks or a script
 *     destroys stays as it was;
 *   - it holds a key or an object a tag points at, which the mission needs
 *     and which would otherwise be stuck in it;
 *   - it stands in the only way through a level (the route blockers below);
 *   - the tank hits it (its crush and its shells are ITEM_TANKSHELLS), so
 *     nothing can block the tank;
 *   - it is not a standard prop or a monitor: glass, doors, drone guns,
 *     cameras, alarms, vehicles, ammo boxes and gas containers keep the
 *     original behaviour, as do mines, barricades and hatch bolts (models no
 *     list names);
 *   - a demo is playing, since its recorded input expects the original
 *     world.
 *
 * A covered prop that holds a gun, ammo or another prop keeps it: the item is
 * never released (owner decision, 2026-12-26; such a crate had stayed
 * breakable, which read as the setting not working on Facility's and
 * Caverns' crates, issue 16). */
#ifndef PORT_INDESTRUCTIBLE_PROPS_H
#define PORT_INDESTRUCTIBLE_PROPS_H

#include <ultra64.h>
#include <bondconstants.h>

#define PORT_INDESTRUCTIBLE_PROPS_OFF 0     /* midas.ini indestructible_props=0 */
#define PORT_INDESTRUCTIBLE_PROPS_CRATES 1  /* Crates and Barrels */
#define PORT_INDESTRUCTIBLE_PROPS_CLUTTER 2 /* All Clutter */

/* The stored setting for any midas.ini or menu value. */
static inline s32 portIndestructiblePropsClamp(s32 value)
{
    if (value <= PORT_INDESTRUCTIBLE_PROPS_OFF) return PORT_INDESTRUCTIBLE_PROPS_OFF;
    if (value >= PORT_INDESTRUCTIBLE_PROPS_CLUTTER) return PORT_INDESTRUCTIBLE_PROPS_CLUTTER;
    return value;
}

/* The lowest setting that makes a model indestructible, or OFF for a model
 * that always breaks. */
static inline s32 portIndestructiblePropsModelLevel(s32 model)
{
    switch (model)
    {
        /* Crates and Barrels */
        case PROP_AMMO_CRATE1: case PROP_AMMO_CRATE2: case PROP_AMMO_CRATE3:
        case PROP_AMMO_CRATE4: case PROP_AMMO_CRATE5:
        case PROP_CARD_BOX1: case PROP_CARD_BOX2: case PROP_CARD_BOX3:
        case PROP_CARD_BOX4_LG: case PROP_CARD_BOX5_LG: case PROP_CARD_BOX6_LG:
        case PROP_METAL_CRATE1: case PROP_METAL_CRATE2: case PROP_METAL_CRATE3:
        case PROP_METAL_CRATE4:
        case PROP_WOOD_LG_CRATE1: case PROP_WOOD_LG_CRATE2: case PROP_WOOD_MD_CRATE3:
        case PROP_WOOD_SM_CRATE4: case PROP_WOOD_SM_CRATE5: case PROP_WOOD_SM_CRATE6:
        case PROP_BOXES4X4: case PROP_BOXES3X4: case PROP_BOXES2X4: case PROP_BORG_CRATE:
        case PROP_OIL_DRUM1: case PROP_OIL_DRUM2: case PROP_OIL_DRUM3:
        case PROP_OIL_DRUM5: case PROP_OIL_DRUM6: case PROP_OIL_DRUM7:
        case PROP_BIN1: case PROP_GASBARREL: case PROP_GASBARRELS: case PROP_JERRY_CAN1:
            return PORT_INDESTRUCTIBLE_PROPS_CRATES;

        /* All Clutter: furniture */
        case PROP_DESK1: case PROP_DESK2: case PROP_DESK_ARECIBO1: case PROP_WOODEN_TABLE1:
        case PROP_LABBENCH: case PROP_METAL_CHAIR1: case PROP_SWIVEL_CHAIR1: case PROP_STOOL1:
        case PROP_FILING_CABINET1: case PROP_LOCKER3: case PROP_LOCKER4: case PROP_BOOKSHELF1:
        case PROP_KIT_UNITS1:
        /* plants and trees */
        case PROP_PLANT1: case PROP_PLANT11: case PROP_PLANT2: case PROP_PLANT2B: case PROP_PLANT3:
        case PROP_JUNGLE3_TREE: case PROP_JUNGLE5_TREE: case PROP_PALM: case PROP_PALMTREE:
        /* desk things */
        case PROP_BLOTTER1: case PROP_BOOK1: case PROP_DESK_LAMP2: case PROP_LETTER_TRAY1:
        case PROP_PHONE1: case PROP_KEYBOARD1: case PROP_GLASSWARE1: case PROP_GLASSWARE2:
        case PROP_GLASSWARE3: case PROP_GLASSWARE4: case PROP_CHREXTINGUISHER:
        /* computers, consoles and monitors */
        case PROP_DISC_READER: case PROP_DISK_DRIVE1: case PROP_MAINFRAME1: case PROP_MAINFRAME2:
        case PROP_RADIO_UNIT1: case PROP_RADIO_UNIT2: case PROP_RADIO_UNIT3: case PROP_RADIO_UNIT4:
        case PROP_CONSOLE1: case PROP_CONSOLE2: case PROP_CONSOLE3:
        case PROP_CONSOLE_SEVA: case PROP_CONSOLE_SEVB: case PROP_CONSOLE_SEVC: case PROP_CONSOLE_SEVD:
        case PROP_CONSOLE_SEV2A: case PROP_CONSOLE_SEV2B: case PROP_CONSOLE_SEV2C:
        case PROP_CONSOLE_SEV2D: case PROP_CONSOLE_SEV_GEB:
        case PROP_BRIDGE_CONSOLE1A: case PROP_BRIDGE_CONSOLE1B: case PROP_BRIDGE_CONSOLE2A:
        case PROP_BRIDGE_CONSOLE2B: case PROP_BRIDGE_CONSOLE3A: case PROP_BRIDGE_CONSOLE3B:
        case PROP_TUNING_CONSOLE1: case PROP_GASTANK:
        case PROP_TV1: case PROP_TVSCREEN: case PROP_TV4SCREEN: case PROP_TV_HOLDER:
            return PORT_INDESTRUCTIBLE_PROPS_CLUTTER;

        default:
            return PORT_INDESTRUCTIBLE_PROPS_OFF;
    }
}

/* Route blockers: props that no tag names and that stand in the only way
 * through a level, so breaking them is part of the mission. They always
 * break. A level's setup gives each object its pad; the pair names one prop.
 *
 *   Aztec  the two consoles in front of the vents of the room under the
 *          shuttle's engines, the only way on from there (issue 16) */
static inline s32 portIndestructiblePropsRouteBlocker(s32 stage, s32 pad)
{
    switch (stage)
    {
        case LEVELID_AZTEC:
            return pad == 10030 || pad == 10031;
        default:
            return FALSE;
    }
}

/* Whether what a prop holds keeps it breakable: a key, or an object a tag
 * points at. Guns, ammo and other props it holds stay in it. */
static inline s32 portIndestructiblePropsHeldNeeded(s32 type, s32 tagged)
{
    return tagged || type == PROPDEF_KEY;
}

/* Whether objApplyDamage ignores damage to an object: its setup type and
 * model, whether a tag points at it, whether it holds something the mission
 * needs, whether it is a route blocker, and the item doing the damage. */
static inline s32 portIndestructiblePropsFor(s32 setting, s32 demo, s32 type, s32 model,
                                             s32 tagged, s32 holdsNeeded, s32 blocker, s32 item)
{
    s32 level;

    if (demo || setting == PORT_INDESTRUCTIBLE_PROPS_OFF) return FALSE;
    if (type != PROPDEF_PROP && type != PROPDEF_MONITOR && type != PROPDEF_MULTI_MONITOR
            && type != PROPDEF_RACK)
    {
        return FALSE;
    }
    if (tagged || holdsNeeded || blocker || item == ITEM_TANKSHELLS) return FALSE;
    level = portIndestructiblePropsModelLevel(model);
    return level != PORT_INDESTRUCTIBLE_PROPS_OFF && level <= setting;
}

/* Game side (port_indestructible_props.c). */
s32 portIndestructiblePropsOptionGet(const char *key, s32 *value);
s32 portIndestructiblePropsOptionSet(const char *key, s32 value);
/* propobj.c objApplyDamage: TRUE when the damage is to be ignored. */
struct ObjectRecord;
s32 portIndestructibleProp(struct ObjectRecord *obj, s32 item);

#endif
