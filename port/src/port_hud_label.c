/* The size of a HUD label (portHudLabel, port_hud.c) at a scale, for callers
 * that centre one: Debug Aim Assist Cone's ring labels (FORK-109) and Enemy
 * Boxes' distances (FORK-110). */
#include <string.h>
#include <str.h>
#include <ultra64.h>
#include "game/textrelated.h"
#include "port_hud.h"

/* Zero each way before the HUD's font is loaded. textMeasure adds a line's
 * height only at a newline. */
void portHudLabelSize(const char *text, f32 scale, s32 *width, s32 *height)
{
    char line[64];

    *width = *height = 0;
    if (ptrFontBankGothicChars == NULL || ptrFontBankGothic == NULL) return;
    strncpy(line, text, sizeof(line) - 2);
    line[sizeof(line) - 2] = '\0';
    strcat(line, "\n");
    portTextScale(scale);
    textMeasure(height, width, line, ptrFontBankGothicChars, ptrFontBankGothic, 0);
    portTextScale(1.0f);
}
