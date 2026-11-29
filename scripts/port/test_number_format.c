/* Included by test_ads.c: Number Format (FORK-100) groups the ammo counters'
 * digits in the player's style, maps a region's separator to a glyph the ROM
 * fonts have, caps a counter at "7k+" and shows an Infinite Ammo reserve as
 * the infinity sign. The system's region is a fixture here: the probe itself
 * (port_number_locale.c) asks the operating system. */
#include "../../port/src/port_number_format.c"

/* The system's region, as port_number_locale.c would report it. */
static const char *fakeLocaleSeparator = ".";
static int fakeLocaleGroup = 3, fakeLocaleGroup2 = 3, fakeLocaleKnown = 1;
static s32 fakeInfiniteAmmo;

int portNumberLocaleProbe(char *separator, size_t size, int *group, int *group2)
{
    if (!fakeLocaleKnown) return 0;
    strncpy(separator, fakeLocaleSeparator, size - 1);
    separator[size - 1] = '\0';
    *group = fakeLocaleGroup;
    *group2 = fakeLocaleGroup2;
    return 1;
}

bool cheatIsActive(CHEAT_ID cheat) { return cheat == CHEAT_INFINITE_AMMO && fakeInfiniteAmmo; }

static void expectFormat(s32 value, const struct PortNumberStyle *style, const char *want)
{
    char out[PORT_HUD_COUNT_TEXT_MAX];
    const size_t len = portNumberFormatWith(out, sizeof(out), value, style);

    if (strcmp(out, want) != 0 || len != strlen(want))
    {
        fprintf(stderr, "number format: %d gave \"%s\", want \"%s\"\n", (int) value, out, want);
        abort();
    }
}

static void expectCount(s32 value, const struct PortNumberStyle *style, const char *want)
{
    char out[PORT_HUD_COUNT_TEXT_MAX];

    portHudCountTextWith(out, sizeof(out), value, style);
    if (strcmp(out, want) != 0)
    {
        fprintf(stderr, "hud count: %d gave \"%s\", want \"%s\"\n", (int) value, out, want);
        abort();
    }
}

static void testNumberFormat(void)
{
    const s32 opt = portOptFind("number_format");
    struct PortNumberStyle comma, period, thin, apostrophe, none, india;
    const char thinText[] = { '2', '0', PORT_TEXT_THIN_SPACE, '0', '0', '0', '\0' };
    const char thinCount[] = { '5', PORT_TEXT_THIN_SPACE, '0', '0', '0', '\0' };
    const char infinityText[] = { (char) PORT_TEXT_INFINITY, '\0' };
    char out[PORT_HUD_COUNT_TEXT_MAX];
    s32 setting = -1;

    /* The setting: System by default, a HUD Additions row on the Gameplay
     * options, and an off-list midas.ini number reads as System. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(portOptValueCount(opt) == PORT_NUMBER_FORMAT_COUNT);
    assert(portJoyPortOptionGet("number_format", &setting) && setting == PORT_NUMBER_FORMAT_DEFAULT);
    assert(portJoyPortSetOption("number_format", "2"));
    assert(portJoyPortOptionGet("number_format", &setting) && setting == PORT_NUMBER_FORMAT_PERIOD);
    assert(portJoyPortSetOption("number_format", "17"));
    assert(portJoyPortOptionGet("number_format", &setting) && setting == PORT_NUMBER_FORMAT_SYSTEM);

    /* Separators the fonts can draw; a space of any width becomes the thin
     * group space, and an unknown one the comma. */
    assert(portNumberSeparatorByte(",") == ',');
    assert(portNumberSeparatorByte(".") == '.');
    assert(portNumberSeparatorByte("'") == '\'');
    assert(portNumberSeparatorByte("\xE2\x80\x99") == '\'');
    assert(portNumberSeparatorByte(" ") == PORT_TEXT_THIN_SPACE);
    assert(portNumberSeparatorByte("\xC2\xA0") == PORT_TEXT_THIN_SPACE);
    assert(portNumberSeparatorByte("\xE2\x80\xAF") == PORT_TEXT_THIN_SPACE);
    assert(portNumberSeparatorByte("\xD9\xAC") == ',');
    assert(portNumberSeparatorByte("\xE3\x80\x81") == ',');
    assert(portNumberSeparatorByte("") == 0);
    assert(portNumberSeparatorByte(NULL) == 0);

    /* The styles of each choice. */
    portNumberStyleFor(PORT_NUMBER_FORMAT_COMMA, NULL, &comma);
    portNumberStyleFor(PORT_NUMBER_FORMAT_PERIOD, NULL, &period);
    portNumberStyleFor(PORT_NUMBER_FORMAT_SPACE, NULL, &thin);
    portNumberStyleFor(PORT_NUMBER_FORMAT_APOSTROPHE, NULL, &apostrophe);
    portNumberStyleFor(PORT_NUMBER_FORMAT_NONE, NULL, &none);
    india.separator = ',';
    india.group = 3;
    india.group2 = 2;
    expectFormat(0, &comma, "0");
    expectFormat(7, &comma, "7");
    expectFormat(800, &comma, "800");
    expectFormat(1000, &comma, "1,000");
    expectFormat(4000, &period, "4.000");
    expectFormat(20000, &thin, thinText);
    expectFormat(20000, &apostrophe, "20'000");
    expectFormat(20000, &none, "20000");
    expectFormat(1000000, &comma, "1,000,000");
    expectFormat(123456789, &india, "12,34,56,789");
    expectFormat(-1234, &comma, "-1,234");
    expectFormat(-2147483647 - 1, &comma, "-2,147,483,648");
    assert(portNumberFormatWith(out, 4, 123456, &comma) == 3 && strcmp(out, "123") == 0);

    /* HUD counters: up to 7,000 in full, then 7k+; the infinity sign. */
    expectCount(6999, &comma, "6,999");
    expectCount(7000, &period, "7.000");
    expectCount(7001, &comma, PORT_HUD_COUNT_CAPPED_TEXT);
    expectCount(PORT_AMMO_CAPACITY_UNLIMITED_MAX, &comma, "7k+");
    expectCount(PORT_HUD_COUNT_INFINITE, &comma, infinityText);
    expectCount(12, &none, "12");

    /* System follows the region read at load (period, then India's groups),
     * and a C locale falls back to the comma. */
    systemRead = 0;
    fakeLocaleSeparator = "\xE2\x80\xAF";
    fakeLocaleKnown = 1;
    portNumberFormatInit();
    assert(portJoyPortOptionSet("number_format", PORT_NUMBER_FORMAT_SYSTEM));
    portHudCountText(out, sizeof(out), 5000);
    assert(strcmp(out, thinCount) == 0);
    assert(portJoyPortOptionSet("number_format", PORT_NUMBER_FORMAT_APOSTROPHE));
    portHudCountText(out, sizeof(out), 5000);
    assert(strcmp(out, "5'000") == 0);
    systemRead = 0;
    fakeLocaleSeparator = ",";
    fakeLocaleGroup = 3;
    fakeLocaleGroup2 = 2;
    assert(portJoyPortOptionSet("number_format", PORT_NUMBER_FORMAT_SYSTEM));
    portNumberFormatInit();
    portHudCountText(out, sizeof(out), 5000);
    assert(strcmp(out, "5,000") == 0);
    assert(portNumberStyleCurrent()->group2 == 2);
    systemRead = 0;
    fakeLocaleKnown = 0;
    portNumberFormatInit();
    portHudCountText(out, sizeof(out), 1600);
    assert(strcmp(out, "1,600") == 0);
    portNumberFormatInit(); /* read once: a later call keeps it */
    assert(portNumberStyleCurrent()->separator == ',');

    /* The reserve shows the infinity sign only under Infinite Ammo. */
    fakeInfiniteAmmo = 0;
    assert(portHudReserveCount(400) == 400);
    fakeInfiniteAmmo = 1;
    assert(portHudReserveCount(400) == PORT_HUD_COUNT_INFINITE);
    fakeInfiniteAmmo = 0;

    /* Each choice is reachable from the options list, in order. */
    assert(portOptSetIndex(opt, 2));
    assert(portJoyPortOptionGet("number_format", &setting) && setting == PORT_NUMBER_FORMAT_PERIOD);
    assert(portOptSetIndex(opt, 5));
    assert(portJoyPortOptionGet("number_format", &setting) && setting == PORT_NUMBER_FORMAT_NONE);
    assert(portOptSetIndex(opt, 0));
    assert(portJoyPortOptionGet("number_format", &setting) && setting == PORT_NUMBER_FORMAT_SYSTEM);
}
