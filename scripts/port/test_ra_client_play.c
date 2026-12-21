/* RetroAchievements in play (FORK-136, RA-003): port_ra_play.c beside
 * rcheevos and test_ra_client.c's stand-in server. The fair-play pause, the
 * pop-ups rcheevos' events ask for, the unlock's sound, rich presence and a
 * Suspend Point's copy of the set's progress, with a made-up set over the
 * harness's one word of memory.
 *
 *   test_ra_client play DIR      a player's run
 *   test_ra_client switch DIR    a run with a debug switch that changes play
 */
#include "port_ra_toast.h"
#include "test_ra_client.h"

/* The word's four bytes, low first, are RetroAchievements' 0x20 to 0x23. */
static const char *const sPlaySetJson =
    "{\"Success\":true,\"GameId\":4242,\"Title\":\"Play Game\",\"ConsoleId\":2,"
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"RichPresenceGameId\":4242,"
    "\"RichPresencePatch\":\"Format:Number\\nFormatType=VALUE\\n\\nDisplay:\\nLow is @Number(0xH0020)\\n\","
    "\"Sets\":[{"
    "\"AchievementSetId\":4243,\"GameId\":4242,\"Title\":null,\"Type\":\"core\","
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"Achievements\":["
    /* true while the low byte is 5 */
    "{\"ID\":7101,\"Title\":\"Low Is Five\",\"Description\":\"Set the low byte\",\"Flags\":3,\"Points\":5,"
    "\"MemAddr\":\"0xH0020=5\",\"Author\":\"a\",\"BadgeName\":\"00001\",\"Created\":1,\"Modified\":1},"
    /* counts ten frames with the second byte at 1, and says how far it is */
    "{\"ID\":7102,\"Title\":\"Ten Frames\",\"Description\":\"Hold the second byte\",\"Flags\":3,\"Points\":10,"
    "\"MemAddr\":\"M:0xH0021=1.10.\",\"Author\":\"a\",\"BadgeName\":\"00002\",\"Created\":1,\"Modified\":1},"
    /* a challenge: under way while the top byte is 0, earned when the third byte is 1 */
    "{\"ID\":7103,\"Title\":\"The Challenge\",\"Description\":\"Third byte\",\"Flags\":3,\"Points\":25,"
    "\"MemAddr\":\"0xH0023=0_T:0xH0022=1\",\"Author\":\"a\",\"BadgeName\":\"00003\",\"Created\":1,\"Modified\":1},"
    /* the server's own notice, as it sends one to a client it does not know: not counted, not sent */
    "{\"ID\":101000001,\"Title\":\"Warning: Made Up\",\"Description\":\"A notice from the server\",\"Flags\":3,"
    "\"Points\":0,\"MemAddr\":\"1=1.4.\",\"Author\":\"a\",\"BadgeName\":\"00000\",\"Created\":1,\"Modified\":1}"
    "],\"Leaderboards\":[]}]}";

static void setByte(int index, unsigned value)
{
    gTestMapped = (gTestMapped & ~(0xffu << (8 * index))) | ((value & 0xffu) << (8 * index));
}

static unsigned nowMs(void)
{
    return (unsigned) (gTestMicros / 1000ull);
}

/* Shows the waiting pop-ups one after another until one of kind is up, and
 * returns 1 with it in view; 0 when the queue runs out first. */
static int showUntil(int kind, PortRaToastView *view)
{
    int i;

    for (i = 0; i < 2 * PORT_RA_TOAST_QUEUE; i++) {
        portRaPlayView(nowMs(), view);
        if (!view->popup) {
            return 0;
        }
        if (view->kind == kind) {
            return 1;
        }
        gTestMicros += (unsigned long long) portRaToastMillis(view->kind) * 1000ull;
    }
    return 0;
}

static void drainPopups(void)
{
    PortRaToastView view;

    showUntil(-1, &view);
}

static int fileExists(const char *path)
{
    FILE *f = fopen(path, "rb");

    if (f != NULL) {
        fclose(f);
    }
    return f != NULL;
}

void casePlay(void)
{
    PortRaToastView view;
    char point[1300], other[1300], side[1310];

    gTestSetJson = sPlaySetJson;
    gTestMapped = 7; /* the low byte is not 5 and the others are 0 */
    testSaveLogin();
    portRaRomLoaded(gTestRom, sizeof(gTestRom));
    testFrames(10);

    /* the login summary, and rich presence from the set's own script */
    CHECK(strstr(gTestLog, "game \"Play Game\" (id 4242): 3 achievements, 0 unlocked, 0 unsupported") != NULL);
    CHECK(strstr(gTestLog, "ge: ra: rich presence: the set has a script") != NULL);
    CHECK(showUntil(PORT_RA_TOAST_LOGIN, &view));
    CHECK(strcmp(view.title, "Play Game") == 0 && strcmp(view.text, "tester: 0 of 3 earned") == 0);
    CHECK(strcmp(view.label, "RETROACHIEVEMENTS") == 0);
    /* the server's notice is shown as one: no unlock, no sound, nothing sent */
    CHECK(strstr(gTestLog, "ge: ra: server warning: Warning: Made Up\n") != NULL);
    CHECK(strstr(gTestLog, "ra: unlocked:") == NULL && gTestSounds == 0);
    CHECK(showUntil(PORT_RA_TOAST_ERROR, &view) && strcmp(view.title, "Warning: Made Up") == 0);
    CHECK(strcmp(view.text, "A notice from the server") == 0 && testFindRequest("awardachievement") == NULL);
    gTestLog[0] = '\0';
    portRaConsole("status", NULL);
    CHECK(strstr(gTestLog, "ra: achievements are active\n") != NULL);
    CHECK(strstr(gTestLog, "ra: presence: Low is 7\n") != NULL);
    CHECK(strstr(gTestLog, "ra: the set's logic: ") != NULL && strstr(gTestLog, " frames, mean ") != NULL);
    drainPopups();

    /* a challenge under way has its line until it ends */
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && strcmp(view.challenge[0], "The Challenge") == 0);
    setByte(3, 1);
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 0);
    setByte(3, 0);
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1);

    /* ---- the pause: a cheat-like setting is turned on ---- */
    gTestLog[0] = '\0';
    gTestFair.enemy_xray = 1;
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: achievements paused: Enemy X-Ray\n") != NULL);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 0); /* nothing is shown as under way while nothing runs */
    CHECK(showUntil(PORT_RA_TOAST_PAUSED, &view));
    CHECK(strcmp(view.label, "ACHIEVEMENTS PAUSED") == 0 && strcmp(view.title, "Enemy X-Ray is on") == 0);
    CHECK(strcmp(view.text, "Turn it off to earn achievements.") == 0);
    drainPopups();
    /* what would earn all three happens during the pause, and earns nothing */
    setByte(0, 5);
    setByte(1, 1);
    setByte(2, 1);
    testFrames(30);
    CHECK(strstr(gTestLog, "ra: unlocked:") == NULL && strstr(gTestLog, "met, not sent") == NULL);
    CHECK(testFindRequest("awardachievement") == NULL && gTestSounds == 0 && !portRaToastAny());
    gTestLog[0] = '\0';
    portRaConsole("status", NULL);
    CHECK(strstr(gTestLog, "ra: achievements are paused: Enemy X-Ray\n") != NULL);
    /* the reason named changes with the settings, and is said again as a mission starts */
    gTestFair.allow_noclip = 1;
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: achievements paused: Allow Noclip\n") != NULL);
    CHECK(showUntil(PORT_RA_TOAST_PAUSED, &view) && strcmp(view.title, "Allow Noclip is on") == 0);
    drainPopups();
    gTestFair.allow_noclip = 0;
    testFrames(1);
    drainPopups();
    gTestStage = 33;
    testFrames(1);
    CHECK(showUntil(PORT_RA_TOAST_PAUSED, &view) && strcmp(view.title, "Enemy X-Ray is on") == 0);
    drainPopups();
    gTestStage = -1; /* back in the menus: nothing more is said */
    testFrames(1);
    CHECK(!portRaToastAny());

    /* ---- the pause ends: the set's progress starts afresh ---- */
    gTestLog[0] = '\0';
    gTestFair.enemy_xray = 0;
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: achievements active again") != NULL);
    CHECK(showUntil(PORT_RA_TOAST_RESUMED, &view) && strcmp(view.title, "Achievements are active again") == 0);
    drainPopups();
    /* what was already true as the pause ended earns nothing until it has been false */
    setByte(1, 0);
    testFrames(20);
    CHECK(strstr(gTestLog, "ra: unlocked:") == NULL && testFindRequest("awardachievement") == NULL);
    setByte(0, 7);
    setByte(2, 0);
    testFrames(2);
    setByte(0, 5);
    testFrames(2);
    CHECK(strstr(gTestLog, "ge: ra: unlocked: Low Is Five (5 points)\n") != NULL);
    CHECK(strstr(gTestLog, "ge: ra: pop-up: unlock: Low Is Five\n") != NULL);
    /* the bell rings as the pop-up comes up, not as the achievement is earned */
    CHECK(testCountRequests("awardachievement") == 1 && gTestSounds == 0);
    CHECK(strstr(testFindRequest("awardachievement")->post, "a=7101") != NULL);
    CHECK(strstr(testFindRequest("awardachievement")->post, "h=0") != NULL);
    CHECK(showUntil(PORT_RA_TOAST_UNLOCK, &view));
    CHECK(strcmp(view.label, "ACHIEVEMENT UNLOCKED") == 0 && strcmp(view.title, "Low Is Five") == 0);
    CHECK(strcmp(view.text, "5 points - Set the low byte") == 0 && gTestSounds == 1);
    drainPopups();

    /* ---- a Suspend Point keeps the set's progress ---- */
    snprintf(point, sizeof(point), "%s/slot0.state", portRaReportPath());
    snprintf(other, sizeof(other), "%s/slot1.state", portRaReportPath());
    *strrchr(point, '/') = '\0'; /* beside the report: the folder exists */
    *strrchr(other, '/') = '\0';
    strcat(point, ".slot0");
    strcat(other, ".slot1");
    snprintf(side, sizeof(side), "%s.ra", point);
    setByte(1, 1);
    testFrames(3); /* with the frame the pause ended on, when the byte was still 1: 4 of 10 */
    portRaPlayView(nowMs(), &view);
    CHECK(view.progress && strcmp(view.progress_title, "Ten Frames") == 0 && strcmp(view.progress_text, "4/10") == 0);
    portRaStateSaved(point);
    CHECK(fileExists(side));
    testFrames(3); /* 7 of 10 */
    gTestLog[0] = '\0';
    portRaStateLoaded(point); /* back to 4 */
    CHECK(strstr(gTestLog, "ge: ra: suspend point loaded: the set's progress was restored\n") != NULL);
    testFrames(5); /* 9: it would have been earned at 12 without the load */
    CHECK(strstr(gTestLog, "ra: unlocked:") == NULL);
    portRaPlayView(nowMs(), &view);
    CHECK(view.progress && strcmp(view.progress_text, "9/10") == 0);
    /* a point saved without the set's progress resets it: nothing counted carries into its state */
    portRaStateLoaded(other);
    CHECK(strstr(gTestLog, "ge: ra: suspend point loaded: the set's progress was reset\n") != NULL);
    testFrames(9);
    CHECK(strstr(gTestLog, "ra: unlocked:") == NULL);
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: unlocked: Ten Frames (10 points)\n") != NULL && gTestSounds == 1);
    /* a damaged progress file is not taken */
    {
        FILE *f = fopen(side, "wb");

        CHECK(f != NULL);
        fputs("not rcheevos' progress", f);
        fclose(f);
    }
    gTestLog[0] = '\0';
    portRaStateLoaded(point);
    CHECK(strstr(gTestLog, "the set's progress was reset\n") != NULL);

    drainPopups();
    CHECK(gTestSounds == 2);

    /* the last one, and completion */
    testFrames(1); /* after a reset an achievement sees its conditions false first */
    setByte(2, 1);
    testFrames(2);
    CHECK(strstr(gTestLog, "ge: ra: unlocked: The Challenge (25 points)\n") != NULL && gTestSounds == 2);
    CHECK(testCountRequests("awardachievement") == 3 && testFindRequest("submitlbentry") == NULL);
    CHECK(showUntil(PORT_RA_TOAST_UNLOCK, &view) && strcmp(view.title, "The Challenge") == 0 && gTestSounds == 3);
    testFrames(2); /* the server's answer: none are left */
    CHECK(strstr(gTestLog, "ge: ra: every achievement of the game is earned\n") != NULL);
    CHECK(showUntil(PORT_RA_TOAST_COMPLETE, &view) && strcmp(view.label, "GAME COMPLETED") == 0);
    CHECK(strcmp(view.title, "Play Game") == 0 && gTestSounds == 4);
    CHECK(strstr(gTestLog, TEST_TOKEN) == NULL);

    /* logged out: nothing is shown, and a point saved now carries no progress */
    portRaStateSaved(point);
    CHECK(fileExists(side));
    portRaConsole("logout", NULL);
    CHECK(!portRaToastAny());
    portRaStateSaved(point);
    CHECK(!fileExists(side));
    portRaStateLoaded(point); /* no set: nothing to do */
}

/* A debug switch that changes play is set for the run: the set loads in
 * spectator mode, so no session starts, and nothing is earned or sent
 * whatever the settings say. */
void caseSwitch(void)
{
    PortRaToastView view;

    gTestSetJson = sPlaySetJson;
    gTestMapped = 7;
    testSaveLogin();
    setenv("GE_INVIS", "1", 1);
    portRaRomLoaded(gTestRom, sizeof(gTestRom));
    testFrames(10);
    CHECK(testFindRequest("login2") != NULL && testFindRequest("achievementsets") != NULL);
    CHECK(testFindRequest("startsession") == NULL);
    CHECK(strstr(gTestLog, "ge: ra: achievements paused: GE_INVIS\n") != NULL);
    CHECK(showUntil(PORT_RA_TOAST_PAUSED, &view) && strcmp(view.title, "GE_INVIS is set") == 0);
    CHECK(strcmp(view.text, "Start the game without it to earn achievements.") == 0);
    setByte(0, 5);
    setByte(1, 1);
    setByte(2, 1);
    testFrames(30);
    setByte(0, 7);
    testFrames(2);
    setByte(0, 5);
    testFrames(2);
    CHECK(strstr(gTestLog, "ra: unlocked:") == NULL && strstr(gTestLog, "met, not sent") == NULL);
    CHECK(testFindRequest("awardachievement") == NULL && gTestSounds == 0);
    gTestLog[0] = '\0';
    portRaConsole("status", NULL);
    CHECK(strstr(gTestLog, "ra: achievements are paused: GE_INVIS\n") != NULL);
    CHECK(strstr(gTestLog, TEST_TOKEN) == NULL);
}
