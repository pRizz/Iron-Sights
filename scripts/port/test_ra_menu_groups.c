/* RetroAchievements menus (FORK-136, RA-004): the achievement list's groups
 * and its two-row entries, port_ra_pages.c's, for scripts/port/test_ra_menu.sh.
 * Pure, and every entry here is made up. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_ra_pages.h"

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

void caseGroups(void);

static PortRaPagesItem made(unsigned id, const char *title, const char *description, int earned)
{
    PortRaPagesItem item;

    memset(&item, 0, sizeof(item));
    item.id = id;
    item.title = title;
    item.description = description;
    item.points = 5;
    item.earned = earned;
    return item;
}

static int rowIs(const PortRaPagesIndex *index, int group, const char *row, const char *note)
{
    char text[64];
    char expected[64];

    portRaPagesGroupRow(text, sizeof(text), index, group);
    snprintf(expected, sizeof(expected), "%s\n", row);
    if (strcmp(text, expected) != 0) {
        return 0;
    }
    portRaPagesGroupNote(text, sizeof(text), index, group);
    return strcmp(text, note) == 0;
}

static int earnedIs(unsigned earned, unsigned total, const char *text)
{
    char out[48];

    portRaPagesEarned(out, sizeof(out), earned, total);
    return strcmp(out, text) == 0;
}

static int lineIs(const PortRaPagesLine *line, int kind, const char *text)
{
    char expected[PORT_RA_PAGES_TEXT + 2];

    snprintf(expected, sizeof(expected), "%s\n", text);
    return line->kind == kind && strcmp(line->text, expected) == 0;
}

void caseGroups(void)
{
    const int dam = PORT_RA_GROUP_MISSION + PORT_RA_LEVEL_DAM;
    const int surface1 = PORT_RA_GROUP_MISSION + PORT_RA_LEVEL_SURFACE1;
    const int surface2 = PORT_RA_GROUP_MISSION + PORT_RA_LEVEL_SURFACE2;
    const int egyptian = PORT_RA_GROUP_MISSION + PORT_RA_LEVEL_EGYPTIAN;
    PortRaPagesLine lines[16];
    PortRaPagesList list;
    PortRaPagesIndex index;
    PortRaPagesItem item;
    int group, held;

    /* the groups are numbered: three by state, one a mission, General, and those that cannot be earned */
    CHECK(PORT_RA_GROUP_GENERAL == PORT_RA_GROUP_MISSION + PORT_RA_LEVELS && PORT_RA_GROUPS == PORT_RA_GROUP_UNSUPPORTED + 1);
    CHECK(strcmp(portRaPagesGroupName(PORT_RA_GROUP_EARNED), "Earned") == 0 && strcmp(portRaPagesGroupName(dam), "Dam") == 0);
    CHECK(strcmp(portRaPagesGroupName(surface2), "Surface 2") == 0 && strcmp(portRaPagesGroupName(egyptian), "Egyptian") == 0);
    CHECK(strcmp(portRaPagesGroupName(PORT_RA_GROUP_GENERAL), "General") == 0);
    CHECK(strcmp(portRaPagesGroupName(PORT_RA_GROUP_UNSUPPORTED), "Cannot Be Earned Here") == 0);
    CHECK(strcmp(portRaLevelName(-1), "") == 0 && strcmp(portRaLevelName(PORT_RA_LEVELS), "") == 0);
    for (group = 0; group < PORT_RA_GROUPS; group++) {
        CHECK(portRaPagesGroupName(group)[0] != '\0' && strlen(portRaPagesGroupName(group)) <= 21);
    }

    /* an achievement is in the group of each mission its description names, or in General */
    item = made(1, "A", "Finish Dam on Agent", 0);
    CHECK(portRaPagesGroupHolds(dam, &item) && !portRaPagesGroupHolds(PORT_RA_GROUP_GENERAL, &item));
    CHECK(!portRaPagesGroupHolds(PORT_RA_GROUP_EARNED, &item) && !portRaPagesGroupHolds(surface1, &item));
    item = made(2, "B", "Finish Surface without the map", 1); /* the name two missions share: the first of them */
    CHECK(portRaPagesGroupHolds(surface1, &item) && !portRaPagesGroupHolds(surface2, &item));
    CHECK(portRaPagesGroupHolds(PORT_RA_GROUP_EARNED, &item) && !portRaPagesGroupHolds(dam, &item));
    item = made(6, "Surface II [A]", "Finish the Surface mission", 0); /* unless its title numbers it */
    CHECK(!portRaPagesGroupHolds(surface1, &item) && portRaPagesGroupHolds(surface2, &item));
    item = made(7, "F", "Finish the second Surface mission", 0); /* or its description does */
    CHECK(!portRaPagesGroupHolds(surface1, &item) && portRaPagesGroupHolds(surface2, &item));
    item = made(8, "Surface II", "Shoot a hat off", 0); /* a title names no mission by itself */
    CHECK(portRaPagesGroupHolds(PORT_RA_GROUP_GENERAL, &item) && !portRaPagesGroupHolds(surface2, &item));
    item = made(3, "C", "Shoot a hat off", 0);
    CHECK(portRaPagesGroupHolds(PORT_RA_GROUP_GENERAL, &item));
    for (group = 0, held = 0; group < PORT_RA_GROUPS; group++) {
        held += portRaPagesGroupHolds(group, &item);
    }
    CHECK(held == 1 && !portRaPagesGroupHolds(-1, &item) && !portRaPagesGroupHolds(PORT_RA_GROUPS, &item));
    /* the state groups hold what is still to earn: a challenge under way, one almost there, one this build cannot earn */
    item.challenge = 1;
    item.almost = 1;
    item.unsupported = 1;
    CHECK(portRaPagesGroupHolds(PORT_RA_GROUP_CHALLENGES, &item) && portRaPagesGroupHolds(PORT_RA_GROUP_ALMOST, &item));
    CHECK(portRaPagesGroupHolds(PORT_RA_GROUP_UNSUPPORTED, &item));
    item.earned = 1;
    CHECK(!portRaPagesGroupHolds(PORT_RA_GROUP_CHALLENGES, &item) && !portRaPagesGroupHolds(PORT_RA_GROUP_ALMOST, &item));
    CHECK(!portRaPagesGroupHolds(PORT_RA_GROUP_UNSUPPORTED, &item) && portRaPagesGroupHolds(PORT_RA_GROUP_EARNED, &item));
    item = made(4, "D", NULL, 0); /* no description: General */
    CHECK(portRaPagesGroupHolds(PORT_RA_GROUP_GENERAL, &item));

    /* the index counts each group: a mission's row says how many of its own are earned */
    memset(&index, 0, sizeof(index));
    item = made(1, "A", "Finish Dam on Agent", 0);
    portRaPagesIndexAdd(&index, &item);
    item = made(5, "E", "Finish Dam on 00 Agent", 1);
    portRaPagesIndexAdd(&index, &item);
    item = made(2, "B", "Finish Surface II without the map", 1);
    portRaPagesIndexAdd(&index, &item);
    item = made(3, "C", "Shoot a hat off", 0);
    item.challenge = 1;
    portRaPagesIndexAdd(&index, &item);
    CHECK(index.total[dam] == 2 && index.earned[dam] == 1 && index.total[surface1] == 0 && index.total[surface2] == 1);
    CHECK(index.total[PORT_RA_GROUP_EARNED] == 2 && index.total[PORT_RA_GROUP_CHALLENGES] == 1);
    CHECK(index.total[PORT_RA_GROUP_ALMOST] == 0 && index.total[egyptian] == 0 && index.total[PORT_RA_GROUP_UNSUPPORTED] == 0);
    CHECK(rowIs(&index, dam, "Dam, 1 of 2", "1 of 2 earned (50.0%)."));
    CHECK(rowIs(&index, surface2, "Surface 2, 1 of 1", "1 of 1 earned (100.0%)."));
    CHECK(rowIs(&index, PORT_RA_GROUP_GENERAL, "General, 0 of 1", "0 of 1 earned (0.0%)."));
    CHECK(rowIs(&index, PORT_RA_GROUP_EARNED, "Earned (2)", "2 earned."));
    CHECK(rowIs(&index, PORT_RA_GROUP_CHALLENGES, "Challenges Under Way (1)", "1 under way."));
    CHECK(rowIs(&index, PORT_RA_GROUP_ALMOST, "Almost There (0)", "0 almost there."));
    CHECK(rowIs(&index, PORT_RA_GROUP_UNSUPPORTED, "Cannot Be Earned Here (0)", "0 cannot be earned in this build."));
    CHECK(rowIs(&index, -1, "", "0 cannot be earned in this build.") && rowIs(&index, PORT_RA_GROUPS, "", "0 cannot be earned in this build."));

    /* two rows an entry at least, for a badge two rows high: a title alone is followed by a blank row */
    portRaPagesBegin(&list, lines, 16, 30, 5);
    portRaPagesEntryRows(&list, PORT_RA_PAGES_LIST_ENTRY);
    portRaPagesNote(&list, "1 of 3 earned.");
    item = made(6, "Short", "", 0);
    portRaPagesItem(&list, &item, 0);
    CHECK(list.count == 3 && lineIs(&lines[1], PORT_RA_LINE_TITLE, "Short (5)") && lines[2].kind == PORT_RA_LINE_BLANK);
    /* one with a description takes what it takes, and an earned one keeps its description when not brief */
    item = made(7, "Told", "One line of it", 1);
    portRaPagesItem(&list, &item, 0);
    CHECK(list.count == 5 && lineIs(&lines[3], PORT_RA_LINE_TITLE, "Told (5)") && lines[3].earned);
    CHECK(lineIs(&lines[4], PORT_RA_LINE_TEXT, "One line of it") && lines[4].earned);
    /* a two-row entry does not start on a screen's last row */
    portRaPagesNote(&list, "A sentence that takes two rows of this width.");
    portRaPagesNote(&list, "And one more row.");
    CHECK(list.count == 8);
    portRaPagesNote(&list, "Nine.");
    item = made(8, "Last", "", 0);
    portRaPagesItem(&list, &item, 1);
    CHECK(list.count == 12 && lines[9].kind == PORT_RA_LINE_BLANK && lineIs(&lines[10], PORT_RA_LINE_TITLE, "Last (5)"));
    CHECK(lines[11].kind == PORT_RA_LINE_BLANK && portRaPagesScreens(&list) == 3);
    /* the game's page on the site: its number and nothing else; none for no game or too little room */
    {
        char url[64];

        CHECK(portRaPagesGameUrl(url, sizeof(url), 4242u) && strcmp(url, "https://retroachievements.org/game/4242") == 0);
        CHECK(portRaPagesGameUrl(url, sizeof(url), 4294967295u));
        CHECK(strcmp(url, "https://retroachievements.org/game/4294967295") == 0);
        CHECK(!portRaPagesGameUrl(url, sizeof(url), 0u) && url[0] == '\0');
        CHECK(!portRaPagesGameUrl(url, 47, 7u) && url[0] == '\0' && portRaPagesGameUrl(url, 48, 7u));
        /* and one achievement's page, the same way */
        CHECK(portRaPagesAchievementUrl(url, sizeof(url), 7201u));
        CHECK(strcmp(url, "https://retroachievements.org/achievement/7201") == 0);
        CHECK(portRaPagesAchievementUrl(url, sizeof(url), 4294967295u));
        CHECK(strcmp(url, "https://retroachievements.org/achievement/4294967295") == 0);
        CHECK(!portRaPagesAchievementUrl(url, sizeof(url), 0u) && url[0] == '\0');
        CHECK(!portRaPagesAchievementUrl(url, 55, 7u) && url[0] == '\0' && portRaPagesAchievementUrl(url, 56, 7u));
    }
    /* the share earned, to one decimal: 100.0 only for every one, 0.0 only for none, and none of none */
    CHECK(earnedIs(12, 141, "12 of 141 earned (8.5%)") && earnedIs(2, 7, "2 of 7 earned (28.6%)"));
    CHECK(earnedIs(1, 3, "1 of 3 earned (33.3%)") && earnedIs(2, 3, "2 of 3 earned (66.7%)"));
    CHECK(earnedIs(0, 141, "0 of 141 earned (0.0%)") && earnedIs(141, 141, "141 of 141 earned (100.0%)"));
    CHECK(earnedIs(1999, 2000, "1999 of 2000 earned (99.9%)") && earnedIs(1, 5000, "1 of 5000 earned (0.1%)"));
    CHECK(earnedIs(0, 0, "0 of 0 earned") && earnedIs(9, 7, "9 of 7 earned (100.0%)"));
    /* the totals are one line while they fit the list's, and a sentence each when they do not */
    portRaPagesBegin(&list, lines, 16, 44, 13);
    portRaPagesTotals(&list, 12, 141, 60, 990);
    CHECK(list.count == 1 && lineIs(&lines[0], PORT_RA_LINE_NOTE, "12 of 141 earned (8.5%), 60 of 990 points."));
    portRaPagesTotals(&list, 100, 141, 600, 990);
    CHECK(list.count == 3 && lineIs(&lines[1], PORT_RA_LINE_NOTE, "100 of 141 earned (70.9%)."));
    CHECK(lineIs(&lines[2], PORT_RA_LINE_NOTE, "600 of 990 points."));
    portRaPagesBegin(&list, lines, 16, 30, 5);
    /* no more rows than a screen has, and one at least */
    portRaPagesEntryRows(&list, 99);
    CHECK(list.entry == 5);
    portRaPagesEntryRows(&list, 0);
    CHECK(list.entry == 1);
}
