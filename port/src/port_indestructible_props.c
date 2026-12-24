/* Indestructible Props (FORK-141): the setting and the objApplyDamage hook.
 * The rules are in port_indestructible_props.h. */
#include <string.h>
#include <str.h>
#include <bondtypes.h>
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

s32 portIndestructibleProp(struct ObjectRecord *obj, s32 item)
{
    if (indestructibleProps == PORT_INDESTRUCTIBLE_PROPS_OFF || obj == NULL)
    {
        return FALSE;
    }
    return portIndestructiblePropsFor(indestructibleProps, get_is_ramrom_flag() != 0, obj->type,
                                      obj->obj, (obj->runtime_bitflags & RUNTIMEBITFLAG_TAGGED) != 0,
                                      obj->prop != NULL && obj->prop->child != NULL, item);
}
