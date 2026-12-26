/* ROM-free checks of the text renderer's extra characters (FORK-100), run by
 * scripts/port/test_text_extra.sh: the HUD font draws byte 0x7F as the
 * generated infinity sign, any font draws 0x1F as the thin group space, and
 * textMeasure moves exactly as textRender and textRenderOutlined do. A
 * synthetic font stands in for the ROM's: every glyph 6 texels wide, no
 * kerning. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ultra64.h>
s16 viGetX(void); /* fr.h's, which textrelated.c does not include */
s16 viGetY(void);
#include "../../src/game/textrelated.c"
#include "../../port/src/port_text_extra.c"

/* The game's assert macro only prints: make a failed check stop the test. */
void osSyncPrintf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    abort();
}
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "test_text_extra: %s:%d: %s\n", __FILE__, __LINE__, #cond); abort(); } } while (0)

s32 j_text_trigger;
s16 viGetX(void) { return 640; }
s16 viGetY(void) { return 480; }
struct jpncharpixels *langGetJpnCharPixels(s32 codepoint) { (void) codepoint; return NULL; }
uintptr_t osVirtualToPhysical(void *address) { return (uintptr_t) address; }
/* port_dyn.c (FORK-146): this test's list has room for all it draws. */
Gfx *portDynRoom(Gfx *gdl, const char *step)
{
    (void)step;
    return gdl;
}

Gfx *portRectPreciseTag(Gfx *gdl, f32 ulx, f32 uly, f32 lrx, f32 lry, s32 iulx, s32 iuly, s32 ilrx, s32 ilry)
{
    (void) ulx; (void) uly; (void) lrx; (void) lry; (void) iulx; (void) iuly; (void) ilrx; (void) ilry;
    return gdl;
}

/* hd_glyphs.cpp's registration, recorded */
static const unsigned char *hdPixels, *hdMask;
static int hdWidth, hdHeight, hdCalls;
void portHdGlyphRegister(const unsigned char *pixels, int width, int height, const unsigned char *hd)
{
    hdPixels = pixels;
    hdWidth = width;
    hdHeight = height;
    hdMask = hd;
    hdCalls++;
}

#define GLYPH_WIDTH 6
static struct font hudFont, bodyFont;
static u8 glyphPixels[8 * 8];
static Gfx displayList[4096];

static void makeFont(struct font *font)
{
    s32 i;

    memset(font, 0, sizeof(*font));
    for (i = 0; i < 94; i++)
    {
        font->chars[i].index = i;
        font->chars[i].baseline = 2;
        font->chars[i].height = 8;
        font->chars[i].width = GLYPH_WIDTH;
        font->chars[i].kerningindex = 0;
        font->chars[i].pixeldata = glyphPixels;
    }
}

static s32 measure(char *text, struct font *font)
{
    s32 height = 0, width = 0;

    textMeasure(&height, &width, text, font->chars, font, 0);
    return width;
}

/* The pen's move over `text` drawn plainly (outlined = 0) or outlined. */
static s32 drawnWidth(char *text, struct font *font, s32 outlined, Gfx **end)
{
    s32 x = 10, y = 20;
    Gfx *gdl = displayList;

    gdl = outlined ? textRenderOutlined(gdl, &x, &y, text, font->chars, font, 0xFFFFFFFF, 0x000000FF, 640, 480, 0, 0)
                   : textRender(gdl, &x, &y, text, font->chars, font, 0xFFFFFFFF, 640, 480, 0, 0);
    CHECK(gdl < displayList + sizeof(displayList) / sizeof(displayList[0]));
    if (end != NULL) *end = gdl;
    return x - 10;
}

/* Whether the display list from displayList to `end` loads `pixels`. */
static s32 loads(const Gfx *end, const void *pixels)
{
    const uintptr_t address = (uintptr_t) pixels;
    const u8 *p = (const u8 *) displayList, *stop = (const u8 *) end;

    for (; p + sizeof(address) <= stop; p++)
    {
        if (memcmp(p, &address, sizeof(address)) == 0) return 1;
    }
    return 0;
}

int main(void)
{
    char eight[] = "8";
    char infinity[] = { '8', PORT_TEXT_INFINITY, '8', '\0' };
    char infinityAlone[] = { PORT_TEXT_INFINITY, '\n', '\0' };
    char thin[] = { '2', PORT_TEXT_THIN_SPACE, '0', '0', '0', '\0' };
    char plain[] = "2000";
    char spaced[] = "2 000";
    const s32 glyph = 1 + GLYPH_WIDTH; /* a zero-kerning glyph: one texel of gap, then its width */
    struct fontchar *sign;
    Gfx *end;

    makeFont(&hudFont);
    makeFont(&bodyFont);
    ptrFontBankGothic = &hudFont;
    ptrFontBankGothicChars = hudFont.chars;

    /* Only the HUD font has the infinity sign, and only for byte 0x7F. */
    sign = portTextExtraGlyph(hudFont.chars, PORT_TEXT_INFINITY);
    CHECK(sign != NULL && sign->width == 13 && sign->height == 5 && sign->kerningindex == 0 && sign->index < 0x80);
    CHECK(portTextExtraGlyph(bodyFont.chars, PORT_TEXT_INFINITY) == NULL);
    CHECK(portTextExtraGlyph(hudFont.chars, '8') == NULL);
    CHECK(portTextExtraGlyph(hudFont.chars, PORT_TEXT_THIN_SPACE) == NULL);

    /* Measured: the sign takes its own width; the thin space two texels, not
     * the five of a space; the body font's 0x7F stays a space. */
    CHECK(measure(eight, &hudFont) == glyph);
    CHECK(measure(infinity, &hudFont) == glyph + (1 + 13) + glyph);
    CHECK(measure(infinityAlone, &hudFont) == 1 + 13);
    CHECK(measure(plain, &hudFont) == 4 * glyph);
    CHECK(measure(thin, &hudFont) == 4 * glyph + PORT_TEXT_THIN_SPACE_WIDTH);
    CHECK(measure(spaced, &hudFont) == 4 * glyph + 5);
    CHECK(measure(infinity, &bodyFont) == glyph + 5 + glyph);

    /* Drawn, plainly and outlined: the pen moves as measured, and the sign's
     * own bitmap is what the HUD font loads. */
    CHECK(drawnWidth(infinity, &hudFont, 0, &end) == measure(infinity, &hudFont));
    CHECK(loads(end, sign->pixeldata));
    CHECK(drawnWidth(infinity, &hudFont, 1, &end) == measure(infinity, &hudFont));
    CHECK(loads(end, sign->pixeldata));
    CHECK(drawnWidth(thin, &hudFont, 0, NULL) == measure(thin, &hudFont));
    CHECK(drawnWidth(thin, &hudFont, 1, NULL) == measure(thin, &hudFont));
    CHECK(drawnWidth(infinity, &bodyFont, 0, &end) == measure(infinity, &bodyFont));
    CHECK(!loads(end, sign->pixeldata));

    /* While the fonts load, the renderer is handed the sign's 8x mask, keyed
     * by the very pixels the HUD font loads, over the padded bitmap. */
    portTextExtraLoad();
    CHECK(hdCalls == 1 && hdPixels == sign->pixeldata && hdWidth == sign->width && hdHeight == sign->height);
    CHECK(hdMask == sPortTextInfinityHd);
    CHECK(PORT_TEXT_INFINITY_HD_WIDTH == 16 * 8 && PORT_TEXT_INFINITY_HD_HEIGHT == sign->height * 8);

    printf("test_text_extra: infinity sign, its HD mask and thin group space checked\n");
    return 0;
}
