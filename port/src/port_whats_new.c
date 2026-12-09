/* What's New (FORK-117): the compiled-in list of player-visible changes, the
 * record of the lines this player has been shown, and the page's text. See
 * port_whats_new.h. No game header is used here.
 *
 * Data/Saves/whats_new_seen.txt, beside the saves so that an update keeps it:
 *
 *     version=1
 *     1a2b3c4d          one line's hash (FNV-1a of its text), eight hex digits
 *
 * Harness runs (GE_NOINISAVE or GE_WINDOW) read the file and never write it.
 * GE_WHATSNEW=N makes the newest N lines new for one run, for captures and
 * for trying the notice in a build that was not updated; it writes nothing. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>   /* stat / mkdir: Data/Saves */
#ifdef _WIN32
#include <direct.h>     /* _mkdir */
#endif
#include "port_download_page.h"
#include "port_whats_new.h"

#define SEEN_FILE "Data/Saves/whats_new_seen.txt"
#define SEEN_VERSION 1

extern const char *portRootPath(const char *name);   /* main.c */

struct Entry {
    int isDate;          /* 1 a day's heading, 0 a line under it, -1 the end */
    const char *text;
};

static const struct Entry sEntries[] = {
#define PORT_WHATS_NEW_DATE(text) { 1, text },
#define PORT_WHATS_NEW_LINE(text) { 0, text },
#include "port_whats_new_data.h"
    { -1, NULL },
};
#define ENTRY_COUNT ((int) (sizeof(sEntries) / sizeof(sEntries[0])) - 1)

static unsigned char sNew[sizeof(sEntries) / sizeof(sEntries[0])];   /* this run's new lines */
static int sLoaded, sLineCount, sNewCount, sUnread, sAfterUpdate, sForced;
static int sShown;   /* PORT_WHATS_NEW_SHOWN_*: what the page's button came to */

static unsigned long hashOf(const char *text)
{
    unsigned long hash = 2166136261ul;

    for (; *text != '\0'; text++) {
        hash = ((hash ^ (unsigned char) *text) * 16777619ul) & 0xfffffffful;
    }
    return hash;
}

static int writesAllowed(void)
{
    return !sForced && getenv("GE_NOINISAVE") == NULL && getenv("GE_WINDOW") == NULL;
}

/* A new install has no folder for it until the first save is written. */
static void ensureFolder(void)
{
    static const char *const dirs[] = { "Data", "Data/Saves" };
    int i;

    for (i = 0; i < 2; i++) {
        struct stat st;

        if (stat(portRootPath(dirs[i]), &st) == 0) {
            continue;
        }
#ifdef _WIN32
        _mkdir(portRootPath(dirs[i]));
#else
        mkdir(portRootPath(dirs[i]), 0755);
#endif
    }
}

/* Records every line of this build as shown. */
static void save(void)
{
    FILE *f;
    int i;

    if (!writesAllowed()) {
        return;
    }
    ensureFolder();
    f = fopen(portRootPath(SEEN_FILE), "w");
    if (f == NULL) {
        fprintf(stderr, "ge: whats new: cannot write %s\n", portRootPath(SEEN_FILE));
        return;
    }
    fprintf(f, "version=%d\n", SEEN_VERSION);
    for (i = 0; i < ENTRY_COUNT; i++) {
        if (!sEntries[i].isDate) {
            fprintf(f, "%08lx\n", hashOf(sEntries[i].text));
        }
    }
    fclose(f);
}

/* Marks the newest count lines new, or with count < 0 the newest day's. */
static void markNewest(int count)
{
    int i, days = 0;

    for (i = 0; i < ENTRY_COUNT && count != 0; i++) {
        if (sEntries[i].isDate) {
            if (++days > 1 && count < 0) {
                break;
            }
        } else {
            sNew[i] = 1;
            count -= count > 0;
        }
    }
}

/* Marks the lines the record lacks; 0 when there is no record. */
static int markUnseen(void)
{
    FILE *f = fopen(portRootPath(SEEN_FILE), "r");
    char line[64];
    int i;

    if (f == NULL) {
        return 0;
    }
    for (i = 0; i < ENTRY_COUNT; i++) {
        sNew[i] = !sEntries[i].isDate;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        char *end;
        const unsigned long hash = strtoul(line, &end, 16);

        if (end != line + 8) {
            continue;   /* the version line, or one this build does not read */
        }
        for (i = 0; i < ENTRY_COUNT; i++) {
            if (sNew[i] && hashOf(sEntries[i].text) == hash) {
                sNew[i] = 0;
            }
        }
    }
    fclose(f);
    return 1;
}

static void load(void)
{
    int i;

    if (sLoaded) {
        return;
    }
    sLoaded = 1;
#ifndef GE_COMPARE   /* a comparison build's pictures follow no file (LP64-006) */
    {
        const char *force = getenv("GE_WHATSNEW");

        if (force != NULL && atoi(force) > 0) {
            sForced = 1;
            markNewest(atoi(force));
        } else if (!markUnseen()) {
            if (sAfterUpdate) {
                markNewest(-1);
            } else {
                save();   /* a first start: nothing is news */
            }
        }
    }
#endif
    for (i = 0; i < ENTRY_COUNT; i++) {
        sLineCount += !sEntries[i].isDate;
        sNewCount += sNew[i];
    }
    sUnread = sNewCount > 0;
}

int portWhatsNewUnread(void)
{
    load();
    return sUnread;
}

int portWhatsNewNewCount(void)
{
    load();
    return sNewCount;
}

void portWhatsNewOpened(void)
{
    load();
    sShown = PORT_WHATS_NEW_SHOWN_NOT;   /* the button says what it does again */
    if (sUnread) {
        sUnread = 0;
        save();
    }
}

void portWhatsNewAfterUpdate(void)
{
    sAfterUpdate = 1;
}

/* THE PAGE: one wrapped copy for each of the two widths. */
#define TEXT_MAX (PORT_WHATS_NEW_SHEET_WIDTH + 2)
struct Page {
    int width, count;
    int screen;   /* rows shown at once: a date is never left alone at a screen's foot */
    int tail;     /* rows kept for the end: the closing line and, on the sheet, its button */
    char text[PORT_WHATS_NEW_MAX_LINES][TEXT_MAX];
};
static struct Page sPages[2];

static void push(struct Page *page, const char *text)
{
    if (page->count < PORT_WHATS_NEW_MAX_LINES) {
        snprintf(page->text[page->count], TEXT_MAX, "%.*s\n", TEXT_MAX - 2, text);
        page->count++;
    }
}

/* How many characters of text the next row takes: up to the last space that
 * fits, or a whole word that is longer than a row cut at the row's end. */
static int rowLength(const char *text, int room)
{
    const int length = (int) strlen(text);
    int cut = room;

    if (length <= room) {
        return length;
    }
    while (cut > 0 && text[cut] != ' ') {
        cut--;
    }
    return cut > 0 ? cut : room;
}

/* A line as "- " rows, later ones indented; with page NULL only counts them. */
static int wrap(struct Page *page, int width, const char *text)
{
    char row[TEXT_MAX];
    int rows = 0;

    while (*text != '\0') {
        const int length = rowLength(text, width - 2);

        if (page != NULL) {
            snprintf(row, sizeof(row), "%s%.*s", rows == 0 ? "- " : "  ", length, text);
            push(page, row);
        }
        rows++;
        text += length;
        while (*text == ' ') {
            text++;
        }
    }
    return rows;
}

/* How many blank rows take the next rows to the top of the next screen, when
 * they do not fit in what is left of this one. Rows longer than a screen
 * start one too, so that their date is never left at a screen's foot. */
static int padFor(const struct Page *page, int rows)
{
    const int left = page->screen - page->count % page->screen;

    return (rows < page->screen ? rows : page->screen) > left ? left : 0;
}

/* Pushes heading, then the new lines (isNew 1) or the others under their
 * dates. A line stays on one screen with the date and heading above it. 0 once
 * a line does not fit above the page's tail, which is kept for the closing line. */
static int pushSection(struct Page *page, int isNew, const char *heading)
{
    const char *date = NULL;
    int i;

    for (i = 0; i < ENTRY_COUNT; i++) {
        int rows, pad, gap;

        if (sEntries[i].isDate) {
            date = sEntries[i].text;
            continue;
        }
        if (sNew[i] != isNew) {
            continue;
        }
        rows = (heading != NULL) + (date != NULL) + wrap(NULL, page->width, sEntries[i].text);
        /* a blank row sets a later heading apart, unless it starts a screen */
        gap = heading != NULL && page->count % page->screen != 0 && padFor(page, rows + 1) == 0;
        pad = padFor(page, rows + gap);
        if (page->count + pad + gap + rows > PORT_WHATS_NEW_MAX_LINES - page->tail) {
            return 0;
        }
        for (pad += gap; pad > 0; pad--) {
            push(page, "");
        }
        if (heading != NULL) {
            push(page, heading);
            heading = NULL;
        }
        if (date != NULL) {
            push(page, date);
            date = NULL;
        }
        wrap(page, page->width, sEntries[i].text);
    }
    return 1;
}

static const struct Page *pageFor(int width)
{
    struct Page *page = &sPages[width == PORT_WHATS_NEW_WATCH_WIDTH];
    int whole, pad;

    if (page->width == width) {
        return page;
    }
    load();
    page->width = width > TEXT_MAX - 2 ? TEXT_MAX - 2 : width;
    page->screen = width == PORT_WHATS_NEW_WATCH_WIDTH ? PORT_WHATS_NEW_WATCH_ROWS : PORT_WHATS_NEW_SHEET_ROWS;
    /* The watch's buttons are rows of their own under every screen. The
     * sheet's button follows the closing line and a blank row (front.c), so
     * those three stay on one screen. */
    page->tail = width == PORT_WHATS_NEW_WATCH_WIDTH ? 1 : PORT_WHATS_NEW_SHEET_TAIL;
    page->count = 0;
    if (sNewCount == 0) {
        whole = pushSection(page, 0, NULL);
    } else {
        whole = pushSection(page, 1, "New since your last build:")
             && pushSection(page, 0, "Earlier:");
    }
    /* The pad cannot pass the page's end: the sections stopped a tail short
     * of it, and the sheet's page is a whole number of screens. */
    for (pad = padFor(page, page->tail); pad > 0; pad--) {
        push(page, "");
    }
    push(page, whole ? "That is every change so far." : "The full list has the rest.");
    page->width = width;
    return page;
}

const char *portWhatsNewPageLine(int width, int i)
{
    const struct Page *page = pageFor(width);

    return (i >= 0 && i < page->count) ? page->text[i] : NULL;
}

/* THE OPTIONS FOLDER'S PAGE (front.c draws a PortDownloadPage's lines). */
static const char *sheetLine(int i)
{
    return portWhatsNewPageLine(PORT_WHATS_NEW_SHEET_WIDTH, i);
}

/* FULL LIST ON GITHUB: the one button, in both menus. */
#define GITHUB "https://github.com/"
#define RELEASES "/releases"
#define FULL_LIST "/blob/HEAD/WHATS_NEW.md"   /* HEAD: whatever the default branch is called */

int portWhatsNewFullListUrl(const char *releases_url, char *out, int size)
{
    const int length = releases_url != NULL ? (int) strlen(releases_url) : 0;
    const int repo = length - (int) (sizeof(RELEASES) - 1);   /* GITHUB "OWNER/REPO" */
    int i, slashes = 0;

    if (size > 0) {
        out[0] = '\0';
    }
    /* longer than GITHUB by now, so the comparison stays inside it */
    if (repo <= (int) (sizeof(GITHUB) - 1) || memcmp(releases_url, GITHUB, sizeof(GITHUB) - 1) != 0
        || strcmp(releases_url + repo, RELEASES) != 0) {
        return 0;
    }
    for (i = (int) (sizeof(GITHUB) - 1); i < repo; i++) {
        const char c = releases_url[i];

        slashes += c == '/';
        if (c != '/' && c != '-' && c != '_' && c != '.' && !(c >= '0' && c <= '9')
            && !(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z')) {
            return 0;
        }
    }
    if (slashes != 1 || releases_url[sizeof(GITHUB) - 1] == '/' || releases_url[repo - 1] == '/'
        || repo + (int) sizeof(FULL_LIST) > size) {
        return 0;
    }
    snprintf(out, (size_t) size, "%.*s%s", repo, releases_url, FULL_LIST);
    return 1;
}

const char *portWhatsNewOpenLabel(void)
{
    return sShown == PORT_WHATS_NEW_SHOWN_OPENED ? "Opened in your browser\n"
         : sShown == PORT_WHATS_NEW_SHOWN_LINK ? "Use the link on the page\n"
         : sShown == PORT_WHATS_NEW_SHOWN_FAILED ? "No browser could be opened\n"
         : "Full list on GitHub\n";
}

void portWhatsNewOpenFullList(void)
{
    sShown = portWhatsNewShowFullList();
}

static const char *sheetAction(int action)
{
#ifdef GE_TVOS
    (void) action;
    return NULL;   /* TV-003: an Apple TV has no browser to show the full list */
#else
    return action == 0 ? portWhatsNewOpenLabel() : NULL;   /* a text page has nothing to remove */
#endif
}

static int noFiles(void)
{
    return 0;
}

const struct PortDownloadPage portWhatsNewPage = {
    sheetLine, sheetAction, portWhatsNewOpenFullList, noFiles, NULL, NULL, "@whatsnew_open", NULL,
};

/* THE WATCH'S PAGE: a screen of rows and a button to the next screen. */
static int sWatchScreen;

static int watchScreens(void)
{
    const int count = pageFor(PORT_WHATS_NEW_WATCH_WIDTH)->count;

    return (count + PORT_WHATS_NEW_WATCH_ROWS - 1) / PORT_WHATS_NEW_WATCH_ROWS;
}

const char *portWhatsNewWatchLine(int row)
{
    const char *line = portWhatsNewPageLine(PORT_WHATS_NEW_WATCH_WIDTH, sWatchScreen * PORT_WHATS_NEW_WATCH_ROWS + row);

    return line != NULL ? line : "\n";
}

const char *portWhatsNewWatchActionLabel(void)
{
    static char label[32];

    snprintf(label, sizeof(label), "More (%d of %d)\n", sWatchScreen + 1, watchScreens());
    return label;
}

void portWhatsNewWatchAction(void)
{
    sWatchScreen = (sWatchScreen + 1) % watchScreens();
}

void portWhatsNewWatchRewind(void)
{
    sWatchScreen = 0;
}
