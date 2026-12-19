/* FORK-131: the ROM setup window's logic and its copy into Data, without
 * SDL, a window or a ROM (scripts/port/test_rom_setup.sh). Run with a
 * scratch folder as its one argument. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define SEP "\\"
#else
#define SEP "/"
#endif

#include "port_rom_setup.h"

static int sFailures;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "test_rom_setup: line %d: %s\n", __LINE__, #condition); \
            sFailures++; \
        } \
    } while (0)

static void writeFile(const char *path, const char *bytes, size_t count)
{
    FILE *f = fopen(path, "wb");

    if (f == NULL || fwrite(bytes, 1, count, f) != count) {
        fprintf(stderr, "test_rom_setup: cannot write %s\n", path);
        exit(2);
    }
    fclose(f);
}

static size_t readFile(const char *path, char *bytes, size_t room)
{
    FILE *f = fopen(path, "rb");
    size_t got;

    if (f == NULL) {
        return (size_t) -1;
    }
    got = fread(bytes, 1, room, f);
    fclose(f);
    return got;
}

static void makeDir(const char *path)
{
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

/* ==== why a file was refused =========================================== */

static void testClassifiesArchives(void)
{
    static const unsigned char zip[] = {0x50, 0x4B, 0x03, 0x04, 0x14};
    static const unsigned char sevenZip[] = {0x37, 0x7A, 0xBC, 0xAF};
    static const unsigned char rar[] = {0x52, 0x61, 0x72, 0x21};
    static const unsigned char gzip[] = {0x1F, 0x8B, 0x08, 0x00};

    CHECK(portRomSetupClassifyHead(zip, sizeof(zip)) == PORT_ROM_REFUSAL_ARCHIVE);
    CHECK(portRomSetupClassifyHead(sevenZip, sizeof(sevenZip)) == PORT_ROM_REFUSAL_ARCHIVE);
    CHECK(portRomSetupClassifyHead(rar, sizeof(rar)) == PORT_ROM_REFUSAL_ARCHIVE);
    CHECK(portRomSetupClassifyHead(gzip, sizeof(gzip)) == PORT_ROM_REFUSAL_ARCHIVE);
    /* gzip's two bytes are enough */
    CHECK(portRomSetupClassifyHead(gzip, 2) == PORT_ROM_REFUSAL_ARCHIVE);
}

static void testClassifiesCartsInEveryByteOrder(void)
{
    static const unsigned char z64[] = {0x80, 0x37, 0x12, 0x40};
    static const unsigned char v64[] = {0x37, 0x80, 0x40, 0x12};
    static const unsigned char n64[] = {0x40, 0x12, 0x37, 0x80};

    /* the loader refused it, so an N64 image is another cart or a bad dump */
    CHECK(portRomSetupClassifyHead(z64, 4) == PORT_ROM_REFUSAL_WRONG_CART);
    CHECK(portRomSetupClassifyHead(v64, 4) == PORT_ROM_REFUSAL_WRONG_CART);
    CHECK(portRomSetupClassifyHead(n64, 4) == PORT_ROM_REFUSAL_WRONG_CART);
}

static void testClassifiesOtherFiles(void)
{
    static const unsigned char text[] = {'R', 'E', 'A', 'D'};
    static const unsigned char cut[] = {0x80, 0x37, 0x12}; /* a cart's start, cut short */

    CHECK(portRomSetupClassifyHead(text, sizeof(text)) == PORT_ROM_REFUSAL_NOT_A_ROM);
    CHECK(portRomSetupClassifyHead(cut, sizeof(cut)) == PORT_ROM_REFUSAL_NOT_A_ROM);
    CHECK(portRomSetupClassifyHead(text, 0) == PORT_ROM_REFUSAL_NOT_A_ROM);
}

static void testEveryRefusalHasItsWords(void)
{
    int refusal;

    for (refusal = PORT_ROM_REFUSAL_UNREADABLE; refusal <= PORT_ROM_REFUSAL_NOT_A_ROM; refusal++) {
        const char *what = portRomSetupRefusalWhat((enum PortRomSetupRefusal) refusal);
        const char *advice = portRomSetupRefusalAdvice((enum PortRomSetupRefusal) refusal);
        const char *c;

        CHECK(what[0] != '\0');
        CHECK(advice[0] != '\0');
        /* the window's fonts draw printable ASCII, and a line must fit it */
        CHECK(strlen(what) <= 46);
        CHECK(strlen(advice) <= 80);
        for (c = what; *c != '\0'; c++) CHECK(*c >= 0x20 && *c <= 0x7e);
        for (c = advice; *c != '\0'; c++) CHECK(*c >= 0x20 && *c <= 0x7e);
    }
    CHECK(portRomSetupRefusalWhat(PORT_ROM_REFUSAL_NONE)[0] == '\0');
}

/* ==== names and paths ================================================== */

static void testBaseNameTakesEitherSeparator(void)
{
    CHECK(strcmp(portRomSetupBaseName("C:\\roms\\GoldenEye.z64"), "GoldenEye.z64") == 0);
    CHECK(strcmp(portRomSetupBaseName("/home/me/roms/ge.n64"), "ge.n64") == 0);
    CHECK(strcmp(portRomSetupBaseName("C:\\roms/mixed\\ge.v64"), "ge.v64") == 0);
    CHECK(strcmp(portRomSetupBaseName("ge.z64"), "ge.z64") == 0);
    CHECK(strcmp(portRomSetupBaseName("/roms/"), "") == 0);
}

static void testElideKeepsBothEnds(void)
{
    char out[64];

    portRomSetupElide(out, sizeof(out), "short.z64", 20);
    CHECK(strcmp(out, "short.z64") == 0);
    portRomSetupElide(out, sizeof(out), "GoldenEye 007 (USA) [my own dump].z64", 20);
    CHECK(strlen(out) == 20);
    CHECK(strncmp(out, "GoldenEye", 9) == 0);
    CHECK(strcmp(out + strlen(out) - 4, ".z64") == 0);
    CHECK(strstr(out, "...") != NULL);
    /* exactly the limit is left alone */
    portRomSetupElide(out, sizeof(out), "12345678901234567890", 20);
    CHECK(strcmp(out, "12345678901234567890") == 0);
}

static void testDestPathNumbersLaterAttempts(void)
{
    char out[128];

    CHECK(portRomSetupDestPath(out, sizeof(out), "Data", "ge.z64", 0));
    CHECK(strcmp(out, "Data" SEP "ge.z64") == 0);
    CHECK(portRomSetupDestPath(out, sizeof(out), "Data", "ge.z64", 1));
    CHECK(strcmp(out, "Data" SEP "ge (2).z64") == 0);
    CHECK(portRomSetupDestPath(out, sizeof(out), "Data", "ge.z64", 2));
    CHECK(strcmp(out, "Data" SEP "ge (3).z64") == 0);
    /* no extension, and a name that is only one */
    CHECK(portRomSetupDestPath(out, sizeof(out), "Data", "goldeneye", 1));
    CHECK(strcmp(out, "Data" SEP "goldeneye (2)") == 0);
    CHECK(portRomSetupDestPath(out, sizeof(out), "Data", ".z64", 1));
    CHECK(strcmp(out, "Data" SEP ".z64 (2)") == 0);
    /* a folder already ending in a separator gets no second one */
    CHECK(portRomSetupDestPath(out, sizeof(out), "Data/", "ge.z64", 0));
    CHECK(strcmp(out, "Data/ge.z64") == 0);
    /* too long for the buffer is said, not cut */
    CHECK(!portRomSetupDestPath(out, 8, "Data", "ge.z64", 0));
}

static void testIsInsideMeansDirectlyInside(void)
{
    CHECK(portRomSetupIsInside("/games/Data/ge.z64", "/games/Data"));
    CHECK(portRomSetupIsInside("/games/Data/ge.z64", "/games/Data/"));
    CHECK(portRomSetupIsInside("C:\\games\\Data\\ge.z64", "C:\\games/Data"));
    CHECK(!portRomSetupIsInside("/games/Data/roms/ge.z64", "/games/Data"));
    CHECK(!portRomSetupIsInside("/games/Data2/ge.z64", "/games/Data"));
    CHECK(!portRomSetupIsInside("/games/ge.z64", "/games/Data"));
    CHECK(!portRomSetupIsInside("/games/Data/", "/games/Data"));
#ifdef _WIN32
    CHECK(portRomSetupIsInside("c:\\GAMES\\data\\ge.z64", "C:\\games\\Data"));
#else
    CHECK(!portRomSetupIsInside("/games/data/ge.z64", "/games/Data"));
#endif
}

/* ==== where things are ================================================= */

static void testLayoutFitsTheWindow(void)
{
    struct PortRomSetupLayout layout;
    int i;

    portRomSetupLayout(&layout);
    CHECK(layout.drop.x >= 0 && layout.drop.x + layout.drop.w <= PORT_ROM_SETUP_WIDTH);
    CHECK(layout.drop.y >= 0 && layout.drop.y + layout.drop.h <= PORT_ROM_SETUP_HEIGHT);
    for (i = 0; i < PORT_ROM_BUTTON_COUNT; i++) {
        const struct PortRomSetupRect *r = &layout.buttons[i];

        CHECK(r->x >= 0 && r->x + r->w <= PORT_ROM_SETUP_WIDTH);
        CHECK(r->y >= layout.drop.y + layout.drop.h && r->y + r->h <= PORT_ROM_SETUP_HEIGHT);
        CHECK(portRomSetupButtonLabel((enum PortRomSetupButton) i)[0] != '\0');
        if (i > 0) {
            CHECK(r->x >= layout.buttons[i - 1].x + layout.buttons[i - 1].w); /* no overlap */
        }
    }
    /* the row is centred */
    CHECK(layout.buttons[0].x
        == PORT_ROM_SETUP_WIDTH - (layout.buttons[PORT_ROM_BUTTON_COUNT - 1].x + layout.buttons[PORT_ROM_BUTTON_COUNT - 1].w));
}

static void testButtonAtFindsEachButtonAndTheGaps(void)
{
    struct PortRomSetupLayout layout;
    int i;

    portRomSetupLayout(&layout);
    for (i = 0; i < PORT_ROM_BUTTON_COUNT; i++) {
        const struct PortRomSetupRect *r = &layout.buttons[i];

        CHECK(portRomSetupButtonAt(&layout, r->x, r->y) == (enum PortRomSetupButton) i);
        CHECK(portRomSetupButtonAt(&layout, r->x + r->w - 1, r->y + r->h - 1) == (enum PortRomSetupButton) i);
        CHECK(portRomSetupButtonAt(&layout, r->x + r->w, r->y) != (enum PortRomSetupButton) i);
        CHECK(portRomSetupButtonAt(&layout, r->x, r->y - 1) == PORT_ROM_BUTTON_NONE);
    }
    CHECK(portRomSetupButtonAt(&layout, layout.buttons[0].x + layout.buttons[0].w + 5, layout.buttons[0].y + 5)
        == PORT_ROM_BUTTON_NONE);
    CHECK(portRomSetupButtonAt(&layout, layout.drop.x + 10, layout.drop.y + 10) == PORT_ROM_BUTTON_NONE);
}

static void testFocusStepWraps(void)
{
    CHECK(portRomSetupFocusStep(PORT_ROM_BUTTON_CHOOSE, 1) == PORT_ROM_BUTTON_FOLDER);
    CHECK(portRomSetupFocusStep(PORT_ROM_BUTTON_FOLDER, 1) == PORT_ROM_BUTTON_QUIT);
    CHECK(portRomSetupFocusStep(PORT_ROM_BUTTON_QUIT, 1) == PORT_ROM_BUTTON_CHOOSE);
    CHECK(portRomSetupFocusStep(PORT_ROM_BUTTON_CHOOSE, -1) == PORT_ROM_BUTTON_QUIT);
    CHECK(portRomSetupFocusStep(PORT_ROM_BUTTON_NONE, 1) == PORT_ROM_BUTTON_CHOOSE);
    CHECK(portRomSetupFocusStep(PORT_ROM_BUTTON_NONE, -1) == PORT_ROM_BUTTON_QUIT);
}

/* ==== the copy into Data =============================================== */

/* A SEP B into OUT; stops the test when it does not fit */
static void join(char *out, size_t size, const char *a, const char *b)
{
    const int written = snprintf(out, size, "%s" SEP "%s", a, b);

    if (written < 0 || (size_t) written >= size) {
        fprintf(stderr, "test_rom_setup: the scratch folder's path is too long\n");
        exit(2);
    }
}

static void testKeepCopyCopiesAndNeverReplaces(const char *scratch)
{
    static const char rom[] = "the player's ROM bytes\0with a NUL inside";
    static const char other[] = "another file of the same name";
    char downloads[600], data[600], src[700], expect[700], kept[700], error[200], bytes[128];

    join(downloads, sizeof(downloads), scratch, "downloads");
    makeDir(downloads);
    join(data, sizeof(data), scratch, "Data");
    makeDir(data);
    join(src, sizeof(src), downloads, "ge.z64");
    writeFile(src, rom, sizeof(rom));

    /* the first copy takes the file's own name, byte for byte */
    kept[0] = '\0';
    CHECK(portRomSetupKeepCopy(src, data, kept, sizeof(kept), error, sizeof(error)));
    join(expect, sizeof(expect), data, "ge.z64");
    CHECK(strcmp(kept, expect) == 0);
    CHECK(readFile(kept, bytes, sizeof(bytes)) == sizeof(rom));
    CHECK(memcmp(bytes, rom, sizeof(rom)) == 0);
    /* nothing is left under the copy's working name */
    join(expect, sizeof(expect), data, "ge.z64.part");
    CHECK(readFile(expect, bytes, sizeof(bytes)) == (size_t) -1);

    /* a file of that name already there is kept; the copy takes the next name */
    writeFile(kept, other, sizeof(other));
    CHECK(portRomSetupKeepCopy(src, data, kept, sizeof(kept), error, sizeof(error)));
    join(expect, sizeof(expect), data, "ge (2).z64");
    CHECK(strcmp(kept, expect) == 0);
    CHECK(readFile(kept, bytes, sizeof(bytes)) == sizeof(rom));
    join(expect, sizeof(expect), data, "ge.z64");
    CHECK(readFile(expect, bytes, sizeof(bytes)) == sizeof(other));
    CHECK(memcmp(bytes, other, sizeof(other)) == 0);

    /* a file already in Data stays where it is */
    join(src, sizeof(src), data, "ge (2).z64");
    CHECK(portRomSetupKeepCopy(src, data, kept, sizeof(kept), error, sizeof(error)));
    CHECK(strcmp(kept, src) == 0);
    join(expect, sizeof(expect), data, "ge (2) (2).z64");
    CHECK(readFile(expect, bytes, sizeof(bytes)) == (size_t) -1);
}

static void testKeepCopySaysWhyItCannot(const char *scratch)
{
    char downloads[600], data[600], src[700], kept[700], error[200];

    join(downloads, sizeof(downloads), scratch, "downloads");
    /* a folder that does not exist */
    join(src, sizeof(src), downloads, "ge.z64");
    join(data, sizeof(data), scratch, "no-such-folder");
    error[0] = '\0';
    CHECK(!portRomSetupKeepCopy(src, data, kept, sizeof(kept), error, sizeof(error)));
    CHECK(error[0] != '\0');
    /* a source that does not exist */
    join(src, sizeof(src), downloads, "gone.z64");
    join(data, sizeof(data), scratch, "Data");
    error[0] = '\0';
    CHECK(!portRomSetupKeepCopy(src, data, kept, sizeof(kept), error, sizeof(error)));
    CHECK(error[0] != '\0');
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: test_rom_setup SCRATCH_FOLDER\n");
        return 2;
    }
    testClassifiesArchives();
    testClassifiesCartsInEveryByteOrder();
    testClassifiesOtherFiles();
    testEveryRefusalHasItsWords();
    testBaseNameTakesEitherSeparator();
    testElideKeepsBothEnds();
    testDestPathNumbersLaterAttempts();
    testIsInsideMeansDirectlyInside();
    testLayoutFitsTheWindow();
    testButtonAtFindsEachButtonAndTheGaps();
    testFocusStepWraps();
    testKeepCopyCopiesAndNeverReplaces(argv[1]);
    testKeepCopySaysWhyItCannot(argv[1]);
    if (sFailures != 0) {
        fprintf(stderr, "test_rom_setup: %d check(s) failed\n", sFailures);
        return 1;
    }
    printf("test_rom_setup: OK\n");
    return 0;
}
