/* The difficulty page's line of fork settings (port_mission_options_line.h):
 * the text size its two rows share, and their measuring and drawing at it. */
#include <ultra64.h>
#include <bondconstants.h>
#include <fr.h>
#include "game/textrelated.h"
#include "game/front.h"
#include "port_mission_options_line.h"

static s32 fullWidth(const char *text)
{
    s32 height = 0, width = 0;
    textMeasure(&height, &width, (char *)text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    return width;
}

f32 portMissionOptionsLineScale(void)
{
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold) return 1.0f;
    return portMissionOptionsLineFit(fullWidth(PORT_OPTIONS_LINE_LEFT_WIDEST), fullWidth(PORT_OPTIONS_LINE_RIGHT_WIDEST));
}

s32 portMissionOptionsLineWidth(const char *text)
{
    s32 width;
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold) return 0;
    /* textMeasure follows the text scale, as the drawing does */
    portTextScale(portMissionOptionsLineScale());
    width = fullWidth(text);
    portTextScale(1.0f);
    return width;
}

Gfx *portMissionOptionsLineText(Gfx *dl, s32 *x, const char *text, u32 color)
{
    s32 y = PORT_OPTIONS_LINE_Y;
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold) return dl;
    portTextScale(portMissionOptionsLineScale());
    dl = microcode_constructor(dl);
    dl = frontPrintText(dl, x, &y, (s8 *)text, ptrFontZurichBoldChars, ptrFontZurichBold,
        color, viGetX(), viGetY(), 0, 0);
    portTextScale(1.0f);
    return dl;
}
