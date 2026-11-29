/* Number Format (FORK-100): the setting, the pure formatting rules and the
 * gunfire.c hooks. The rules are in port_number_format.h. */
#include <string.h>
#include <str.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "game/cheat.h"
#include "port_number_format.h"
#include "port_number_locale.h"
#include "port_text_extra.h"

void portNumberStyleDefault(struct PortNumberStyle *out)
{
    out->separator = ',';
    out->group = 3;
    out->group2 = 3;
}

char portNumberSeparatorByte(const char *utf8)
{
    static const struct { const char *utf8; char byte; } map[] = {
        { ",", ',' },
        { ".", '.' },
        { "'", '\'' },
        { "\xE2\x80\x99", '\'' },             /* ’ (Swiss German) */
        { " ", PORT_TEXT_THIN_SPACE },
        { "\xC2\xA0", PORT_TEXT_THIN_SPACE }, /* no-break space */
        { "\xE2\x80\xAF", PORT_TEXT_THIN_SPACE }, /* narrow no-break space (French) */
        { "\xE2\x80\x89", PORT_TEXT_THIN_SPACE }, /* thin space */
        { "\xD9\xAC", ',' },                  /* Arabic thousands separator */
    };
    size_t i;

    if (utf8 == NULL || utf8[0] == '\0')
    {
        return 0;
    }
    for (i = 0; i < sizeof(map) / sizeof(map[0]); i++)
    {
        if (strcmp(utf8, map[i].utf8) == 0)
        {
            return map[i].byte;
        }
    }
    return ','; /* a separator the fonts cannot draw: the comma, still grouped */
}

void portNumberStyleFor(s32 setting, const struct PortNumberStyle *system, struct PortNumberStyle *out)
{
    portNumberStyleDefault(out);
    switch (setting)
    {
        case PORT_NUMBER_FORMAT_SYSTEM:
            if (system != NULL)
            {
                *out = *system;
            }
            break;
        case PORT_NUMBER_FORMAT_PERIOD:     out->separator = '.'; break;
        case PORT_NUMBER_FORMAT_SPACE:      out->separator = PORT_TEXT_THIN_SPACE; break;
        case PORT_NUMBER_FORMAT_APOSTROPHE: out->separator = '\''; break;
        case PORT_NUMBER_FORMAT_NONE:       out->separator = 0; break;
        default:                            break; /* the comma */
    }
}

size_t portNumberFormatWith(char *out, size_t size, s32 value, const struct PortNumberStyle *style)
{
    char digits[12];
    char text[PORT_HUD_COUNT_TEXT_MAX];
    size_t count = 0, len = 0, i;
    u32 magnitude = value < 0 ? 0u - (u32) value : (u32) value;
    const s32 group = (style != NULL && style->group > 0) ? style->group : 3;
    const s32 group2 = (style != NULL && style->group2 > 0) ? style->group2 : group;
    const char separator = style != NULL ? style->separator : 0;
    s32 next = group;

    if (size == 0)
    {
        return 0;
    }
    do
    {
        digits[count++] = (char) ('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude != 0 && count < sizeof(digits));

    /* digits[] holds the units first; write the text backwards from them. */
    for (i = 0; i < count; i++)
    {
        if (separator != 0 && (s32) i == next)
        {
            text[len++] = separator;
            next += group2;
        }
        text[len++] = digits[i];
    }
    if (value < 0)
    {
        text[len++] = '-';
    }
    for (i = 0; i < len && i < size - 1; i++)
    {
        out[i] = text[len - 1 - i]; /* most significant first; a short buffer keeps the leading digits */
    }
    out[i] = '\0';
    return i;
}

size_t portHudCountTextWith(char *out, size_t size, s32 value, const struct PortNumberStyle *style)
{
    const char *fixed = NULL;
    char infinity[2] = { (char) PORT_TEXT_INFINITY, '\0' };
    size_t len;

    if (value == PORT_HUD_COUNT_INFINITE)
    {
        fixed = infinity;
    }
    else if (value > PORT_HUD_COUNT_LIMIT)
    {
        fixed = PORT_HUD_COUNT_CAPPED_TEXT;
    }
    if (fixed == NULL)
    {
        return portNumberFormatWith(out, size, value, style);
    }
    if (size == 0)
    {
        return 0;
    }
    len = strlen(fixed);
    if (len >= size)
    {
        len = size - 1;
    }
    memcpy(out, fixed, len);
    out[len] = '\0';
    return len;
}

/* ---- game side ---------------------------------------------------------- */

static s32 numberFormat = PORT_NUMBER_FORMAT_DEFAULT;
static s32 systemRead;
static struct PortNumberStyle systemStyle;
static struct PortNumberStyle currentStyle;

static void numberFormatApply(void)
{
    portNumberStyleFor(numberFormat, &systemStyle, &currentStyle);
}

void portNumberFormatInit(void)
{
    char separator[16];
    int group = 3, group2 = 3;

    if (systemRead)
    {
        return;
    }
    systemRead = 1;
    portNumberStyleDefault(&systemStyle);
    separator[0] = '\0';
    if (portNumberLocaleProbe(separator, sizeof(separator), &group, &group2))
    {
        systemStyle.separator = portNumberSeparatorByte(separator);
        systemStyle.group = (group > 0 && group < 10) ? group : 3;
        systemStyle.group2 = (group2 > 0 && group2 < 10) ? group2 : systemStyle.group;
    }
    numberFormatApply();
}

s32 portNumberFormatOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "number_format") != 0) return FALSE;
    *value = numberFormat;
    return TRUE;
}

s32 portNumberFormatOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "number_format") != 0) return FALSE;
    numberFormat = (value >= 0 && value < PORT_NUMBER_FORMAT_COUNT) ? value : PORT_NUMBER_FORMAT_DEFAULT;
    numberFormatApply();
    return TRUE;
}

const struct PortNumberStyle *portNumberStyleCurrent(void)
{
    portNumberFormatInit();
    return &currentStyle;
}

size_t portHudCountText(char *out, size_t size, s32 value)
{
    return portHudCountTextWith(out, size, value, portNumberStyleCurrent());
}

s32 portHudReserveCount(s32 reserve)
{
    return cheatIsActive(CHEAT_INFINITE_AMMO) ? PORT_HUD_COUNT_INFINITE : reserve;
}
