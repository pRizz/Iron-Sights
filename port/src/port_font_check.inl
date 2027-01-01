/* FORK-148 (UPS-005 Task 3): refuses a font file that would make stb_truetype
 * read outside it. Included by port_fonts.c after stb_truetype.h.
 *
 * The library follows a file's own offsets and counts unchecked, so a damaged
 * file could crash the game. Its counts of 16 bits cannot take it further than
 * FONT_SLACK past a table, which port_fonts.c leaves clear after the file;
 * what is left to check is every 32-bit offset and count, that contours count
 * upwards, and how far composite letters nest. The outlines of an OpenType
 * (CFF) file are read through the library's bounded buffers, which
 * STBTT_cff_size ties to the file's end. */
#define FONT_SLACK    (1024 * 1024)
#define FONT_PARTS    128   /* parts of one letter, over all its nesting */
#define FONT_NESTING  8

static uint32_t fontU16(const unsigned char *p) { return ((uint32_t) p[0] << 8) | p[1]; }
static uint32_t fontU32(const unsigned char *p) { return (fontU16(p) << 16) | fontU16(p + 2); }

/* the first table of this name, as stbtt__find_table finds it; 0 = none, or not all in the file */
static uint32_t fontTable(const unsigned char *d, uint32_t size, uint32_t start, const char *tag, uint32_t least)
{
    const uint32_t n = fontU16(d + start + 4);
    uint32_t i;

    for (i = 0; i < n; i++)
    {
        const unsigned char *rec = d + start + 12 + 16 * i;

        if (memcmp(rec, tag, 4) == 0)
        {
            const uint32_t at = fontU32(rec + 8);

            return (at < size && size - at >= least) ? at : 0;
        }
    }
    return 0;
}

static int fontMapOk(const unsigned char *d, uint32_t size, uint32_t cmap)
{
    const uint32_t n = fontU16(d + cmap + 2);
    uint32_t i;

    if ((uint64_t) cmap + 4 + 8 * (uint64_t) n > size)
    {
        return 0;
    }
    for (i = 0; i < n; i++)
    {
        const uint32_t ofs = fontU32(d + cmap + 4 + 8 * i + 4);
        const uint64_t at = (uint64_t) cmap + ofs;

        if (at + 16 > size)
        {
            return 0;
        }
        if (fontU16(d + at) == 12 || fontU16(d + at) == 13)
        {
            if (at + 16 + 12 * (uint64_t) fontU32(d + at + 12) > size)
            {
                return 0;
            }
        }
    }
    return 1;
}

/* before stbtt_InitFont: where the font starts in the file, -1 = refuse it */
static int fontFileCheck(unsigned char *d, uint32_t size)
{
    int start;
    uint32_t cmap, maxp, loca, head, entry;

    if (size < 12 + 16)
    {
        return -1;
    }
    start = stbtt_GetFontOffsetForIndex(d, 0);
    if (start < 0 || (uint32_t) start > size - 12
        || (uint64_t) start + 12 + 16 * (uint64_t) fontU16(d + start + 4) > size)
    {
        return -1;
    }
    cmap = fontTable(d, size, (uint32_t) start, "cmap", 4);
    head = fontTable(d, size, (uint32_t) start, "head", 54);
    maxp = fontTable(d, size, (uint32_t) start, "maxp", 6);
    if (cmap == 0 || head == 0 || maxp == 0 || !fontMapOk(d, size, cmap)
        || fontTable(d, size, (uint32_t) start, "hhea", 36) == 0
        || fontTable(d, size, (uint32_t) start, "hmtx", 4) == 0)
    {
        return -1;
    }
    if (stbtt__find_table(d, (stbtt_uint32) start, "glyf") == 0)
    {
        return fontTable(d, size, (uint32_t) start, "CFF ", 4) != 0 ? start : -1;
    }
    entry = (fontU16(d + head + 50) == 0) ? 2 : 4;
    loca = fontTable(d, size, (uint32_t) start, "loca", entry * (fontU16(d + maxp + 4) + 1));
    return (loca != 0 && fontTable(d, size, (uint32_t) start, "glyf", 12) != 0) ? start : -1;
}

/* a TrueType letter and its parts: *parts counts every one drawn */
static int fontOutlineOk(const stbtt_fontinfo *f, uint32_t size, int glyph, int nesting, int *parts)
{
    const unsigned char *p;
    uint32_t at, base, flags;
    int contours, i, last = -1;

    if (++*parts > FONT_PARTS || nesting > FONT_NESTING)
    {
        return 0;
    }
    if (glyph >= f->numGlyphs || f->indexToLocFormat >= 2)
    {
        return 1;   /* the library draws nothing */
    }
    base = (uint32_t) f->glyf;
    p = f->data + f->loca + (size_t) glyph * (f->indexToLocFormat == 0 ? 2 : 4);
    at = (f->indexToLocFormat == 0) ? fontU16(p) * 2 : fontU32(p);
    if (at == ((f->indexToLocFormat == 0) ? fontU16(p + 2) * 2 : fontU32(p + 4)))
    {
        return 1;   /* an empty letter */
    }
    if ((uint64_t) base + at + 12 > size)
    {
        return 0;
    }
    p = f->data + base + at;
    contours = (int16_t) fontU16(p);
    p += 10;
    for (i = 0; i < contours; i++, p += 2)
    {
        if ((int) fontU16(p) <= last)
        {
            return 0;
        }
        last = (int) fontU16(p);
    }
    if (contours >= 0)
    {
        return 1;
    }
    do
    {
        flags = fontU16(p);
        if (!fontOutlineOk(f, size, (int) fontU16(p + 2), nesting + 1, parts))
        {
            return 0;
        }
        p += 4;
        if (flags & 2)
        {
            p += (flags & 1) ? 4 : 2;
        }
        p += (flags & 8) ? 2 : (flags & 0x40) ? 4 : (flags & 0x80) ? 8 : 0;
    } while (flags & 0x20);
    return 1;
}

/* the letter's number in the file; 0 = not there, or not one that can be drawn safely */
static int fontGlyphIndex(const stbtt_fontinfo *f, uint32_t size, int ch)
{
    const int glyph = stbtt_FindGlyphIndex(f, ch);
    int parts = 0;

    if (glyph <= 0 || glyph >= f->numGlyphs)
    {
        return 0;
    }
    return (f->glyf == 0 || fontOutlineOk(f, size, glyph, 0, &parts)) ? glyph : 0;
}
