/* RetroAchievements menus (FORK-136, RA-004): the pure pieces, with no
 * game and no rcheevos. port_ra_pages.c lays the account page and the
 * achievement list out in lines and has the extended keyboard's keys and
 * the masked field; port_ra_toast.c has the Achievements page's settings;
 * port_ra_badge_rules.c and port_ra_badge_png.cpp have a badge's name, its
 * address and its picture as texels. scripts/port/test_ra_client.sh covers
 * the pages filled from rcheevos and the badges' fetching and keeping.
 * Every entry and every picture here is made up. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_ra_badges.h"
#include "port_ra_pages.h"
#include "port_ra_toast.h"

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

static int lineIs(const PortRaPagesLine *line, int kind, const char *text)
{
    char expected[PORT_RA_PAGES_TEXT + 2];

    snprintf(expected, sizeof(expected), "%s\n", text);
    return line->kind == kind && strcmp(line->text, expected) == 0;
}

static PortRaPagesItem item(unsigned id, const char *title, const char *description, const char *measured, unsigned points,
                            int earned)
{
    PortRaPagesItem made;

    memset(&made, 0, sizeof(made));
    made.id = id;
    made.title = title;
    made.description = description;
    made.maybe_measured = measured;
    made.points = points;
    made.earned = earned;
    return made;
}

/* ---- the list --------------------------------------------------------------- */

static void caseList(void)
{
    PortRaPagesLine lines[32];
    PortRaPagesList list;
    PortRaPagesItem one;
    int i;

    /* an empty list is one screen */
    portRaPagesBegin(&list, lines, 32, 20, 5);
    CHECK(list.count == 0 && portRaPagesScreens(&list) == 1 && !list.cut);

    /* a heading goes above its first entry; a title has its points, and its badge's achievement */
    portRaPagesHeading(&list, "Locked");
    one = item(7, "First Blood", "Shoot a guard in Dam", NULL, 5, 0);
    portRaPagesItem(&list, &one, 1);
    CHECK(list.count == 3);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_HEADING, "Locked") && lines[0].id == 0);
    CHECK(lineIs(&lines[1], PORT_RA_LINE_TITLE, "First Blood (5)") && lines[1].id == 7 && !lines[1].earned);
    CHECK(lineIs(&lines[2], PORT_RA_LINE_TEXT, "Shoot a guard in Dam") && lines[2].id == 0);

    /* an entry that fits a screen is not split over two: the rest of this one is left blank */
    one = item(8, "Second", "A description that takes two lines", "", 10, 0);
    portRaPagesItem(&list, &one, 1);
    CHECK(lineIs(&lines[3], PORT_RA_LINE_BLANK, "") && lineIs(&lines[4], PORT_RA_LINE_BLANK, ""));
    CHECK(lineIs(&lines[5], PORT_RA_LINE_TITLE, "Second (10)") && lines[5].id == 8);
    CHECK(lineIs(&lines[6], PORT_RA_LINE_TEXT, "A description that"));
    CHECK(lineIs(&lines[7], PORT_RA_LINE_TEXT, "takes two lines"));
    CHECK(list.count == 8 && portRaPagesScreens(&list) == 2);

    /* a heading stays with its first entry: the two and the blank line above them do not fit here */
    portRaPagesHeading(&list, "Unlocked");
    one = item(9, "Third", "Not shown: it is earned", NULL, 1, 1);
    portRaPagesItem(&list, &one, 1);
    CHECK(lineIs(&lines[8], PORT_RA_LINE_BLANK, "") && lineIs(&lines[9], PORT_RA_LINE_BLANK, ""));
    CHECK(lineIs(&lines[10], PORT_RA_LINE_HEADING, "Unlocked"));
    CHECK(lineIs(&lines[11], PORT_RA_LINE_TITLE, "Third (1)") && lines[11].earned && lines[11].id == 9);
    CHECK(list.count == 12); /* brief: an earned one is its title alone */
    /* no heading is waiting, and none is written twice; not brief, an earned one keeps its description */
    one = item(10, "Fourth", "d", NULL, 2, 1);
    portRaPagesItem(&list, &one, 0);
    CHECK(lineIs(&lines[12], PORT_RA_LINE_TITLE, "Fourth (2)") && lineIs(&lines[13], PORT_RA_LINE_TEXT, "d"));
    CHECK(lines[13].earned && list.count == 14);
    /* a heading in the middle of a screen has a blank line above it */
    portRaPagesBegin(&list, lines, 32, 20, 13);
    portRaPagesNote(&list, "A note.");
    portRaPagesHeading(&list, "Locked");
    one = item(11, "Fifth", "d", NULL, 3, 0);
    portRaPagesItem(&list, &one, 1);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_NOTE, "A note.") && lineIs(&lines[1], PORT_RA_LINE_BLANK, ""));
    CHECK(lineIs(&lines[2], PORT_RA_LINE_HEADING, "Locked") && lineIs(&lines[3], PORT_RA_LINE_TITLE, "Fifth (3)"));
    CHECK(list.count == 5);

    /* progress is shown for one still to earn, and not for an earned one */
    portRaPagesBegin(&list, lines, 32, 30, 13);
    one = item(1, "Collector", "Find 20", "12/20", 5, 0);
    portRaPagesItem(&list, &one, 1);
    one = item(2, "Collected", "Find 20", "20/20", 5, 1);
    portRaPagesItem(&list, &one, 1);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_TITLE, "Collector (5) 12/20") && lineIs(&lines[1], PORT_RA_LINE_TEXT, "Find 20"));
    CHECK(lineIs(&lines[2], PORT_RA_LINE_TITLE, "Collected (5)") && list.count == 3);

    /* a long title wraps, its later lines marked as the title's; a word longer than a line is cut */
    portRaPagesBegin(&list, lines, 32, 12, 13);
    one = item(3, "A Very Long Title", "Supercalifragilistic", NULL, 10, 0);
    portRaPagesItem(&list, &one, 1);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_TITLE, "A Very Long") && lines[0].id == 3);
    CHECK(lineIs(&lines[1], PORT_RA_LINE_MORE, "Title (10)") && lines[1].id == 0);
    CHECK(lineIs(&lines[2], PORT_RA_LINE_TEXT, "Supercalifra") && lineIs(&lines[3], PORT_RA_LINE_TEXT, "gilistic"));
    CHECK(list.count == 4);

    /* text the fonts cannot draw is written plainly; a heading with no entry after it is never written */
    portRaPagesBegin(&list, lines, 32, 44, 13);
    one = item(4, "Caf\xc3\xa9", "It\xe2\x80\x99s here", NULL, 1, 0);
    portRaPagesItem(&list, &one, 1);
    portRaPagesHeading(&list, "Nothing Follows");
    portRaPagesNote(&list, "A note of its own.");
    CHECK(lineIs(&lines[0], PORT_RA_LINE_TITLE, "Caf? (1)") && lineIs(&lines[1], PORT_RA_LINE_TEXT, "It's here"));
    CHECK(lineIs(&lines[2], PORT_RA_LINE_NOTE, "A note of its own.") && list.count == 3);

    /* out of lines: the list says so and writes nothing past its end */
    portRaPagesBegin(&list, lines, 4, 44, 13);
    lines[4].kind = 99;
    for (i = 0; i < 6; i++) {
        one = item(20u + (unsigned) i, "T", "d", NULL, 1, 0);
        portRaPagesItem(&list, &one, 1);
    }
    CHECK(list.count == 4 && list.cut && lines[4].kind == 99);

    /* every line is within its width and ends as the menus' text does */
    portRaPagesBegin(&list, lines, 32, 29, 7);
    one = item(5, "Marksman of the Severnaya Bunker", "Complete Bunker 1 on 00 Agent without missing a single shot", "3/9", 25,
               0);
    portRaPagesItem(&list, &one, 1);
    CHECK(list.count > 2);
    for (i = 0; i < list.count; i++) {
        const size_t length = strlen(lines[i].text);

        CHECK(length >= 1 && length <= 30 && lines[i].text[length - 1] == '\n');
    }
    /* widths out of range are brought in */
    portRaPagesBegin(&list, lines, 32, 500, 0);
    CHECK(list.width == PORT_RA_PAGES_SHEET_WIDTH && list.rows == 1);
    portRaPagesBegin(&list, lines, 32, 1, 5);
    CHECK(list.width == 8);
}

/* ---- the account ------------------------------------------------------------ */

static int accountHas(const PortRaPagesLine *lines, const char *text)
{
    int i;

    for (i = 0; i < PORT_RA_PAGES_ACCOUNT_ROWS; i++) {
        if (strstr(lines[i].text, text) != NULL) {
            return 1;
        }
    }
    return 0;
}

static void caseAccount(void)
{
    static const int widths[2] = { PORT_RA_PAGES_SHEET_WIDTH, PORT_RA_PAGES_WATCH_WIDTH };
    PortRaPagesLine lines[PORT_RA_PAGES_ACCOUNT_ROWS];
    PortRaAccountView view;
    int state, w, i, used;

    /* every state, in both menus: seven lines, the blank ones last, each within the width */
    for (state = PORT_RA_ACCOUNT_OFF; state <= PORT_RA_ACCOUNT_READY; state++) {
        for (w = 0; w < 4; w++) {
            memset(&view, 0, sizeof(view));
            view.state = state;
            view.user = "tester";
            view.game = "A Game With A Fairly Long Name (Nintendo 64)";
            view.earned = 12;
            view.total = 141;
            view.unsupported = (w & 2) ? 3 : 0;
            view.points = 80;
            view.points_total = 1024;
            view.has_keyboard = (w & 1) == 0;
            view.maybe_error = (w & 2) ? "Invalid User/Password combination. Please try again" : NULL;
            view.maybe_paused = (w & 2) ? "Allow Noclip" : "";
            used = portRaPagesAccount(&view, widths[w & 1], lines);
            CHECK(used >= 1 && used <= PORT_RA_PAGES_ACCOUNT_ROWS);
            for (i = 0; i < PORT_RA_PAGES_ACCOUNT_ROWS; i++) {
                const size_t length = strlen(lines[i].text);

                CHECK(length >= 1 && length <= (size_t) widths[w & 1] + 1 && lines[i].text[length - 1] == '\n');
                CHECK((i < used) == (lines[i].kind != PORT_RA_LINE_BLANK));
                CHECK(strstr(lines[i].text, "ardcore") == NULL); /* casual mode only: no page offers another */
            }
        }
    }

    memset(&view, 0, sizeof(view));
    view.state = PORT_RA_ACCOUNT_LOGGED_OUT;
    view.has_keyboard = 1;
    CHECK(portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines) == 4);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_NOTE, "Not logged in."));
    CHECK(accountHas(lines, "never kept") && !accountHas(lines, "failed"));
    view.maybe_error = "No connection";
    portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines);
    CHECK(lineIs(&lines[1], PORT_RA_LINE_NOTE, "The last login failed: No connection"));
    /* the watch cannot type a login: it says where one can */
    view.has_keyboard = 0;
    view.maybe_error = NULL;
    portRaPagesAccount(&view, PORT_RA_PAGES_WATCH_WIDTH, lines);
    CHECK(accountHas(lines, "main menu") && !accountHas(lines, "password"));

    /* and with the longest things it can be asked to say, every line of it is there */
    view.maybe_error = "Invalid User/Password combination. Please try again";
    used = portRaPagesAccount(&view, PORT_RA_PAGES_WATCH_WIDTH, lines);
    CHECK(used == 6 && used <= PORT_RA_PAGES_ACCOUNT_ROWS);
    CHECK(lineIs(&lines[used - 1], PORT_RA_LINE_NOTE, "Options, Achievements."));
    view.maybe_error = NULL;
    view.state = PORT_RA_ACCOUNT_READY;
    view.user = "ABCDEFGHIJKLMNOPQRST"; /* twenty characters, the longest a username is */
    view.game = "A Game With A Fairly Long Name (Nintendo 64)";
    view.earned = 141;
    view.total = 141;
    view.unsupported = 141;
    view.maybe_paused = "GE_REINFORCEMENTS_EVERY"; /* the longest reason: a debug switch's name */
    used = portRaPagesAccount(&view, PORT_RA_PAGES_WATCH_WIDTH, lines);
    CHECK(used == 6);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_NOTE, "Logged in as"));
    CHECK(lineIs(&lines[1], PORT_RA_LINE_NOTE, "ABCDEFGHIJKLMNOPQRST."));
    CHECK(lineIs(&lines[2], PORT_RA_LINE_NOTE, "141 of 141 earned (100.0%)."));
    CHECK(lineIs(&lines[3], PORT_RA_LINE_NOTE, "141 cannot be earned here."));
    CHECK(lineIs(&lines[4], PORT_RA_LINE_NOTE, "Paused:"));
    CHECK(lineIs(&lines[5], PORT_RA_LINE_NOTE, "GE_REINFORCEMENTS_EVERY."));
    view.maybe_paused = "";
    view.unsupported = 0;
    CHECK(portRaPagesAccount(&view, PORT_RA_PAGES_WATCH_WIDTH, lines) == 4);
    CHECK(lineIs(&lines[3], PORT_RA_LINE_NOTE, "Active, in casual mode."));
    memset(&view, 0, sizeof(view));

    view.state = PORT_RA_ACCOUNT_LOGGING_IN;
    CHECK(portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines) == 1);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_NOTE, "Logging in..."));
    view.state = PORT_RA_ACCOUNT_OFF;
    portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_NOTE, "RetroAchievements is off in this run."));
    view.state = PORT_RA_ACCOUNT_NO_TRANSPORT;
    portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines);
    CHECK(accountHas(lines, "libcurl"));

    view.state = PORT_RA_ACCOUNT_LOADING;
    view.user = "tester";
    CHECK(portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines) == 2);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_NOTE, "Logged in as tester."));
    CHECK(lineIs(&lines[1], PORT_RA_LINE_NOTE, "Loading the achievements..."));
    view.state = PORT_RA_ACCOUNT_NO_GAME;
    portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines);
    CHECK(lineIs(&lines[1], PORT_RA_LINE_NOTE, "The achievements were not loaded."));
    view.maybe_error = "Unknown game";
    portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines);
    CHECK(lineIs(&lines[1], PORT_RA_LINE_NOTE, "The achievements were not loaded: Unknown"));

    view.state = PORT_RA_ACCOUNT_READY;
    view.maybe_error = NULL;
    view.game = "Harness Game";
    view.earned = 2;
    view.total = 4;
    view.points = 3;
    view.points_total = 9;
    CHECK(portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines) == 4);
    CHECK(lineIs(&lines[0], PORT_RA_LINE_NOTE, "Logged in as tester."));
    CHECK(lineIs(&lines[1], PORT_RA_LINE_NOTE, "Harness Game"));
    CHECK(lineIs(&lines[2], PORT_RA_LINE_NOTE, "2 of 4 earned (50.0%), 3 of 9 points."));
    CHECK(lineIs(&lines[3], PORT_RA_LINE_NOTE, "Achievements are active, in casual mode."));
    view.unsupported = 1;
    view.maybe_paused = "Enemy X-Ray";
    CHECK(portRaPagesAccount(&view, PORT_RA_PAGES_SHEET_WIDTH, lines) == 5);
    CHECK(lineIs(&lines[3], PORT_RA_LINE_NOTE, "1 cannot be earned in this build."));
    CHECK(lineIs(&lines[4], PORT_RA_LINE_NOTE, "Paused for fair play: Enemy X-Ray."));
}

/* ---- typing a login --------------------------------------------------------- */

static void caseKeyboard(void)
{
    int seen[128];
    int c, layer, row, column, empty = 0;

    /* every printable ASCII character can be picked from the grid, so a login never needs a real keyboard */
    for (c = 0x20; c <= 0x7e; c++) {
        CHECK(portRaPagesKeyReaches((char) c));
    }
    CHECK(!portRaPagesKeyReaches('\0') && !portRaPagesKeyReaches('\n') && !portRaPagesKeyReaches((char) 0x7f));
    /* a key is a printable character or empty, and no layer has one twice */
    for (layer = 0; layer < 2; layer++) {
        memset(seen, 0, sizeof(seen));
        for (row = 0; row < PORT_RA_KEY_ROWS; row++) {
            for (column = 0; column < PORT_RA_KEY_COLS; column++) {
                const char key = portRaPagesKey(layer, row, column);

                if (key == '\0') {
                    empty++;
                    continue;
                }
                CHECK(key >= 0x20 && key <= 0x7e && !seen[(int) key]);
                CHECK(!(key >= 'a' && key <= 'z')); /* CAPS gives a letter's small form */
                seen[(int) key] = 1;
            }
        }
    }
    CHECK(empty == 7);
    /* the letters' layer is the name keyboard's own rows */
    CHECK(portRaPagesKey(0, 0, 0) == '0' && portRaPagesKey(0, 1, 0) == 'A' && portRaPagesKey(0, 3, 6) == ' ');
    CHECK(portRaPagesKey(1, 0, 0) == '!' && portRaPagesKey(1, 3, 1) == '~' && portRaPagesKey(1, 3, 9) == '\0');
    CHECK(portRaPagesKey(0, -1, 0) == '\0' && portRaPagesKey(0, PORT_RA_KEY_ROWS, 0) == '\0');
    CHECK(portRaPagesKey(0, 0, -1) == '\0' && portRaPagesKey(1, 0, PORT_RA_KEY_COLS) == '\0');
    CHECK(portRaPagesKey(7, 0, 0) == '!'); /* any other number is the marks' layer */
    /* four keys the game's fonts draw like another have a name to show beside them */
    CHECK(strcmp(portRaPagesKeyName('"'), "DOUBLE QUOTE") == 0 && strcmp(portRaPagesKeyName('\''), "APOSTROPHE") == 0);
    CHECK(strcmp(portRaPagesKeyName('`'), "BACKTICK") == 0 && strcmp(portRaPagesKeyName('\\'), "BACKSLASH") == 0);
    for (c = 0; c < 128; c++) {
        CHECK((portRaPagesKeyName((char) c) != NULL) == (c == '"' || c == '\'' || c == '`' || c == '\\'));
    }
}

static void caseMasked(void)
{
    char out[16];

    portRaPagesMasked(out, sizeof(out), "hunter2", 0);
    CHECK(strcmp(out, "*******") == 0);
    /* the character just picked from the grid shows; the rest never do */
    portRaPagesMasked(out, sizeof(out), "hunter2", 1);
    CHECK(strcmp(out, "******2") == 0);
    portRaPagesMasked(out, sizeof(out), "", 1);
    CHECK(out[0] == '\0');
    /* a field longer than what holds it: cut, terminated, and its last character is not the text's */
    portRaPagesMasked(out, 4, "hunter2", 1);
    CHECK(strcmp(out, "***") == 0);
    out[0] = 'x';
    portRaPagesMasked(out, 0, "hunter2", 0);
    CHECK(out[0] == 'x');
    portRaPagesMasked(out, 1, "hunter2", 0);
    CHECK(out[0] == '\0');
}

/* ---- a badge's rules ----------------------------------------------------------- */

static void caseBadgeRules(void)
{
    static const unsigned char rgba[16] = {
        255, 0, 0, 255, /* red */ 0, 255, 0, 255, /* green */
        0, 0, 255, 127, /* blue, under half opaque */ 255, 255, 255, 255,
    };
    static unsigned short texels[PORT_RA_BADGE_SIDE * PORT_RA_BADGE_SIDE];
    const int last = PORT_RA_BADGE_SIDE - 1;

    /* a badge's name becomes a file's name */
    CHECK(portRaBadgeNameValid("00001") && portRaBadgeNameValid("a_B-9") && portRaBadgeNameValid("123456789012345"));
    CHECK(!portRaBadgeNameValid("") && !portRaBadgeNameValid(NULL) && !portRaBadgeNameValid("1234567890123456"));
    CHECK(!portRaBadgeNameValid("../x") && !portRaBadgeNameValid("a.png") && !portRaBadgeNameValid("a b"));
    CHECK(!portRaBadgeNameValid("a/b") && !portRaBadgeNameValid("a\\b") && !portRaBadgeNameValid("a:b"));
    /* a badge is fetched over https, or from a test build's stand-in server, and from nowhere else */
    CHECK(portRaBadgeAddressAllowed("https://media.example/Badge/00001.png", NULL));
    CHECK(!portRaBadgeAddressAllowed("https://", NULL) && !portRaBadgeAddressAllowed("htt", NULL));
    CHECK(!portRaBadgeAddressAllowed("http://media.example/Badge/00001.png", NULL));
    CHECK(!portRaBadgeAddressAllowed(NULL, NULL) && !portRaBadgeAddressAllowed("", NULL));
    CHECK(!portRaBadgeAddressAllowed("file:///c:/x.png", NULL) && !portRaBadgeAddressAllowed("ftp://x/y", NULL));
    CHECK(portRaBadgeAddressAllowed("http://127.0.0.1:8080/Badge/1.png", "http://127.0.0.1:8080"));
    CHECK(!portRaBadgeAddressAllowed("http://127.0.0.1:8080/Badge/1.png", NULL));
    CHECK(!portRaBadgeAddressAllowed("http://127.0.0.1:8080/Badge/1.png", ""));
    CHECK(!portRaBadgeAddressAllowed("http://127.0.0.1:80801/Badge/1.png", "http://127.0.0.1:8080"));
    CHECK(!portRaBadgeAddressAllowed("http://127.0.0.1:8080", "http://127.0.0.1:8080"));
    CHECK(!portRaBadgeAddressAllowed("http://127.0.0.1:8080.evil.example/x", "http://127.0.0.1:8080"));
    /* a picture of another size is sampled to fit, the bottom row first, as RGBA16 */
    portRaBadgeTexels(rgba, 2, 2, texels);
    CHECK(texels[last * PORT_RA_BADGE_SIDE] == 0xF801 && texels[last * PORT_RA_BADGE_SIDE + last] == 0x07C1);
    CHECK(texels[0] == 0x003E && texels[last] == 0xFFFF);
    CHECK(texels[(PORT_RA_BADGE_SIDE / 2) * PORT_RA_BADGE_SIDE] == 0xF801);
    CHECK(texels[(PORT_RA_BADGE_SIDE / 2 - 1) * PORT_RA_BADGE_SIDE + PORT_RA_BADGE_SIDE / 2] == 0xFFFF);
}

/* ---- a badge's picture ------------------------------------------------------ */

static size_t pngChunk(unsigned char *out, const char *type, const unsigned char *body, size_t length)
{
    out[0] = (unsigned char) (length >> 24);
    out[1] = (unsigned char) (length >> 16);
    out[2] = (unsigned char) (length >> 8);
    out[3] = (unsigned char) length;
    memcpy(out + 4, type, 4);
    if (length > 0) {
        memcpy(out + 8, body, length);
    }
    memset(out + 8 + length, 0, 4); /* the decoder does not check a chunk's sum */
    return length + 12;
}

/* A PNG of width by height: its samples' depth and colour type, a palette
 * and its transparency when it has them, and its rows, each with its filter
 * byte, stored uncompressed. Returns its length. */
static size_t pngMake(unsigned char *out, unsigned width, unsigned height, int depth, int type, int interlace,
                      const unsigned char *palette, size_t palette_size, const unsigned char *alpha, size_t alpha_size,
                      const unsigned char *rows, size_t rows_size)
{
    static const unsigned char signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
    unsigned char header[13] = { 0 }, data[2100];
    size_t at = sizeof(signature);

    CHECK(rows_size + 11 <= sizeof(data));
    memcpy(out, signature, sizeof(signature));
    header[2] = (unsigned char) (width >> 8);
    header[3] = (unsigned char) width;
    header[6] = (unsigned char) (height >> 8);
    header[7] = (unsigned char) height;
    header[8] = (unsigned char) depth;
    header[9] = (unsigned char) type;
    header[12] = (unsigned char) interlace;
    at += pngChunk(out + at, "IHDR", header, sizeof(header));
    if (palette_size > 0) {
        at += pngChunk(out + at, "PLTE", palette, palette_size);
    }
    if (alpha_size > 0) {
        at += pngChunk(out + at, "tRNS", alpha, alpha_size);
    }
    data[0] = 0x78; /* zlib, then one stored block and a sum the decoder skips */
    data[1] = 0x01;
    data[2] = 0x01;
    data[3] = (unsigned char) rows_size;
    data[4] = (unsigned char) (rows_size >> 8);
    data[5] = (unsigned char) ~rows_size;
    data[6] = (unsigned char) (~rows_size >> 8);
    memcpy(data + 7, rows, rows_size);
    memset(data + 7 + rows_size, 0, 4);
    at += pngChunk(out + at, "IDAT", data, rows_size + 11);
    at += pngChunk(out + at, "IEND", NULL, 0);
    return at;
}

static void caseBadgePng(void)
{
    static const unsigned char rgba[18] = { 0, 255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 0, 255, 127, 255, 255, 255, 255 };
    static const unsigned char four[12] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255 };
    static const unsigned char clear[3] = { 255, 255, 100 };
    static const unsigned char indexed[6] = { 0, 0, 1, 0, 2, 3 };
    static const unsigned char two[6] = { 0, 0, 0, 255, 255, 255 };
    static const unsigned char bits[2] = { 0, 0x55 };
    static const unsigned char grey[2] = { 0, 128 };
    static const unsigned char grey_alpha[3] = { 0, 255, 0 };
    static unsigned char wide[1027];
    static unsigned short texels[PORT_RA_BADGE_SIDE * PORT_RA_BADGE_SIDE];
    const int side = PORT_RA_BADGE_SIDE, last = PORT_RA_BADGE_SIDE - 1;
    unsigned char png[2400];
    size_t size;

    /* RGBA, as RetroAchievements' own are */
    size = pngMake(png, 2, 2, 8, 6, 0, NULL, 0, NULL, 0, rgba, sizeof(rgba));
    memset(texels, 0, sizeof(texels));
    CHECK(portRaBadgePng(png, size, texels));
    CHECK(texels[last * side] == 0xF801 && texels[last * side + last] == 0x07C1 && texels[0] == 0x003E);
    CHECK(texels[last] == 0xFFFF);
    /* a palette with its transparency gives the same picture */
    size = pngMake(png, 2, 2, 8, 3, 0, four, sizeof(four), clear, sizeof(clear), indexed, sizeof(indexed));
    memset(texels, 0, sizeof(texels));
    CHECK(portRaBadgePng(png, size, texels));
    CHECK(texels[last * side] == 0xF801 && texels[last * side + last] == 0x07C1 && texels[0] == 0x003E);
    CHECK(texels[last] == 0xFFFF);
    /* a palette of one bit a pixel: black and white by turns */
    size = pngMake(png, 8, 1, 1, 3, 0, two, sizeof(two), NULL, 0, bits, sizeof(bits));
    CHECK(portRaBadgePng(png, size, texels));
    CHECK(texels[0] == 0x0001 && texels[side / 8] == 0xFFFF && texels[last * side + last] == 0xFFFF);
    /* grey, and grey with its own transparency */
    size = pngMake(png, 1, 1, 8, 0, 0, NULL, 0, NULL, 0, grey, sizeof(grey));
    CHECK(portRaBadgePng(png, size, texels) && texels[0] == 0x8421 && texels[side * side - 1] == 0x8421);
    size = pngMake(png, 1, 1, 8, 4, 0, NULL, 0, NULL, 0, grey_alpha, sizeof(grey_alpha));
    CHECK(portRaBadgePng(png, size, texels) && texels[0] == 0xFFFE);

    /* what is not a picture this reads is refused, and the texels are left alone */
    texels[0] = 0x1234;
    size = pngMake(png, 1, 1, 8, 0, 0, NULL, 0, NULL, 0, grey, sizeof(grey));
    CHECK(!portRaBadgePng(png, size - 20, texels));          /* cut short */
    CHECK(!portRaBadgePng(png, 0, texels) && !portRaBadgePng(NULL, 0, texels));
    png[1] = 'X';
    CHECK(!portRaBadgePng(png, size, texels));               /* not a PNG */
    size = pngMake(png, 1, 1, 16, 0, 0, NULL, 0, NULL, 0, grey_alpha, sizeof(grey_alpha));
    CHECK(!portRaBadgePng(png, size, texels));               /* 16-bit samples */
    size = pngMake(png, 1, 1, 8, 0, 1, NULL, 0, NULL, 0, grey, sizeof(grey));
    CHECK(!portRaBadgePng(png, size, texels));               /* interlaced */
    size = pngMake(png, 1, 1, 8, 0, 0, NULL, 0, NULL, 0, grey_alpha, sizeof(grey_alpha));
    CHECK(!portRaBadgePng(png, size, texels));               /* more rows than its size */
    /* a badge is small: one over 1024 a side is refused, at the header */
    size = pngMake(png, 1024, 1, 8, 0, 0, NULL, 0, NULL, 0, wide, 1025);
    CHECK(portRaBadgePng(png, size, texels) && texels[0] == 0x0001);
    texels[0] = 0x1234;
    size = pngMake(png, 1025, 1, 8, 0, 0, NULL, 0, NULL, 0, wide, 1026);
    CHECK(!portRaBadgePng(png, size, texels));
    size = pngMake(png, 1, 1, 8, 0, 0, NULL, 0, NULL, 0, grey, sizeof(grey));
    png[16] = 0x40; /* a header that claims a picture a thousand million wide */
    CHECK(!portRaBadgePng(png, size, texels) && texels[0] == 0x1234);
}

/* ---- the Achievements page's settings --------------------------------------- */

static void caseSettings(void)
{
    static const PortRaWhere anywhere = { 0, -1 };
    PortRaToastView view;
    unsigned now = 1000;

    /* Unlocks Only: the login summary and a challenge's pop-ups are left out, the progress line too */
    portRaToastReset();
    portRaToastSettings(PORT_RA_POPUPS_UNLOCKS, 1);
    CHECK(!portRaToastPush(PORT_RA_TOAST_LOGIN, "Harness Game", "2 of 4"));
    CHECK(!portRaToastPush(PORT_RA_TOAST_CHALLENGE, "Careful", "d"));
    CHECK(!portRaToastPush(PORT_RA_TOAST_CHALLENGE_ENDED, "Careful", NULL));
    CHECK(!portRaToastAny());
    portRaToastProgress("Collector", "12/20");
    portRaToastView(now, &view);
    CHECK(!view.progress && !view.popup && !portRaToastAny());
    CHECK(portRaToastPushFor(PORT_RA_TOAST_UNLOCK, "First", "5 points", 7001));
    CHECK(portRaToastPush(PORT_RA_TOAST_PAUSED, "Allow Noclip is on", NULL));
    CHECK(portRaToastPush(PORT_RA_TOAST_ERROR, "Server", "busy"));
    portRaToastView(now, &view);
    CHECK(view.popup && view.began && view.kind == PORT_RA_TOAST_UNLOCK && view.achievement == 7001);
    /* the marks are their own setting: still shown */
    portRaToastChallenge(7002, "Careful", "d", anywhere, 1);
    portRaToastView(now, &view);
    CHECK(view.challenges == 1 && view.challenge_id[0] == 7002);

    /* Challenge Marks off: no marks and no cards, whatever is under way */
    portRaToastSettings(PORT_RA_POPUPS_UNLOCKS, 0);
    portRaToastCardsToggle();
    portRaToastView(now + 10, &view);
    CHECK(view.challenges == 0 && !view.cards);
    portRaToastSettings(PORT_RA_POPUPS_UNLOCKS, 1);
    portRaToastView(now + 20, &view);
    CHECK(view.challenges == 1 && view.marks_alpha == 255); /* back, and whole again */

    /* Off: nothing is drawn. An unlock still takes a turn, unseen and short, so its sound rings; and two
     * earned together ring one after the other */
    portRaToastReset();
    portRaToastSettings(PORT_RA_POPUPS_OFF, 1);
    now = 50000;
    CHECK(!portRaToastPush(PORT_RA_TOAST_PAUSED, "Allow Noclip is on", NULL));
    CHECK(!portRaToastPush(PORT_RA_TOAST_ERROR, "Server", "busy"));
    CHECK(!portRaToastPush(PORT_RA_TOAST_NOT_AWARDED, "Nope", NULL));
    CHECK(!portRaToastAny());
    CHECK(portRaToastPushFor(PORT_RA_TOAST_UNLOCK, "First", "5 points", 7001));
    CHECK(portRaToastPushFor(PORT_RA_TOAST_UNLOCK, "Second", "1 point", 7002));
    CHECK(portRaToastAny());
    portRaToastView(now, &view);
    CHECK(!view.popup && view.began && view.kind == PORT_RA_TOAST_UNLOCK && portRaToastRings(view.kind));
    portRaToastView(now + PORT_RA_TOAST_UNSEEN_MS - 1, &view);
    CHECK(!view.popup && !view.began);
    portRaToastView(now + PORT_RA_TOAST_UNSEEN_MS, &view);
    CHECK(!view.popup && view.began); /* the second one's turn */
    portRaToastView(now + 2 * PORT_RA_TOAST_UNSEEN_MS, &view);
    CHECK(!view.popup && !view.began && !portRaToastAny());

    /* out of range is the nearest setting; All is as RA-003 had it */
    portRaToastSettings(99, 1);
    CHECK(portRaToastPush(PORT_RA_TOAST_LOGIN, "Harness Game", "2 of 4"));
    portRaToastProgress("Collector", "12/20");
    portRaToastView(now + 9000, &view);
    CHECK(view.popup && view.kind == PORT_RA_TOAST_LOGIN && view.achievement == 0 && view.progress);
    portRaToastSettings(-5, 1);
    CHECK(!portRaToastPush(PORT_RA_TOAST_LOGIN, "Another", NULL));
    /* a reset keeps the settings: they are the player's, not the set's */
    portRaToastReset();
    CHECK(!portRaToastPush(PORT_RA_TOAST_LOGIN, "Another", NULL));
    portRaToastSettings(PORT_RA_POPUPS_ALL, 1);
    CHECK(portRaToastPush(PORT_RA_TOAST_LOGIN, "Another", NULL));
    portRaToastReset();
    /* a pop-up's achievement is held while it is up or waiting, and no longer once it is gone */
    portRaToastReset();
    portRaToastSettings(PORT_RA_POPUPS_ALL, 1);
    CHECK(portRaToastPushFor(PORT_RA_TOAST_UNLOCK, "One", "5 points", 71u) && portRaToastPush(PORT_RA_TOAST_ERROR, "E", NULL));
    CHECK(portRaToastPushFor(PORT_RA_TOAST_UNLOCK, "Two", "5 points", 72u));
    CHECK(portRaToastHolds(71u) && portRaToastHolds(72u) && !portRaToastHolds(73u) && !portRaToastHolds(0u));
    portRaToastReset();
    CHECK(!portRaToastHolds(71u) && !portRaToastHolds(72u));
}

void caseGroups(void); /* test_ra_menu_groups.c */

int main(void)
{
    caseList();
    caseGroups();
    caseAccount();
    caseKeyboard();
    caseMasked();
    caseSettings();
    caseBadgeRules();
    caseBadgePng();
    printf("test_ra_menu: ok\n");
    return 0;
}
