/* HD Font's file reading (FORK-148, UPS-005 Task 3): port/src/port_fonts.c, port_font_check.inl.
 *
 * Fonts built here, one TrueType and one OpenType (CFF), fit the cart's letters; a letter a file
 * lacks leaves the cart's; and damaged copies of both are refused or drawn without reading outside
 * the file (run under AddressSanitizer). No font file is used unless paths are given:
 *   test_port_fonts [ROUNDS [FONT...]]   damages the named files as well. */
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../../port/src/port_fonts.c"

static char sRoot[200] = "/tmp/midas-fonts-XXXXXX";
static char sLog[512];

const char *portRootPath(const char *rel)
{
    static char out[2][600];
    static int k;

    k ^= 1;
    snprintf(out[k], sizeof(out[k]), "%s/%s", sRoot, rel);
    return out[k];
}

void portConLogf(const char *fmt, ...)
{
    __builtin_va_list ap;

    __builtin_va_start(ap, fmt);
    vsnprintf(sLog, sizeof(sLog), fmt, ap);
    __builtin_va_end(ap);
}

/* ---- a font, built ---- */
struct bytes { unsigned char d[200000]; uint32_t n; };

static void put(struct bytes *b, uint32_t v, int size)
{
    while (size-- > 0) b->d[b->n++] = (unsigned char) (v >> (8 * size));
}

static void putAt(struct bytes *b, uint32_t at, uint32_t v, int size)
{
    while (size-- > 0) b->d[at++] = (unsigned char) (v >> (8 * size));
}

#define LETTERS 94
#define MISSING ('Q' - 0x21)   /* the file has no Q */

static int letterWidth(int i) { return 300 + (i * 37) % 400; }

static void putCmap(struct bytes *b, int groups)
{
    int i;

    put(b, 0, 2); put(b, 1, 2); put(b, 3, 2); put(b, 1, 2); put(b, 12, 4);
    if (groups)
    {   /* format 12: before and after the missing letter */
        put(b, 12, 2); put(b, 0, 2); put(b, 16 + 24, 4); put(b, 0, 4); put(b, 2, 4);
        put(b, 0x21, 4); put(b, 0x21 + MISSING - 1, 4); put(b, 1, 4);
        put(b, 0x21 + MISSING + 1, 4); put(b, 0x7E, 4); put(b, MISSING + 2, 4);
        return;
    }
    put(b, 4, 2); put(b, 16 + 3 * 8, 2); put(b, 0, 2); put(b, 6, 2); put(b, 4, 2); put(b, 1, 2); put(b, 2, 2);
    put(b, 0x21 + MISSING - 1, 2); put(b, 0x7E, 2); put(b, 0xFFFF, 2); put(b, 0, 2);
    put(b, 0x21, 2); put(b, 0x21 + MISSING + 1, 2); put(b, 0xFFFF, 2);
    for (i = 0; i < 2; i++) put(b, (uint32_t) (1 - 0x21), 2);
    put(b, 1, 2);
    for (i = 0; i < 3; i++) put(b, 0, 2);
}

static uint32_t tableStart(struct bytes *b, int k, const char *tag)
{
    while (b->n & 3) put(b, 0, 1);
    memcpy(&b->d[12 + 16 * k], tag, 4);
    putAt(b, 12 + 16 * k + 8, b->n, 4);
    return b->n;
}

static void tableEnd(struct bytes *b, int k, uint32_t from) { putAt(b, 12 + 16 * k + 12, b->n - from, 4); }

static void putCommon(struct bytes *b, int groups)
{
    uint32_t at;
    int i;

    at = tableStart(b, 0, "cmap"); putCmap(b, groups); tableEnd(b, 0, at);
    at = tableStart(b, 1, "head"); for (i = 0; i < 25; i++) put(b, 0, 2); put(b, 1, 2); put(b, 0, 2); tableEnd(b, 1, at);
    at = tableStart(b, 2, "hhea"); for (i = 0; i < 17; i++) put(b, 0, 2); put(b, 1, 2); tableEnd(b, 2, at);
    at = tableStart(b, 3, "hmtx"); put(b, 500, 2); put(b, 0, 2); tableEnd(b, 3, at);
    at = tableStart(b, 4, "maxp"); put(b, 0x10000, 4); put(b, LETTERS + 1, 2); tableEnd(b, 4, at);
}

/* every letter a box with a curved side; the last one two others put together */
static void buildTrueType(struct bytes *b)
{
    uint32_t at, loca, glyf, ofs[LETTERS + 2];
    int i;

    memset(b, 0, sizeof(*b));
    put(b, 0x00010000, 4); put(b, 7, 2); b->n = 12 + 16 * 7;
    putCommon(b, 1);
    glyf = tableStart(b, 5, "glyf");
    for (i = 0; i <= LETTERS; i++)
    {
        const int w = letterWidth(i - 1);

        ofs[i] = b->n - glyf;
        if (i == 0) continue;
        if (i == LETTERS)
        {
            put(b, 0xFFFF, 2); put(b, 0, 2); put(b, 0, 2); put(b, 700, 2); put(b, 700, 2);
            put(b, 0x23, 2); put(b, 5, 2); put(b, 0, 2); put(b, 0, 2);
            put(b, 0x0B, 2); put(b, 6, 2); put(b, 100, 2); put(b, 0, 2); put(b, 0x2000, 2);
            continue;
        }
        put(b, 1, 2); put(b, 0, 2); put(b, 0, 2); put(b, w, 2); put(b, 700, 2);
        put(b, 4, 2); put(b, 0, 2);
        put(b, 1, 1); put(b, 1, 1); put(b, 0, 1); put(b, 1, 1); put(b, 1, 1);
        put(b, 0, 2); put(b, 0, 2); put(b, w, 2); put(b, 0, 2); put(b, (uint32_t) -w / 2, 2);
        put(b, 0, 2); put(b, 700, 2); put(b, 0, 2); put(b, (uint32_t) -350, 2); put(b, (uint32_t) -350, 2);
        while (b->n & 3) put(b, 0, 1);
    }
    ofs[LETTERS + 1] = b->n - glyf;
    tableEnd(b, 5, glyf);
    loca = at = tableStart(b, 6, "loca");
    for (i = 0; i <= LETTERS + 1; i++) put(b, ofs[i], 4);
    tableEnd(b, 6, at);
    (void) loca;
}

static void cffNumber(struct bytes *b, int v) { put(b, 28, 1); put(b, (uint32_t) v, 2); }

static void cffIndexHead(struct bytes *b, int count, uint32_t *offsets)
{
    put(b, (uint32_t) count, 2); put(b, 4, 1);
    *offsets = b->n;
    b->n += 4 * (uint32_t) (count + 1);
}

static void buildOpenType(struct bytes *b)
{
    uint32_t cff, offs, body, patch;
    int i;

    memset(b, 0, sizeof(*b));
    put(b, 0x4F54544F, 4); put(b, 6, 2); b->n = 12 + 16 * 6;
    putCommon(b, 0);
    cff = tableStart(b, 5, "CFF ");
    put(b, 0x01000404, 4);
    cffIndexHead(b, 1, &offs); putAt(b, offs, 1, 4); putAt(b, offs + 4, 2, 4); put(b, 'x', 1);
    cffIndexHead(b, 1, &offs); putAt(b, offs, 1, 4); putAt(b, offs + 4, 5, 4);
    put(b, 28, 1); patch = b->n; put(b, 0, 2); put(b, 17, 1);   /* CharStrings */
    put(b, 0, 2);   /* no strings */
    cffIndexHead(b, 1, &offs); putAt(b, offs, 1, 4); putAt(b, offs + 4, 2, 4); put(b, 11, 1);   /* one subroutine: return */
    putAt(b, patch, b->n - cff, 2);
    cffIndexHead(b, LETTERS + 1, &offs); body = b->n - 1;
    for (i = 0; i <= LETTERS; i++)
    {
        putAt(b, offs + 4 * (uint32_t) i, b->n - body, 4);
        if (i > 0)
        {
            cffNumber(b, 0); cffNumber(b, 0); put(b, 21, 1);
            cffNumber(b, letterWidth(i - 1)); cffNumber(b, 0);
            cffNumber(b, 0); cffNumber(b, 700);
            cffNumber(b, -letterWidth(i - 1)); cffNumber(b, 0); put(b, 5, 1);
        }
        put(b, 14, 1);
    }
    putAt(b, offs + 4 * (uint32_t) (LETTERS + 1), b->n - body, 4);
    tableEnd(b, 5, cff);
}

/* ---- the cart's letters ---- */
static struct fontchar sChars[LETTERS];

static void buildChars(void)
{
    static unsigned char ink[16 * 16];
    int i;

    memset(ink, 255, sizeof(ink));
    for (i = 0; i < LETTERS; i++)
    {
        sChars[i].index = i;
        sChars[i].baseline = 2;
        sChars[i].height = 14;
        sChars[i].width = 6 + letterWidth(i) * 8 / 700;
        sChars[i].pixeldata = ink;
    }
}

static void forget(void)
{
    int which, s, i;

    for (which = 0; which < PORT_FONT_COUNT; which++)
    {
        if (sFiles[which].state > 0) free(sFiles[which].info.data);
        memset(&sFiles[which], 0, sizeof(sFiles[which]));
    }
    for (s = 1; s <= sSetCount; s++)
    {
        for (i = 0; i < FONT_GLYPHS; i++)
        {
            free(sSets[s]->pic[i].a8);
            free(sSets[s]->pic[i].line);
        }
        free(sSets[s]);
        sSets[s] = NULL;
    }
    sSetCount = 0;
}

static void install(const char *name, const unsigned char *d, uint32_t n)
{
    char rel[300];
    FILE *f;

    snprintf(rel, sizeof(rel), FONT_DIR "/%s", name);
    f = fopen(portRootPath(rel), "wb");
    assert(f != NULL && fwrite(d, 1, n, f) == n);
    fclose(f);
}

static void checkWhole(const char *what, struct bytes *b)
{
    int set, cw, ch, i;

    forget();
    install("My Zurich Bold.ttf", b->d, b->n);
    set = portFontFit(PORT_FONT_ZURICH, sChars);
    if (set < 1) printf("%s: %s", what, sLog);
    assert(set >= 1);
    assert(portFontFit(PORT_FONT_ZURICH, sChars) == set);   /* the next level: the same set */
    assert(portFontFit(PORT_FONT_GOTHIC, sChars) == 0);     /* no such file */
    for (i = 0; i < LETTERS; i++)
    {
        assert(portFontHas(set, 0x21 + i) == (i != MISSING));
        assert(portFontHas(set, (0x21 + i) | PORT_FONT_OUTLINE) == (i != MISSING));
    }
    {   /* inside the letter there is ink; the margin's edge is clear; the outline is larger */
        const unsigned char *a = portFontGlyph(set, 'A', &cw, &ch), *o = portFontGlyph(set, 'A' | PORT_FONT_OUTLINE, &cw, &ch);
        const int w = (cw + 2 * PORT_FONT_PAD) * PORT_FONT_SCALE, h = (ch + 2 * PORT_FONT_PAD) * PORT_FONT_SCALE;
        long na = 0, no = 0;

        assert(cw == sChars['A' - 0x21].width && ch == 14);
        for (i = 0; i < w * h; i++)
        {
            na += a[i] > 128;
            no += o[i] > 128;
            assert(o[i] >= a[i]);
            if (i < w || i >= w * (h - 1) || i % w == 0 || i % w == w - 1) assert(a[i] == 0 && o[i] == 0);
        }
        assert(na > w * h / 5 && no > na);
    }
    printf("test_port_fonts: %s: 93 letters drawn, the missing one left to the cart\n", what);
}

static uint32_t sSeed = 1;
static uint32_t roll(uint32_t n) { sSeed = sSeed * 1664525u + 1013904223u; return (uint32_t) (((uint64_t) (sSeed >> 4) * n) >> 28); }

/* what portFontFit asks the library, without the slow outline */
static int readAll(unsigned char *d, uint32_t n)
{
    stbtt_fontinfo f;
    int start, i, x0, y0, x1, y1, drawn = 0;
    unsigned char *px;

    sFontSize = n;
    start = fontFileCheck(d, n);
    if (start < 0 || !stbtt_InitFont(&f, d, start)) return -1;
    for (i = 0; i < FONT_GLYPHS; i++)
    {
        const int g = fontGlyphIndex(&f, n, 0x21 + i);

        if (g == 0 || !stbtt_GetGlyphBox(&f, g, &x0, &y0, &x1, &y1)) continue;
        px = calloc(64 * 64, 1);
        stbtt_MakeGlyphBitmapSubpixel(&f, px, 64, 64, 64, 0.04f, 0.04f, 0.5f, 0.5f, g);
        free(px);
        drawn++;
    }
    return drawn;
}

static void damage(const char *what, const unsigned char *whole, uint32_t n, int rounds)
{
    static const uint32_t bad[] = { 0, 1, 0x7F, 0x80, 0xFF, 0x7FFF, 0x8000, 0xFFFF, 0x7FFFFFFF, 0x80000000u, 0xFFFFFFFFu, 0xFFFFFFFEu };
    int k, refused = 0, some = 0;

    for (k = 0; k < rounds; k++)
    {
        uint32_t size = n, m = 1 + roll(4);
        unsigned char *d;

        if (roll(8) == 0) size = roll(n);   /* cut short */
        d = calloc((size_t) size + FONT_SLACK, 1);
        assert(d != NULL);
        memcpy(d, whole, size);
        while (m-- > 0 && size > 8)
        {   /* half the time where the tables are listed and the first of them lie */
            const uint32_t at = roll(roll(2) ? size - 4 : (size > 700 ? 700 : size - 4)), v = bad[roll(12)], w = 1u << roll(3);
            uint32_t i;

            for (i = 0; i < w; i++) d[at + i] = (unsigned char) (roll(2) ? v >> (8 * (w - 1 - i)) : roll(256));
        }
        alarm(20);
        if (readAll(d, size) < 0) refused++; else some++;
        alarm(0);
        free(d);
    }
    printf("test_port_fonts: %s: %d damaged copies: %d refused, %d read safely\n", what, rounds, refused, some);
}

int main(int argc, char **argv)
{
    static struct bytes tt, ot;
    const int rounds = argc > 1 ? atoi(argv[1]) : 2000;
    int k;

    assert(mkdtemp(sRoot) != NULL);
    for (k = 0; k < 4; k++)
    {
        static const char *const dirs[] = { "Data", "Data/Textures", "Data/Textures/Base", FONT_DIR };
        mkdir(portRootPath(dirs[k]), 0755);
    }
    buildChars();
    buildTrueType(&tt);
    buildOpenType(&ot);
    checkWhole("TrueType", &tt);
    checkWhole("OpenType", &ot);
    {   /* a letter made of itself, and a file that is no font: no crash, the cart's letters */
        struct bytes *self = malloc(sizeof(*self));

        *self = tt;
        for (k = 0; k + 4 < (int) self->n; k++)
        {
            if (self->d[k] == 0x00 && self->d[k + 1] == 0x23 && self->d[k + 2] == 0 && self->d[k + 3] == 5) self->d[k + 3] = LETTERS;
        }
        forget();
        install("My Zurich Bold.ttf", self->d, self->n);
        k = portFontFit(PORT_FONT_ZURICH, sChars);
        assert(k >= 1 && !portFontHas(k, 0x7E) && portFontHas(k, 'A'));
        forget();
        install("My Zurich Bold.ttf", (const unsigned char *) "this is not a font, but it is long enough to be read", 52);
        assert(portFontFit(PORT_FONT_ZURICH, sChars) == 0 && strstr(sLog, "is not a TrueType") != NULL);
        free(self);
    }
    damage("TrueType", tt.d, tt.n, rounds);
    damage("OpenType", ot.d, ot.n, rounds);
    for (k = 2; k < argc; k++)
    {
        FILE *f = fopen(argv[k], "rb");
        unsigned char *d = calloc(FONT_MAXFILE + FONT_SLACK, 1);
        uint32_t n;

        assert(f != NULL && d != NULL);
        n = (uint32_t) fread(d, 1, FONT_MAXFILE, f);
        fclose(f);
        printf("test_port_fonts: %s: %d of 94 letters read\n", argv[k], readAll(d, n));
        damage(argv[k], d, n, rounds);
        free(d);
    }
    forget();
    {
        char cmd[300];
        snprintf(cmd, sizeof(cmd), "rm -r '%s'", sRoot);
        assert(system(cmd) == 0);
    }
    return 0;
}
