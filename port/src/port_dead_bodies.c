/* Visual Dead Bodies Kept (FORK-114): the two settings. The rules are in
 * port_dead_bodies.h; the game hooks in port_dead_bodies_game.c. */
#include <string.h>
#include <str.h>
#include "port_dead_bodies.h"

/* No harness compiles for the browser, so its default is held here. */
#ifdef __EMSCRIPTEN__
_Static_assert(PORT_DEAD_BODIES_DEFAULT == PORT_DEAD_BODIES_ORIGINAL, "the browser build starts at Original");
#endif

static s32 deadBodiesKept = PORT_DEAD_BODIES_DEFAULT;
static s32 deadBodiesShootable = PORT_DEAD_BODIES_SHOOTABLE_DEFAULT;

s32 portDeadBodiesOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "dead_bodies_kept") == 0) { *value = deadBodiesKept; return TRUE; }
    if (strcmp(key, "dead_bodies_shootable") == 0) { *value = deadBodiesShootable; return TRUE; }
    return FALSE;
}

s32 portDeadBodiesOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "dead_bodies_kept") == 0) { deadBodiesKept = portDeadBodiesClamp(value); return TRUE; }
    if (strcmp(key, "dead_bodies_shootable") == 0) { deadBodiesShootable = value != 0; return TRUE; }
    return FALSE;
}

s32 portDeadBodiesSetting(void)
{
    return deadBodiesKept;
}

s32 portDeadBodiesShootableSetting(void)
{
    return deadBodiesShootable;
}
