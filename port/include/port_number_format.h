/* Number Format (FORK-100): how the HUD and watch ammo counters group digits,
 * and how they show very large and infinite reserves.
 *
 * The inherited counters print a plain number ("%d"). The fork prints it in
 * the player's style: System (the default) follows the operating system's
 * region (port_number_locale.h), read once at load; the other choices name a
 * separator. The ROM fonts have only ASCII, so a region's separator is drawn
 * with the nearest glyph: a comma, a period, an apostrophe (for the Swiss ’
 * too), or for a space of any width (French, Nordic and others) the thin
 * group space of port_text_extra.h, since the game's own space would split
 * the number. A region whose digits are not Latin (Arabic-Indic, Devanagari)
 * keeps Latin digits with its separator; the fonts have no others.
 *
 * Above PORT_HUD_COUNT_LIMIT a counter reads "7k+", so the longest counter is
 * "7,000"; the Infinite Ammo cheat's reserve reads as the infinity sign. */
#ifndef PORT_NUMBER_FORMAT_H
#define PORT_NUMBER_FORMAT_H

#include <stddef.h>
#include <ultra64.h>

enum {
    PORT_NUMBER_FORMAT_SYSTEM = 0,     /* midas.ini number_format=0 */
    PORT_NUMBER_FORMAT_COMMA,          /* 1,000 */
    PORT_NUMBER_FORMAT_PERIOD,         /* 1.000 */
    PORT_NUMBER_FORMAT_SPACE,          /* 1 000, with the thin group space */
    PORT_NUMBER_FORMAT_APOSTROPHE,     /* 1'000 */
    PORT_NUMBER_FORMAT_NONE,           /* 1000 */
    PORT_NUMBER_FORMAT_COUNT
};
#define PORT_NUMBER_FORMAT_DEFAULT PORT_NUMBER_FORMAT_SYSTEM

/* A counter above this reads PORT_HUD_COUNT_CAPPED_TEXT. */
#define PORT_HUD_COUNT_LIMIT 7000
#define PORT_HUD_COUNT_CAPPED_TEXT "7k+"
/* The value an ammo counter passes for the Infinite Ammo cheat's reserve. */
#define PORT_HUD_COUNT_INFINITE ((s32) (-2147483647 - 1))
/* Room for any counter's text and its terminator. */
#define PORT_HUD_COUNT_TEXT_MAX 32

struct PortNumberStyle {
    char separator;   /* the byte between groups; 0 = none */
    s32 group;        /* digits in the group nearest the units */
    s32 group2;       /* digits in each group after it */
};

/* The style the comma choice and an unreadable region give: 1,000,000. */
void portNumberStyleDefault(struct PortNumberStyle *out);
/* The byte that draws a region's UTF-8 separator `utf8` ("" draws none). */
char portNumberSeparatorByte(const char *utf8);
/* The style of setting `setting`, given the system's style for System. */
void portNumberStyleFor(s32 setting, const struct PortNumberStyle *system, struct PortNumberStyle *out);
/* `value` grouped in `style`, terminated; returns its length. */
size_t portNumberFormatWith(char *out, size_t size, s32 value, const struct PortNumberStyle *style);
/* A HUD counter's text: `value` in `style`, PORT_HUD_COUNT_CAPPED_TEXT above
 * the limit, or the infinity sign for PORT_HUD_COUNT_INFINITE. */
size_t portHudCountTextWith(char *out, size_t size, s32 value, const struct PortNumberStyle *style);

/* Game side (port_number_format.c). */
s32 portNumberFormatOptionGet(const char *key, s32 *value);
s32 portNumberFormatOptionSet(const char *key, s32 value);
/* Reads the system's style; textrelated.c load_font_tables calls it, so the
 * region is read while loading, never during play. Later calls do nothing. */
void portNumberFormatInit(void);
/* The current setting's style. */
const struct PortNumberStyle *portNumberStyleCurrent(void);
/* gunfire.c gunDrawHudInteger: a HUD counter's text in the current style. */
size_t portHudCountText(char *out, size_t size, s32 value);
/* gunfire.c: the reserve an ammo counter shows, PORT_HUD_COUNT_INFINITE
 * while the Infinite Ammo cheat is on. */
s32 portHudReserveCount(s32 reserve);

#endif
