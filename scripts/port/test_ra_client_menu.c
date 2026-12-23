/* RetroAchievements client harness, RA-004's case (FORK-136): the menus'
 * pages filled from rcheevos (port_ra_menu.c), a login from the menu
 * (port_ra_client.c) and the badges (port_ra_badges.c), against
 * test_ra_client.c's stand-in server. The set, its badges and their
 * "pictures" are made up: a stand-in picture is the three letters PNG and
 * one byte, its colour, which this file's stand-in decoder reads; the real
 * decoder and the badges' pure rules are in scripts/port/test_ra_menu.sh.
 *
 *   test_ra_client menu DIR
 */
#include "port_ra_badges.h"
#include "port_ra_levels.h"
#include "port_ra_menu.h"
#include "port_ra_pages.h"
#include "port_ra_toast.h"
#include "test_ra_client.h"

/* Five achievements: three name Dam and one Depot; 7205 shares 7201's
 * picture. 7201 is earned on the third frame; the others when the mapped
 * word holds their number. */
static const char *const sMenuSetJson =
    "{\"Success\":true,\"GameId\":4242,\"Title\":\"Harness Game\",\"ConsoleId\":2,"
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"RichPresenceGameId\":4242,\"RichPresencePatch\":\"\",\"Sets\":[{"
    "\"AchievementSetId\":4243,\"GameId\":4242,\"Title\":null,\"Type\":\"core\","
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"Achievements\":["
    "{\"ID\":7201,\"Title\":\"Dam Runner\",\"Description\":\"Finish Dam quickly\",\"Flags\":3,\"Points\":5,"
    "\"MemAddr\":\"1=1.3.\",\"Author\":\"a\",\"BadgeName\":\"00001\",\"Created\":1,\"Modified\":1},"
    "{\"ID\":7202,\"Title\":\"Depot Ghost\",\"Description\":\"Leave Depot unseen\",\"Flags\":3,\"Points\":10,"
    "\"MemAddr\":\"0xH0020=9\",\"Author\":\"a\",\"BadgeName\":\"00002\",\"Created\":1,\"Modified\":1},"
    "{\"ID\":7203,\"Title\":\"Anywhere\",\"Description\":\"Do a thing\",\"Flags\":3,\"Points\":1,"
    "\"MemAddr\":\"0xH0020=8\",\"Author\":\"a\",\"BadgeName\":\"00003\",\"Created\":1,\"Modified\":1},"
    "{\"ID\":7204,\"Title\":\"Dam Collector\",\"Description\":\"Collect in Dam\",\"Flags\":3,\"Points\":2,"
    "\"MemAddr\":\"0xH0020=6\",\"Author\":\"a\",\"BadgeName\":\"00004\",\"Created\":1,\"Modified\":1},"
    "{\"ID\":7205,\"Title\":\"Shares A Picture\",\"Description\":\"With Dam Runner in Dam\",\"Flags\":3,\"Points\":3,"
    "\"MemAddr\":\"0xH0020=5\",\"Author\":\"a\",\"BadgeName\":\"00001\",\"Created\":1,\"Modified\":1}"
    "],\"Leaderboards\":[]}]}";

/* ---- the game's side of the badges (port_ra_badges.h) ----------------------- */

static int sLoadTime;                       /* what the game says of loading: 0 in play */
static int sStores;                         /* pictures handed to the game */
static unsigned short sStored[PORT_RA_BADGES]; /* each slot's first texel */

int portRaGameLoadTime(void)
{
    return sLoadTime;
}

int portRaGameBadgeStore(int slot, const unsigned short *texels)
{
    CHECK(slot >= 0 && slot < PORT_RA_BADGES);
    CHECK(sLoadTime != 0); /* never decoded while a mission is played */
    sStored[slot] = texels[PORT_RA_BADGE_SIDE * PORT_RA_BADGE_SIDE - 1];
    sStores++;
    return 1;
}

int portRaBadgePng(const unsigned char *png, size_t size, unsigned short *texels)
{
    int i;

    if (size != 4 || memcmp(png, "PNG", 3) != 0) {
        return 0;
    }
    for (i = 0; i < PORT_RA_BADGE_SIDE * PORT_RA_BADGE_SIDE; i++) {
        texels[i] = png[3];
    }
    return 1;
}

/* The stand-in server's badges: two pictures, one answer that is no
 * picture, and one that is not there. */
int testBadgeAnswer(const Request *request, PortHttpAnswer *answer)
{
    if (strstr(request->post, "/Badge/") == NULL) {
        return 0;
    }
    answer->answered = 1;
    answer->status = 200;
    answer->reason = "";
    if (strstr(request->post, "/Badge/00001.png") != NULL) {
        answer->body = "PNG\x11";
        answer->body_size = 4;
    } else if (strstr(request->post, "/Badge/00002.png") != NULL) {
        answer->body = "PNG\x22";
        answer->body_size = 4;
    } else if (strstr(request->post, "/Badge/00003.png") != NULL) {
        answer->body = "not a picture";
        answer->body_size = 13;
    } else {
        answer->status = 404;
        answer->body = "";
        answer->reason = "Not Found";
    }
    return 1;
}

static int badgeRequests(const char *maybe_name)
{
    char part[40];
    int i, n = 0;

    snprintf(part, sizeof(part), "/Badge/%s", maybe_name != NULL ? maybe_name : "");
    for (i = 0; i < gTestRequestCount; i++) {
        n += strstr(gTestRequests[i].post, part) != NULL;
    }
    return n;
}

/* ---- the folder's list ------------------------------------------------------ */

/* The line of the open group's page that is text, or -1. */
static int listLine(const char *text)
{
    char expected[PORT_RA_PAGES_TEXT + 2];
    int i;

    snprintf(expected, sizeof(expected), "%s\n", text);
    for (i = 0; portRaGroupPage.info_line(i) != NULL; i++) {
        if (strcmp(portRaGroupPage.info_line(i), expected) == 0) {
            return i;
        }
    }
    return -1;
}

/* 1 when the index's only sentence is text. */
static int indexIs(const char *text)
{
    char expected[PORT_RA_PAGES_TEXT + 2];

    snprintf(expected, sizeof(expected), "%s\n", text);
    return strcmp(portRaListPage.info_line(0), expected) == 0 && portRaListPage.info_line(1) == NULL;
}

static int groupIs(int group, const char *row)
{
    char expected[PORT_RA_PAGES_TEXT + 2];

    snprintf(expected, sizeof(expected), "%s\n", row);
    return strcmp(portRaMenuGroupLabel(group), expected) == 0;
}

/* The system's browser, for this harness: what it was asked for, and whether it comes. */
static char sSiteAsked[96];
static int sSiteAsks;
static int sSiteComes = 1;
static int sSiteCan = 1;

int portRaSiteCanOpen(void)
{
    return sSiteCan;
}

int portRaSiteOpen(const char *url)
{
    snprintf(sSiteAsked, sizeof(sSiteAsked), "%s", url);
    sSiteAsks++;
    return sSiteComes;
}

static int accountIs(int row, const char *text)
{
    char expected[PORT_RA_PAGES_TEXT + 2];

    snprintf(expected, sizeof(expected), "%s\n", text);
    return strcmp(portRaAccountPage.info_line(row), expected) == 0;
}

void caseMenu(void)
{
    PortRaToastView view;
    char text[2048];
    unsigned serial;
    const int dam = PORT_RA_GROUP_MISSION + PORT_RA_LEVEL_DAM, depot = PORT_RA_GROUP_MISSION + PORT_RA_LEVEL_DEPOT;
    int i, runner, sharer, collector, met, asks;

    gTestSetJson = sMenuSetJson;
    portRaRomLoaded(gTestRom, sizeof(gTestRom));
    testFrames(3);
    CHECK(gTestRequestCount == 0);

    /* logged out: the page says so, Log In is offered and Log Out is not */
    CHECK(accountIs(0, "Not logged in.") && portRaAccountPage.info_line(PORT_RA_PAGES_ACCOUNT_ROWS) == NULL);
    CHECK(portRaAccountPage.info_line(-1) == NULL);
    CHECK(strcmp(portRaAccountPage.action_label(0), "Log In\n") == 0);
    CHECK(strcmp(portRaAccountPage.action_label(1), "Log Out\n") == 0);
    CHECK(!portRaAccountPage.has_files() && !portRaMenuLoggedIn() && portRaMenuCanLogin());
    CHECK(portRaMenuStoredUser()[0] == '\0');
    CHECK(listLine("Log in on the Account page to see the") == 0 && portRaListPage.action_label(0) == NULL);
    CHECK(strcmp(portRaListPage.info_line(0), "Log in on the Account page to see the\n") == 0);
    CHECK(portRaMenuGroupCount() == 0 && portRaMenuGroupAt(0) == -1);
    /* View on RetroAchievements, logged out: there is no game to name, and no browser is asked */
    CHECK(strcmp(portRaMenuSiteLabel(), "View on RetroAchievements\n") == 0);
    CHECK(portRaMenuSiteOpen() == PORT_RA_SITE_NO_GAME && sSiteAsks == 0);
    CHECK(strcmp(portRaMenuSiteLabel(), "Log in to see the game's page\n") == 0);
    portRaMenuSiteReset();
    CHECK(strcmp(portRaMenuSiteLabel(), "View on RetroAchievements\n") == 0);
    CHECK(portRaListPage.action_label(1) == NULL && !portRaListPage.has_files());
    CHECK(portRaGroupPage.action_label(0) == NULL && !portRaGroupPage.has_files());
    CHECK(strcmp(portRaMenuWatchAccountLine(0), "Not logged in.\n") == 0);
    CHECK(strstr(portRaMenuWatchAccountLine(1), "main menu") != NULL);
    CHECK(strcmp(portRaMenuWatchListLine(0), "Log in from the main menu's\n") == 0);
    serial = portRaMenuListSerial();
    CHECK(portRaMenuListSerial() == serial); /* laid out once, not at every look */

    /* a login typed in the menu: a name that cannot be one is refused before anything is sent */
    CHECK(!portRaMenuUsernameValid("two words") && !portRaMenuUsernameValid("") && portRaMenuUsernameValid("tester"));
    CHECK(portRaMenuLogin("tester", "wrong"));
    CHECK(!portRaMenuCanLogin() && accountIs(0, "Logging in..."));
    CHECK(strcmp(portRaAccountPage.action_label(0), "Logging In...\n") == 0);
    CHECK(!portRaMenuLogin("tester", TEST_PASSWORD)); /* one request at a time */
    testFrames(2);
    CHECK(accountIs(0, "Not logged in.") && strstr(portRaAccountPage.info_line(1), "The last login failed: ") != NULL);
    CHECK(portRaMenuCanLogin() && testCountRequests("login2") == 1);
    testReadFile("Data/RetroAchievements/login.ini", text, sizeof(text));
    CHECK(text[0] == '\0');

    CHECK(portRaMenuLogin("tester", TEST_PASSWORD));
    testFrames(10);
    CHECK(accountIs(0, "Logged in as tester.") && accountIs(1, "Harness Game"));
    CHECK(accountIs(2, "1 of 5 earned (20.0%), 5 of 21 points."));
    CHECK(accountIs(3, "Achievements are active, in casual mode.") && accountIs(4, ""));
    CHECK(strcmp(portRaAccountPage.action_label(0), "Change Player\n") == 0);
    CHECK(portRaAccountPage.has_files() && portRaMenuLoggedIn());
    CHECK(strcmp(portRaMenuStoredUser(), "tester") == 0);
    testReadFile("Data/RetroAchievements/login.ini", text, sizeof(text));
    CHECK(strstr(text, "token=" TEST_TOKEN "\n") != NULL && strstr(text, TEST_PASSWORD) == NULL);
    CHECK(strstr(testFindRequest("startsession")->post, "h=0") != NULL);
    CHECK(strcmp(portRaMenuWatchAccountLine(0), "Logged in as tester.\n") == 0);
    /* the fair-play pause shows on the page while it lasts */
    gTestFair.allow_noclip = 1;
    testFrames(1);
    CHECK(accountIs(3, "Paused for fair play: Allow Noclip."));
    gTestFair.allow_noclip = 0;
    testFrames(1);
    CHECK(accountIs(3, "Achievements are active, in casual mode."));

    /* View on RetroAchievements, with the set loaded: the game's page by its number, with no
     * name and no token in it, and the row says what came of the press */
    CHECK(portRaMenuSiteOpen() == PORT_RA_SITE_OPENED && sSiteAsks == 1);
    CHECK(strcmp(sSiteAsked, "https://retroachievements.org/game/4242") == 0);
    CHECK(strstr(sSiteAsked, TEST_TOKEN) == NULL && strstr(sSiteAsked, "tester") == NULL);
    CHECK(strcmp(portRaMenuSiteLabel(), "Opened in your browser\n") == 0);
    sSiteComes = 0;
    CHECK(portRaMenuSiteOpen() == PORT_RA_SITE_FAILED && sSiteAsks == 2);
    CHECK(strcmp(portRaMenuSiteLabel(), "No browser could be opened\n") == 0);
    sSiteComes = 1;
    portRaMenuSiteReset();
    CHECK(strcmp(portRaMenuSiteLabel(), "View on RetroAchievements\n") == 0);

    /* the list's index: the count, and a row for each group that holds an achievement */
    CHECK(portRaMenuListSerial() != serial);
    serial = portRaMenuListSerial();
    CHECK(indexIs("1 of 5 earned (20.0%), 5 of 21 points."));
    CHECK(portRaMenuGroupCount() == 4 && portRaMenuGroupAt(0) == PORT_RA_GROUP_EARNED && portRaMenuGroupAt(1) == dam);
    CHECK(portRaMenuGroupAt(2) == depot && portRaMenuGroupAt(3) == PORT_RA_GROUP_GENERAL && portRaMenuGroupAt(4) == -1);
    CHECK(groupIs(PORT_RA_GROUP_EARNED, "Earned (1)") && groupIs(dam, "Dam, 1 of 3"));
    CHECK(groupIs(depot, "Depot, 0 of 1") && groupIs(PORT_RA_GROUP_GENERAL, "General, 0 of 1"));
    CHECK(strcmp(portRaMenuGroupLabel(-1), "\n") == 0 && strcmp(portRaMenuGroupLabel(PORT_RA_GROUPS), "\n") == 0);
    CHECK(portRaGroupPage.info_line(0) == NULL); /* no group is open yet */
    /* a group's page: those to earn with what they ask, then the earned, each two rows at least */
    portRaMenuGroupOpen(dam);
    CHECK(strcmp(portRaMenuGroupTitle(), "Dam\n") == 0 && portRaMenuListSerial() != serial);
    serial = portRaMenuListSerial();
    CHECK(listLine("1 of 3 earned (33.3%).") == 0 && portRaMenuListLineKind(0) == PORT_RA_LINE_NOTE);
    collector = listLine("Dam Collector (2)");
    sharer = listLine("Shares A Picture (3)");
    runner = listLine("Dam Runner (5)");
    CHECK(collector == 1 && sharer >= collector + 2 && runner >= sharer + 2);
    CHECK(listLine("Collect in Dam") == collector + 1 && portRaMenuListLineKind(collector + 1) == PORT_RA_LINE_TEXT);
    CHECK(portRaMenuListLineKind(runner) == PORT_RA_LINE_TITLE && portRaMenuListLineEarned(runner));
    CHECK(listLine("Finish Dam quickly") == runner + 1 && portRaMenuListLineEarned(runner + 1));
    CHECK(portRaMenuListLineKind(collector) == PORT_RA_LINE_TITLE && !portRaMenuListLineEarned(collector));
    CHECK(listLine("Depot Ghost (10)") == -1 && listLine("Anywhere (1)") == -1);
    for (i = 0; portRaGroupPage.info_line(i) != NULL; i++) {
    }
    CHECK(i >= 7 && portRaMenuListLineKind(i) == PORT_RA_LINE_BLANK && portRaMenuListLineBadge(i) == -1);
    /* a title is a link where a browser can be asked. A press asks for that achievement's page
     * by its number, with no name and no token; the title under the cursor then says what came
     * of it, until the cursor is on another title */
    asks = sSiteAsks;
    sSiteComes = 1;
    CHECK(portRaMenuListLineLink(runner) && portRaMenuListLineLink(collector) && portRaMenuListLineLink(sharer));
    CHECK(!portRaMenuListLineLink(0) && !portRaMenuListLineLink(runner + 1) && !portRaMenuListLineLink(-1));
    CHECK(!portRaMenuListLineLink(i) && portRaMenuListLineSays(runner) == NULL);
    CHECK(portRaMenuListLineOpen(runner + 1) == PORT_RA_SITE_NOT && portRaMenuListLineOpen(0) == PORT_RA_SITE_NOT);
    CHECK(sSiteAsks == asks);
    CHECK(portRaMenuListLineOpen(runner) == PORT_RA_SITE_OPENED && sSiteAsks == asks + 1);
    CHECK(strcmp(sSiteAsked, "https://retroachievements.org/achievement/7201") == 0);
    CHECK(strstr(sSiteAsked, TEST_TOKEN) == NULL && strstr(sSiteAsked, "tester") == NULL);
    CHECK(portRaMenuListLineSays(runner) != NULL && strcmp(portRaMenuListLineSays(runner), "Opened in your browser\n") == 0);
    CHECK(portRaMenuListLineSays(collector) == NULL && portRaMenuListLineSays(runner) == NULL);
    sSiteComes = 0;
    CHECK(portRaMenuListLineOpen(collector) == PORT_RA_SITE_FAILED && sSiteAsks == asks + 2);
    CHECK(portRaMenuListLineSays(collector) != NULL
          && strcmp(portRaMenuListLineSays(collector), "No browser could be opened\n") == 0);
    sSiteComes = 1;
    sSiteCan = 0; /* an Apple TV, or a build with no window: no title is a link, and a press asks for nothing */
    CHECK(!portRaMenuListLineLink(runner) && portRaMenuListLineOpen(runner) == PORT_RA_SITE_NOT && sSiteAsks == asks + 2);
    sSiteCan = 1;

    /* badges. In play nothing is looked for or asked for; a badge with no picture is left out */
    CHECK(badgeRequests(NULL) == 0 && portRaBadgeSlot(7201) == -1 && portRaMenuListLineBadge(runner) == -1);
    /* a menu looks for the files; they are not there, so they are asked for, four at a time */
    sLoadTime = 1;
    testFrames(1);
    sLoadTime = 0;
    testFrames(4);
    CHECK(badgeRequests("00001.png") == 1 && badgeRequests("00002.png") == 1 && badgeRequests("00003.png") == 1);
    CHECK(badgeRequests("00004.png") == 2); /* not found: asked for once more */
    /* what arrived during play is held: no file, no decoding, no picture yet */
    CHECK(sStores == 0 && portRaBadgeSlot(7201) == -1);
    testReadFile("Data/RetroAchievements/Badges/00001.png", text, sizeof(text));
    CHECK(text[0] == '\0');
    /* the next load makes them ready, and keeps the pictures as they came */
    sLoadTime = 2;
    testFrames(3);
    sLoadTime = 0;
    portRaBadgesCounts(&i, &met);
    CHECK(i == 3 && met == 5 && sStores == 3);
    CHECK(strstr(gTestLog, "ge: ra: badges: 5 to make ready") != NULL);
    CHECK(strstr(gTestLog, "ge: ra: badge 00003 could not be decoded") != NULL);
    CHECK(strstr(gTestLog, "ge: ra: badges: 3 of 5 ready") != NULL);
    CHECK(portRaBadgeSlot(7201) >= 0 && portRaBadgeSlot(7202) >= 0 && portRaBadgeSlot(7205) >= 0);
    CHECK(portRaBadgeSlot(7203) == -1 && portRaBadgeSlot(7204) == -1 && portRaBadgeSlot(99) == -1);
    CHECK(portRaBadgeSlot(7201) != portRaBadgeSlot(7205)); /* two achievements, one picture, fetched once */
    CHECK(sStored[portRaBadgeSlot(7201)] == 0x11 && sStored[portRaBadgeSlot(7205)] == 0x11);
    CHECK(sStored[portRaBadgeSlot(7202)] == 0x22);
    CHECK(badgeRequests("00001.png") == 1 && badgeRequests(NULL) == 5);
    testReadFile("Data/RetroAchievements/Badges/00001.png", text, sizeof(text));
    CHECK(strcmp(text, "PNG\x11") == 0);
    testReadFile("Data/RetroAchievements/Badges/00003.png", text, sizeof(text));
    CHECK(text[0] == '\0'); /* only a picture that decodes is kept */
    for (i = 0; i < gTestRequestCount; i++) { /* one User-Agent, and a badge only over https */
        CHECK(strcmp(gTestRequests[i].agent, gTestRequests[0].agent) == 0);
        CHECK(strstr(gTestRequests[i].post, "/Badge/") == NULL || strncmp(gTestRequests[i].post, "https://", 8) == 0);
    }
    CHECK(portRaMenuListLineBadge(runner) == portRaBadgeSlot(7201) && portRaMenuListLineBadge(sharer) >= 0);
    CHECK(portRaMenuListLineBadge(collector) == -1 && portRaMenuListLineBadge(0) == -1); /* 00004 is not there */
    /* what a mission's load warms: the badges that can come up there, and an earned one's
     * only while its pop-up is still up or waiting */
    CHECK(portRaToastHolds(7201) && portRaBadgeDue(portRaBadgeSlot(7201), PORT_RA_LEVEL_DEPOT));
    CHECK(portRaBadgeDue(portRaBadgeSlot(7205), PORT_RA_LEVEL_DAM) && !portRaBadgeDue(portRaBadgeSlot(7205), PORT_RA_LEVEL_DEPOT));
    CHECK(portRaBadgeDue(portRaBadgeSlot(7202), PORT_RA_LEVEL_DEPOT) && !portRaBadgeDue(portRaBadgeSlot(7202), PORT_RA_LEVEL_DAM));
    CHECK(!portRaBadgeDue(-1, PORT_RA_LEVEL_DAM) && !portRaBadgeDue(PORT_RA_BADGES, PORT_RA_LEVEL_DAM));

    /* an unlock's pop-up names its achievement, for the badge; and the list is laid out again */
    for (i = 0, met = 0; i < 2 * PORT_RA_TOAST_QUEUE; i++) {
        portRaPlayView((unsigned) (gTestMicros / 1000ull), &view);
        met |= view.popup && view.kind == PORT_RA_TOAST_UNLOCK && view.achievement == 7201;
        gTestMicros += 10000000ull;
    }
    CHECK(met && portRaMenuListSerial() == serial);
    CHECK(!portRaToastHolds(7201) && !portRaBadgeDue(portRaBadgeSlot(7201), PORT_RA_LEVEL_DAM)); /* its pop-up is over */
    gTestMapped = 9;
    testFrames(2);
    CHECK(portRaMenuListSerial() != serial && indexIs("2 of 5 earned (40.0%), 15 of 21 points."));
    CHECK(groupIs(PORT_RA_GROUP_EARNED, "Earned (2)") && groupIs(depot, "Depot, 1 of 1") && portRaMenuGroupCount() == 4);
    CHECK(listLine("1 of 3 earned (33.3%).") == 0 && listLine("Dam Collector (2)") == collector); /* the open page stays Dam's */
    CHECK(portRaMenuListLineOpen(collector) == PORT_RA_SITE_OPENED && portRaMenuListLineSays(collector) != NULL);
    portRaMenuGroupOpen(PORT_RA_GROUP_EARNED);
    CHECK(strcmp(portRaMenuGroupTitle(), "Earned\n") == 0 && listLine("2 earned.") == 0);
    CHECK(portRaMenuListLineSays(collector) == NULL); /* another page's lines: the press is forgotten */
    CHECK(listLine("Depot Ghost (10)") > 0 && listLine("Leave Depot unseen") == listLine("Depot Ghost (10)") + 1);
    CHECK(listLine("Dam Runner (5)") > 0 && listLine("Dam Collector (2)") == -1);
    portRaMenuGroupOpen(PORT_RA_GROUPS); /* no such group: no page */
    CHECK(portRaGroupPage.info_line(0) == NULL && strcmp(portRaMenuGroupTitle(), "Achievement List\n") == 0);
    portRaMenuGroupOpen(depot);
    /* earned, and its pop-up still up or waiting: a mission that loads now warms its badge too */
    CHECK(portRaToastHolds(7202) && portRaBadgeDue(portRaBadgeSlot(7202), PORT_RA_LEVEL_DAM));
    portRaToastReset();
    CHECK(!portRaToastHolds(7202) && !portRaBadgeDue(portRaBadgeSlot(7202), PORT_RA_LEVEL_DEPOT));

    /* the watch's list: the mission being played, those to earn first, a screen at a time */
    gTestLevel = PORT_RA_LEVEL_DAM;
    portRaMenuWatchListRewind();
    CHECK(strcmp(portRaMenuWatchListLine(0), "This mission: 1 of 3 earned.\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLine(1), "Dam Collector (2)\n") == 0);
    CHECK(portRaMenuWatchListLineKind(1) == PORT_RA_LINE_TITLE && portRaMenuWatchListLineKind(2) == PORT_RA_LINE_TEXT);
    CHECK(strcmp(portRaMenuWatchListLine(2), "Collect in Dam\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLine(3), "Shares A Picture (3)\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLine(5), "Dam Runner (5)\n") == 0 && strcmp(portRaMenuWatchListLine(6), "\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLine(7), "\n") == 0 && strcmp(portRaMenuWatchListLine(-1), "\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLabel(0), "Next (1 of 2)\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLabel(1), "Previous\n") == 0);
    portRaMenuWatchListTurn(0);
    CHECK(strstr(portRaMenuWatchListLine(0), "Every achievement is listed") != NULL);
    CHECK(portRaMenuWatchListLineKind(0) == PORT_RA_LINE_NOTE);
    CHECK(strcmp(portRaMenuWatchListLabel(0), "Next (2 of 2)\n") == 0);
    portRaMenuWatchListTurn(0); /* past the last is the first */
    CHECK(strcmp(portRaMenuWatchListLine(1), "Dam Collector (2)\n") == 0);
    portRaMenuWatchListTurn(1);
    CHECK(strcmp(portRaMenuWatchListLabel(0), "Next (2 of 2)\n") == 0);
    /* outside a mission: the achievements that name none */
    gTestLevel = -1;
    CHECK(strcmp(portRaMenuWatchListLine(0), "0 of 1 earned.\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLine(1), "Anywhere (1)\n") == 0);
    CHECK(strcmp(portRaMenuWatchListLabel(0), "Next (1 of 1)\n") == 0);
    portRaMenuWatchListTurn(0);
    CHECK(strcmp(portRaMenuWatchListLine(1), "Anywhere (1)\n") == 0);

    /* Log Out: the login file goes, and the pages say so */
    portRaAccountPage.remove();
    CHECK(accountIs(0, "Not logged in.") && !portRaAccountPage.has_files());
    CHECK(listLine("Log in on the Account page to see the") == 0 && portRaMenuGroupCount() == 0);
    CHECK(strcmp(portRaMenuWatchListLine(0), "Log in from the main menu's\n") == 0);
    testReadFile("Data/RetroAchievements/login.ini", text, sizeof(text));
    CHECK(text[0] == '\0' && portRaMenuStoredUser()[0] == '\0');
    CHECK(strstr(gTestLog, TEST_PASSWORD) == NULL && strstr(gTestLog, TEST_TOKEN) == NULL);
}
