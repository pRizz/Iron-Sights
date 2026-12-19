/* FORK-131: what the ROM setup window says and where its parts are; see
 * port/include/port_rom_setup.h. No SDL and no files: scripts/port/
 * test_rom_setup.sh runs all of it. */
#include <stdio.h>
#include <string.h>

#include "port_rom_setup.h"

/* ==== why a file was refused =========================================== */

static int headIs(const unsigned char *head, size_t have, const unsigned char *magic, size_t count)
{
    return have >= count && memcmp(head, magic, count) == 0;
}

enum PortRomSetupRefusal portRomSetupClassifyHead(const unsigned char *head, size_t have)
{
    static const unsigned char zip[] = {0x50, 0x4B, 0x03, 0x04};
    static const unsigned char sevenZip[] = {0x37, 0x7A, 0xBC, 0xAF};
    static const unsigned char rar[] = {0x52, 0x61, 0x72, 0x21};
    static const unsigned char gzip[] = {0x1F, 0x8B};
    /* the three byte orders of an N64 image, as romdata.c's romdataDetectOrder */
    static const unsigned char z64[] = {0x80, 0x37, 0x12, 0x40};
    static const unsigned char v64[] = {0x37, 0x80, 0x40, 0x12};
    static const unsigned char n64[] = {0x40, 0x12, 0x37, 0x80};

    if (headIs(head, have, zip, sizeof(zip)) || headIs(head, have, sevenZip, sizeof(sevenZip))
        || headIs(head, have, rar, sizeof(rar)) || headIs(head, have, gzip, sizeof(gzip))) {
        return PORT_ROM_REFUSAL_ARCHIVE;
    }
    if (headIs(head, have, z64, sizeof(z64)) || headIs(head, have, v64, sizeof(v64))
        || headIs(head, have, n64, sizeof(n64))) {
        return PORT_ROM_REFUSAL_WRONG_CART;
    }
    return PORT_ROM_REFUSAL_NOT_A_ROM;
}

const char *portRomSetupRefusalWhat(enum PortRomSetupRefusal refusal)
{
    switch (refusal) {
    case PORT_ROM_REFUSAL_UNREADABLE: return "could not be opened";
    case PORT_ROM_REFUSAL_FOLDER:     return "is a folder";
    case PORT_ROM_REFUSAL_ARCHIVE:    return "is an archive (.zip, .7z, .rar or .gz)";
    case PORT_ROM_REFUSAL_WRONG_CART: return "is not the stock GoldenEye 007 (U) cartridge";
    case PORT_ROM_REFUSAL_NOT_A_ROM:  return "is not a Nintendo 64 ROM";
    default:                          return "";
    }
}

const char *portRomSetupRefusalAdvice(enum PortRomSetupRefusal refusal)
{
    switch (refusal) {
    case PORT_ROM_REFUSAL_UNREADABLE: return "Check that the file still exists and that you may read it, then try again.";
    case PORT_ROM_REFUSAL_FOLDER:     return "Drop the ROM file itself: a .z64, .v64 or .n64 file.";
    case PORT_ROM_REFUSAL_ARCHIVE:    return "Extract the ROM from it first, then drop the .z64, .v64 or .n64 file.";
    case PORT_ROM_REFUSAL_WRONG_CART: return "A modded ROM, another region or a bad dump cannot be used.";
    case PORT_ROM_REFUSAL_NOT_A_ROM:  return "Iron Sights needs your GoldenEye 007 (U) ROM: a .z64, .v64 or .n64 file.";
    default:                          return "";
    }
}

/* ==== names and paths ================================================== */

static int isSeparator(char c)
{
    return c == '/' || c == '\\';
}

const char *portRomSetupBaseName(const char *path)
{
    const char *name = path;
    const char *c;

    for (c = path; *c != '\0'; c++) {
        if (isSeparator(*c)) {
            name = c + 1;
        }
    }
    return name;
}

void portRomSetupElide(char *out, size_t size, const char *text, size_t maxChars)
{
    const size_t len = strlen(text);
    size_t head, tail;

    if (size == 0) {
        return;
    }
    if (len <= maxChars || maxChars < 5) {
        snprintf(out, size, "%s", text);
        return;
    }
    /* the end of a path or a file name says more than its middle */
    tail = (maxChars - 3) / 2;
    head = maxChars - 3 - tail;
    snprintf(out, size, "%.*s...%s", (int) head, text, text + len - tail);
}

int portRomSetupDestPath(char *out, size_t size, const char *dataDir, const char *name, int attempt)
{
    const char *dot = strrchr(name, '.');
    const size_t dirLen = strlen(dataDir);
    const char *separator = (dirLen > 0 && isSeparator(dataDir[dirLen - 1])) ? "" :
#ifdef _WIN32
        "\\";
#else
        "/";
#endif
    int written;

    if (attempt <= 0) {
        written = snprintf(out, size, "%s%s%s", dataDir, separator, name);
    } else if (dot == NULL || dot == name) {
        written = snprintf(out, size, "%s%s%s (%d)", dataDir, separator, name, attempt + 1);
    } else {
        written = snprintf(out, size, "%s%s%.*s (%d)%s", dataDir, separator, (int) (dot - name), name, attempt + 1, dot);
    }
    return written > 0 && (size_t) written < size;
}

static int sameChar(char a, char b)
{
    if (isSeparator(a) && isSeparator(b)) {
        return 1;
    }
#ifdef _WIN32
    /* Windows file names do not tell capitals from small letters */
    if (a >= 'A' && a <= 'Z') a = (char) (a - 'A' + 'a');
    if (b >= 'A' && b <= 'Z') b = (char) (b - 'A' + 'a');
#endif
    return a == b;
}

int portRomSetupIsInside(const char *path, const char *dir)
{
    const char *name = portRomSetupBaseName(path);
    size_t dirLen = strlen(dir);
    size_t parentLen = (size_t) (name - path);
    size_t i;

    while (dirLen > 0 && isSeparator(dir[dirLen - 1])) {
        dirLen--;
    }
    while (parentLen > 0 && isSeparator(path[parentLen - 1])) {
        parentLen--;
    }
    if (dirLen == 0 || dirLen != parentLen || name[0] == '\0') {
        return 0;
    }
    for (i = 0; i < dirLen; i++) {
        if (!sameChar(path[i], dir[i])) {
            return 0;
        }
    }
    return 1;
}

/* ==== where things are ================================================= */

void portRomSetupLayout(struct PortRomSetupLayout *out)
{
    /* Choose File, Open Data Folder, Quit: one row, centred, 20 apart */
    static const int widths[PORT_ROM_BUTTON_COUNT] = {200, 230, 120};
    const int gap = 20;
    int total = gap * (PORT_ROM_BUTTON_COUNT - 1);
    int x, i;

    for (i = 0; i < PORT_ROM_BUTTON_COUNT; i++) {
        total += widths[i];
    }
    out->drop.x = 40;
    out->drop.y = 112;
    out->drop.w = PORT_ROM_SETUP_WIDTH - 80;
    out->drop.h = 150;
    x = (PORT_ROM_SETUP_WIDTH - total) / 2;
    for (i = 0; i < PORT_ROM_BUTTON_COUNT; i++) {
        out->buttons[i].x = x;
        out->buttons[i].y = 340;
        out->buttons[i].w = widths[i];
        out->buttons[i].h = 44;
        x += widths[i] + gap;
    }
}

const char *portRomSetupButtonLabel(enum PortRomSetupButton button)
{
    switch (button) {
    case PORT_ROM_BUTTON_CHOOSE: return "Choose File...";
    case PORT_ROM_BUTTON_FOLDER: return "Open Data Folder";
    case PORT_ROM_BUTTON_QUIT:   return "Quit";
    default:                     return "";
    }
}

enum PortRomSetupButton portRomSetupButtonAt(const struct PortRomSetupLayout *layout, int x, int y)
{
    int i;

    for (i = 0; i < PORT_ROM_BUTTON_COUNT; i++) {
        const struct PortRomSetupRect *r = &layout->buttons[i];
        if (x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h) {
            return (enum PortRomSetupButton) i;
        }
    }
    return PORT_ROM_BUTTON_NONE;
}

enum PortRomSetupButton portRomSetupFocusStep(enum PortRomSetupButton focus, int step)
{
    int next = (int) focus;

    if (next < 0 || next >= PORT_ROM_BUTTON_COUNT) {
        /* nothing has the focus yet: the first key takes the nearest end */
        return step < 0 ? PORT_ROM_BUTTON_QUIT : PORT_ROM_BUTTON_CHOOSE;
    }
    next = (next + step) % PORT_ROM_BUTTON_COUNT;
    if (next < 0) {
        next += PORT_ROM_BUTTON_COUNT;
    }
    return (enum PortRomSetupButton) next;
}
