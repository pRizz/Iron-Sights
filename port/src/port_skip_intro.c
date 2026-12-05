/* Skip Intro (FORK-121): the setting, and what the launch's legal screen does
 * with it. The rules are in port_skip_intro.h. */
#include <string.h>
#include "port_skip_intro.h"

static s32 skipIntroOn = PORT_SKIP_INTRO_DEFAULT;
static s32 skipIntroLegalDrawn = FALSE;

s32 portSkipIntroOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "skip_intro") != 0) return FALSE;
    *value = skipIntroOn;
    return TRUE;
}

s32 portSkipIntroOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "skip_intro") != 0) return FALSE;
    skipIntroOn = value != 0; /* read by the launch's legal screen: a change is for the next start */
    return TRUE;
}

void portSkipIntroLegalDrawn(void)
{
    skipIntroLegalDrawn = TRUE;
}

s32 portSkipIntroLeavesLegal(s32 firstPass, s32 timedOut, s32 pressed)
{
    if (!skipIntroOn || !firstPass) return FALSE;
    if (timedOut) return TRUE;
    return pressed && skipIntroLegalDrawn;
}
