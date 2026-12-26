/* Indestructible Props (FORK-141): the setting and the objApplyDamage hook.
 * The rules are in port_indestructible_props.h. */
#include <string.h>
#include <str.h>
#include <bondtypes.h>
#include "boss.h"
#include "port_indestructible_props.h"

extern s32 get_is_ramrom_flag(void);

static s32 indestructibleProps = PORT_INDESTRUCTIBLE_PROPS_OFF;

s32 portIndestructiblePropsOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "indestructible_props") != 0) return FALSE;
    *value = indestructibleProps;
    return TRUE;
}

s32 portIndestructiblePropsOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "indestructible_props") != 0) return FALSE;
    indestructibleProps = portIndestructiblePropsClamp(value);
    return TRUE;
}

/* Whether a held prop is an object record: explosions, smoke and characters
 * hang on the same lists and are none. */
static s32 indestructibleHeldIsObject(const struct PropRecord *held)
{
    return held->obj != NULL
        && (held->type == PROP_TYPE_OBJ || held->type == PROP_TYPE_WEAPON || held->type == PROP_TYPE_DOOR);
}

/* Whether anything a prop holds, however deep, is something the mission
 * needs (a key, or an object a tag points at). The newest child is
 * prop->child and the ones before it follow by prev (chrpropReparent). */
static s32 indestructibleHoldsNeeded(const struct PropRecord *prop)
{
    const struct PropRecord *held;

    for (held = prop->child; held != NULL; held = held->prev)
    {
        if (indestructibleHeldIsObject(held)
                && portIndestructiblePropsHeldNeeded(held->obj->type,
                                                     (held->obj->runtime_bitflags & RUNTIMEBITFLAG_TAGGED) != 0))
        {
            return TRUE;
        }
        if (indestructibleHoldsNeeded(held)) return TRUE;
    }
    return FALSE;
}

s32 portIndestructibleProp(struct ObjectRecord *obj, s32 item)
{
    if (indestructibleProps == PORT_INDESTRUCTIBLE_PROPS_OFF || obj == NULL)
    {
        return FALSE;
    }
    return portIndestructiblePropsFor(indestructibleProps, get_is_ramrom_flag() != 0, obj->type,
                                      obj->obj, (obj->runtime_bitflags & RUNTIMEBITFLAG_TAGGED) != 0,
                                      obj->prop != NULL && indestructibleHoldsNeeded(obj->prop),
                                      portIndestructiblePropsRouteBlocker(bossGetStageNum(), obj->pad), item);
}
