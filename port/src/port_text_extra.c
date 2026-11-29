/* Extra text characters (FORK-100): the HUD font's infinity sign. The rules
 * are in port_text_extra.h. */
#include <stddef.h>
#include "port_text_extra.h"

#include "port_text_infinity.inc"

extern struct fontchar *ptrFontBankGothicChars;
/* hd_glyphs.cpp in renderer builds, a weak no-op in libultra_shim.c otherwise */
extern void portHdGlyphRegister(const unsigned char *pixels, int width, int height, const unsigned char *hd);

/* Sits on the small capitals' baseline row (Bank Gothic's k: 3, plus its
 * faint top row) and kerns in the digits' class (0). index stays below 0x80,
 * so textRenderGlyph loads it as an I8 bitmap like the ROM glyphs. */
static struct fontchar sPortTextInfinity = {
    PORT_TEXT_INFINITY, 4, PORT_TEXT_INFINITY_HEIGHT, PORT_TEXT_INFINITY_WIDTH, 0, sPortTextInfinityPixels,
};

struct fontchar *portTextExtraGlyph(const struct fontchar *chars, s32 ch)
{
    if (ch != PORT_TEXT_INFINITY || chars == NULL || chars != ptrFontBankGothicChars)
    {
        return NULL;
    }
    return &sPortTextInfinity;
}

void portTextExtraLoad(void)
{
    portHdGlyphRegister(sPortTextInfinityPixels, PORT_TEXT_INFINITY_WIDTH, PORT_TEXT_INFINITY_HEIGHT,
                        sPortTextInfinityHd);
}
