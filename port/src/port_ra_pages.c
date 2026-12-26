/* RetroAchievements menus: the account page's and the achievement list's
 * text in lines (port_ra_pages.h, FORK-136, RA-004). Pure. */
#include <stdio.h>
#include <string.h>

#include "port_ra_pages.h"
#include "port_ra_toast.h"

/* ---- lines ------------------------------------------------------------------ */

static void lineSet(PortRaPagesLine *line, int kind, const char *text, size_t length, unsigned id, int earned)
{
    if (length > PORT_RA_PAGES_SHEET_WIDTH) {
        length = PORT_RA_PAGES_SHEET_WIDTH;
    }
    memset(line, 0, sizeof(*line));
    memcpy(line->text, text, length);
    line->text[length] = '\n';
    line->kind = (unsigned char) kind;
    line->earned = (unsigned char) (earned != 0);
    line->id = id;
}

/* The next line of text (which starts at a word) at width characters: whole
 * words, or a word cut when it alone is longer. Returns its length and
 * moves *at past it and the spaces after it. */
static size_t wrapNext(const char **at, int width)
{
    const char *text = *at;
    size_t best = 0, end = 0;

    for (;;) {
        while (text[end] != '\0' && text[end] != ' ') {
            end++;
        }
        if (end > (size_t) width) {
            break;
        }
        best = end;
        if (text[end] == '\0') {
            break;
        }
        while (text[end] == ' ') {
            end++;
        }
    }
    if (best == 0) {
        best = strlen(text) < (size_t) width ? strlen(text) : (size_t) width;
    }
    *at = text + best;
    while (**at == ' ') {
        (*at)++;
    }
    return best;
}

/* How many lines text takes at width. */
static int wrapCount(const char *text, int width)
{
    int count = 0;

    while (*text == ' ') {
        text++;
    }
    while (*text != '\0') {
        wrapNext(&text, width);
        count++;
    }
    return count;
}

static void listPush(PortRaPagesList *list, int kind, const char *text, size_t length, unsigned id, int earned)
{
    if (list->count >= list->capacity) {
        list->cut = 1;
        return;
    }
    lineSet(&list->lines[list->count++], kind, text, length, id, earned);
}

/* Writes text wrapped: the first line as kind, the rest as more. */
static void listWrap(PortRaPagesList *list, int kind, int more, const char *text, unsigned id, int earned)
{
    int first = 1;

    while (*text == ' ') {
        text++;
    }
    while (*text != '\0') {
        const char *start = text;
        const size_t length = wrapNext(&text, list->width);

        listPush(list, first ? kind : more, start, length, first ? id : 0u, earned);
        first = 0;
    }
}

void portRaPagesBegin(PortRaPagesList *list, PortRaPagesLine *lines, int capacity, int width, int rows)
{
    memset(list, 0, sizeof(*list));
    list->lines = lines;
    list->capacity = capacity;
    list->width = width > PORT_RA_PAGES_SHEET_WIDTH ? PORT_RA_PAGES_SHEET_WIDTH : width < 8 ? 8 : width;
    list->rows = rows < 1 ? 1 : rows;
}

void portRaPagesEntryRows(PortRaPagesList *list, int rows)
{
    list->entry = rows < 1 ? 1 : rows > list->rows ? list->rows : rows;
}

void portRaPagesHeading(PortRaPagesList *list, const char *text)
{
    portRaToastAscii(list->heading, sizeof(list->heading), text);
}

/* Makes room for `needed` lines that belong together: when they fit a
 * screen but not what is left of this one, the rest of it is left blank. */
static void listKeepWhole(PortRaPagesList *list, int needed)
{
    const int used = list->count % list->rows;

    if (used == 0 || needed > list->rows || used + needed <= list->rows) {
        return;
    }
    while (list->count % list->rows != 0 && list->count < list->capacity) {
        listPush(list, PORT_RA_LINE_BLANK, "", 0, 0u, 0);
    }
}

static void listHeadingOut(PortRaPagesList *list)
{
    if (list->heading[0] == '\0') {
        return;
    }
    listPush(list, PORT_RA_LINE_HEADING, list->heading, strlen(list->heading), 0u, 0);
    list->heading[0] = '\0';
}

void portRaPagesItem(PortRaPagesList *list, const PortRaPagesItem *item, int brief)
{
    char title[PORT_RA_TOAST_TITLE + 48];
    char name[PORT_RA_TOAST_TITLE];
    char text[PORT_RA_TOAST_TEXT];
    char measured[24];
    const int with_text = !(brief && item->earned);
    int lines, needed;

    portRaToastAscii(name, sizeof(name), item->title);
    portRaToastAscii(text, sizeof(text), with_text ? item->description : "");
    portRaToastAscii(measured, sizeof(measured), item->maybe_measured);
    if (measured[0] != '\0' && !item->earned) {
        snprintf(title, sizeof(title), "%s (%u) %s", name, item->points, measured);
    } else {
        snprintf(title, sizeof(title), "%s (%u)", name, item->points);
    }
    lines = wrapCount(title, list->width) + wrapCount(text, list->width);
    needed = lines < list->entry ? list->entry : lines;
    if (list->heading[0] != '\0') {
        /* a blank line above a heading that does not start a screen */
        const int gap = list->count % list->rows != 0;

        listKeepWhole(list, needed + 1 + gap);
        if (list->count % list->rows != 0) {
            listPush(list, PORT_RA_LINE_BLANK, "", 0, 0u, 0);
        }
        listHeadingOut(list);
    } else {
        listKeepWhole(list, needed);
    }
    listWrap(list, PORT_RA_LINE_TITLE, PORT_RA_LINE_MORE, title, item->id, item->earned);
    listWrap(list, PORT_RA_LINE_TEXT, PORT_RA_LINE_TEXT, text, 0u, item->earned);
    for (; lines < list->entry; lines++) {
        listPush(list, PORT_RA_LINE_BLANK, "", 0, 0u, 0);
    }
}

void portRaPagesNote(PortRaPagesList *list, const char *text)
{
    char plain[PORT_RA_TOAST_TEXT];

    portRaToastAscii(plain, sizeof(plain), text);
    listKeepWhole(list, wrapCount(plain, list->width));
    listWrap(list, PORT_RA_LINE_NOTE, PORT_RA_LINE_NOTE, plain, 0u, 0);
}

int portRaPagesScreens(const PortRaPagesList *list)
{
    return list->count == 0 ? 1 : (list->count + list->rows - 1) / list->rows;
}

/* ---- the list's groups ------------------------------------------------------ */

typedef char GroupsAreNumbered[(PORT_RA_GROUP_GENERAL == PORT_RA_GROUP_MISSION + PORT_RA_LEVELS) ? 1 : -1];

int portRaPagesGroupHolds(int group, const PortRaPagesItem *item)
{
    if (group == PORT_RA_GROUP_EARNED) {
        return item->earned != 0;
    }
    if (group == PORT_RA_GROUP_CHALLENGES) {
        return item->challenge && !item->earned;
    }
    if (group == PORT_RA_GROUP_ALMOST) {
        return item->almost && !item->earned;
    }
    if (group == PORT_RA_GROUP_UNSUPPORTED) {
        return item->unsupported && !item->earned;
    }
    if (group == PORT_RA_GROUP_GENERAL) {
        return portRaLevelsNamed(item->description, item->title) == 0;
    }
    if (group >= PORT_RA_GROUP_MISSION && group < PORT_RA_GROUP_GENERAL) {
        return (portRaLevelsNamed(item->description, item->title) & (1u << (group - PORT_RA_GROUP_MISSION))) != 0;
    }
    return 0;
}

void portRaPagesIndexAdd(PortRaPagesIndex *index, const PortRaPagesItem *item)
{
    int group;

    for (group = 0; group < PORT_RA_GROUPS; group++) {
        if (portRaPagesGroupHolds(group, item)) {
            index->total[group]++;
            index->earned[group] = (unsigned short) (index->earned[group] + (item->earned != 0));
        }
    }
}

/* 1 for a group that mixes the earned with those to earn: its row and its
 * page say how many of its achievements are earned. */
static int groupCounts(int group)
{
    return group >= PORT_RA_GROUP_MISSION && group <= PORT_RA_GROUP_GENERAL;
}

const char *portRaPagesGroupName(int group)
{
    return group == PORT_RA_GROUP_EARNED        ? "Earned"
           : group == PORT_RA_GROUP_CHALLENGES  ? "Challenges Under Way"
           : group == PORT_RA_GROUP_ALMOST      ? "Almost There"
           : group == PORT_RA_GROUP_GENERAL     ? "General"
           : group == PORT_RA_GROUP_UNSUPPORTED ? "Cannot Be Earned Here"
                                                : portRaLevelName(group - PORT_RA_GROUP_MISSION);
}

void portRaPagesGroupRow(char *out, int size, const PortRaPagesIndex *index, int group)
{
    if (group < 0 || group >= PORT_RA_GROUPS) {
        snprintf(out, (size_t) size, "\n");
    } else if (groupCounts(group)) {
        snprintf(out, (size_t) size, "%s, %u of %u\n", portRaPagesGroupName(group), (unsigned) index->earned[group],
                 (unsigned) index->total[group]);
    } else {
        snprintf(out, (size_t) size, "%s (%u)\n", portRaPagesGroupName(group), (unsigned) index->total[group]);
    }
}

int portRaPagesGameUrl(char *out, int size, unsigned game_id)
{
    if (size > 0) {
        out[0] = '\0';
    }
    if (game_id == 0u || size < 48) { /* the address and ten digits fit in 48 */
        return 0;
    }
    snprintf(out, (size_t) size, "https://retroachievements.org/game/%u", game_id);
    return 1;
}

int portRaPagesAchievementUrl(char *out, int size, unsigned achievement_id)
{
    if (size > 0) {
        out[0] = '\0';
    }
    if (achievement_id == 0u || size < 56) { /* the address and ten digits fit in 56 */
        return 0;
    }
    snprintf(out, (size_t) size, "https://retroachievements.org/achievement/%u", achievement_id);
    return 1;
}

void portRaPagesEarned(char *out, int size, unsigned earned, unsigned total)
{
    unsigned tenths;

    if (total == 0u) { /* no share of none */
        snprintf(out, (size_t) size, "%u of %u earned", earned, total);
        return;
    }
    tenths = earned >= total ? 1000u : (earned * 1000u + total / 2u) / total;
    if (earned < total && tenths >= 1000u) {
        tenths = 999u; /* 100.0% is every one, and nothing short of it */
    }
    if (earned > 0u && tenths == 0u) {
        tenths = 1u; /* and 0.0% is none */
    }
    snprintf(out, (size_t) size, "%u of %u earned (%u.%u%%)", earned, total, tenths / 10u, tenths % 10u);
}

void portRaPagesTotals(PortRaPagesList *list, unsigned earned, unsigned total, unsigned points, unsigned points_total)
{
    char share[40];
    char text[PORT_RA_PAGES_TEXT * 2];

    portRaPagesEarned(share, sizeof(share), earned, total);
    snprintf(text, sizeof(text), "%s, %u of %u points.", share, points, points_total);
    if ((int) strlen(text) <= list->width) {
        portRaPagesNote(list, text);
        return;
    }
    snprintf(text, sizeof(text), "%s.", share); /* too long for a line: a sentence each */
    portRaPagesNote(list, text);
    snprintf(text, sizeof(text), "%u of %u points.", points, points_total);
    portRaPagesNote(list, text);
}

void portRaPagesGroupNote(char *out, int size, const PortRaPagesIndex *index, int group)
{
    const unsigned total = (group >= 0 && group < PORT_RA_GROUPS) ? index->total[group] : 0u;

    if (group >= 0 && group < PORT_RA_GROUPS && groupCounts(group)) {
        char share[40];

        portRaPagesEarned(share, sizeof(share), (unsigned) index->earned[group], total);
        snprintf(out, (size_t) size, "%s.", share);
    } else {
        snprintf(out, (size_t) size, "%u %s.", total,
                 group == PORT_RA_GROUP_EARNED       ? "earned"
                 : group == PORT_RA_GROUP_CHALLENGES ? "under way"
                 : group == PORT_RA_GROUP_ALMOST     ? "almost there"
                                                     : "cannot be earned in this build");
    }
}

/* ---- the account ------------------------------------------------------------ */

static const char *orEmpty(const char *maybe_text)
{
    return maybe_text != NULL ? maybe_text : "";
}

int portRaPagesAccount(const PortRaAccountView *view, int width, PortRaPagesLine lines[PORT_RA_PAGES_ACCOUNT_ROWS])
{
    PortRaPagesList list;
    char text[PORT_RA_TOAST_TEXT];
    const char *error = orEmpty(view->maybe_error);
    const char *paused = orEmpty(view->maybe_paused);
    int used;

    /* one screen of any height: nothing is kept whole by leaving lines blank */
    portRaPagesBegin(&list, lines, PORT_RA_PAGES_ACCOUNT_ROWS, width, PORT_RA_PAGES_ACCOUNT_ROWS * 64);
    switch (view->state) {
    case PORT_RA_ACCOUNT_OFF:
        portRaPagesNote(&list, "RetroAchievements is off in this run.");
        break;
    case PORT_RA_ACCOUNT_NO_TRANSPORT:
        portRaPagesNote(&list, "This machine cannot reach RetroAchievements: libcurl was not found.");
        break;
    case PORT_RA_ACCOUNT_LOGGED_OUT:
        portRaPagesNote(&list, "Not logged in.");
        if (error[0] != '\0') {
            snprintf(text, sizeof(text), "The last login failed: %s", error);
            portRaPagesNote(&list, text);
        }
        portRaPagesNote(&list, view->has_keyboard
                                   ? "Log in with your RetroAchievements account to earn achievements as you play. "
                                     "The password is sent once and never kept."
                                   : "Log in from the main menu: Options, Achievements.");
        break;
    case PORT_RA_ACCOUNT_LOGGING_IN:
        portRaPagesNote(&list, "Logging in...");
        break;
    default:
        snprintf(text, sizeof(text), "Logged in as %s.", orEmpty(view->user));
        portRaPagesNote(&list, text);
        if (view->state == PORT_RA_ACCOUNT_LOADING) {
            portRaPagesNote(&list, "Loading the achievements...");
        } else if (view->state == PORT_RA_ACCOUNT_NO_GAME) {
            snprintf(text, sizeof(text), "The achievements were not loaded%s%s", error[0] != '\0' ? ": " : ".", error);
            portRaPagesNote(&list, text);
        } else if (width < PORT_RA_PAGES_SHEET_WIDTH) {
            /* the watch's lines are short: said so that the longest name, count and
             * reason still end within the page's rows */
            char share[40];

            portRaPagesEarned(share, sizeof(share), view->earned, view->total);
            snprintf(text, sizeof(text), "%s.", share);
            portRaPagesNote(&list, text);
            if (view->unsupported > 0) {
                snprintf(text, sizeof(text), "%u cannot be earned here.", view->unsupported);
                portRaPagesNote(&list, text);
            }
            if (paused[0] != '\0') {
                snprintf(text, sizeof(text), "Paused: %s.", paused);
                portRaPagesNote(&list, text);
            } else {
                portRaPagesNote(&list, "Active, in casual mode.");
            }
        } else {
            portRaPagesNote(&list, orEmpty(view->game));
            portRaPagesTotals(&list, view->earned, view->total, view->points, view->points_total);
            if (view->unsupported > 0) {
                snprintf(text, sizeof(text), "%u cannot be earned in this build.", view->unsupported);
                portRaPagesNote(&list, text);
            }
            if (paused[0] != '\0') {
                snprintf(text, sizeof(text), "Paused for fair play: %s.", paused);
                portRaPagesNote(&list, text);
            } else {
                portRaPagesNote(&list, "Achievements are active, in casual mode.");
            }
        }
        break;
    }
    used = list.count;
    while (list.count < PORT_RA_PAGES_ACCOUNT_ROWS) {
        listPush(&list, PORT_RA_LINE_BLANK, "", 0, 0u, 0);
    }
    return used;
}

/* ---- typing a login --------------------------------------------------------- */

static const char sKeys[2][PORT_RA_KEY_ROWS][PORT_RA_KEY_COLS + 1] = {
    { "0123456789", "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ ?!." },
    { "!\"#$%&'()*", "+,-./:;<=>", "?@[\\]^_`{|", "}~ \0\0\0\0\0\0\0" },
};

const char *portRaPagesKeyName(char key)
{
    switch (key) {
    case '"':
        return "DOUBLE QUOTE";
    case '\'':
        return "APOSTROPHE";
    case '`':
        return "BACKTICK";
    case '\\':
        return "BACKSLASH";
    default:
        return NULL;
    }
}

char portRaPagesKey(int symbols, int row, int column)
{
    if (row < 0 || row >= PORT_RA_KEY_ROWS || column < 0 || column >= PORT_RA_KEY_COLS) {
        return '\0';
    }
    return sKeys[symbols != 0][row][column];
}

int portRaPagesKeyReaches(char c)
{
    int layer, row, column;

    if (c >= 'a' && c <= 'z') {
        c = (char) (c - 'a' + 'A');
    }
    for (layer = 0; layer < 2; layer++) {
        for (row = 0; row < PORT_RA_KEY_ROWS; row++) {
            for (column = 0; column < PORT_RA_KEY_COLS; column++) {
                if (c != '\0' && sKeys[layer][row][column] == c) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

void portRaPagesMasked(char *out, int size, const char *text, int reveal)
{
    const int length = (int) strlen(text);
    int i;

    if (size <= 0) {
        return;
    }
    for (i = 0; i < length && i < size - 1; i++) {
        out[i] = (reveal && i == length - 1) ? text[i] : '*';
    }
    out[i] = '\0';
}
