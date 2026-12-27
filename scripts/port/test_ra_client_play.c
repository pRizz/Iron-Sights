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

/* port_ra_game.h's: whether the mission's play has begun. A case sets it to
 * 0 for a mission's load and opening shot. */
int gTestPlaying = 1;

int portRaGamePlaying(void)
{
    return gTestStage >= 0 && gTestPlaying;
}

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
    CHECK(strstr(gTestLog, "ra: challenge under way: The Challenge\n") != NULL);
    CHECK(!showUntil(PORT_RA_TOAST_CHALLENGE, &view)); /* outside a mission a challenge is not explained */

    /* a challenge under way has its mark until it ends; outside a mission its end is not said either */
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && strcmp(view.challenge[0], "The Challenge") == 0);
    setByte(3, 1);
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 0 && !view.popup);
    setByte(3, 0);
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && !view.popup);
    /* as a mission starts, what is under way is explained: the achievement's own title and description, no sound */
    gTestPlaying = 0; /* the mission loads and plays its opening shot */
    gTestStage = 33;
    testFrames(1);
    CHECK(showUntil(PORT_RA_TOAST_CHALLENGE, &view) && strcmp(view.label, "CHALLENGE STARTED") == 0);
    CHECK(strcmp(view.title, "The Challenge") == 0 && strcmp(view.text, "Third byte") == 0 && gTestSounds == 0);
    /* it reads as lost during the load and the opening shot, as the real set's timed challenge does on Runway, and
     * is under way again as play begins: its mark goes and comes back, each is logged, and no notice says it ended */
    gTestLog[0] = '\0';
    setByte(3, 1);
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: challenge lost: The Challenge (not said: the mission's play had not begun)\n") !=
          NULL);
    CHECK(strstr(gTestLog, "ge: ra: challenge lost: The Challenge\n") == NULL);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 0);
    testFrames(30);
    setByte(3, 0);
    gTestPlaying = 1;
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: challenge began: The Challenge\n") != NULL);
    CHECK(!showUntil(PORT_RA_TOAST_CHALLENGE_ENDED, &view)); /* every waiting pop-up has had its turn: none said so */
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && !view.popup);
    /* lost in the mission's play: its mark goes and a notice says so, the loss before play having used up nothing */
    gTestLog[0] = '\0';
    setByte(3, 1);
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: challenge lost: The Challenge\n") != NULL);
    CHECK(showUntil(PORT_RA_TOAST_CHALLENGE_ENDED, &view) && strcmp(view.label, "CHALLENGE ENDED") == 0);
    CHECK(strcmp(view.title, "The Challenge") == 0 && view.challenges == 0 && gTestSounds == 0);
    drainPopups();
    /* it begins again and is lost again in the same mission: neither is said twice */
    setByte(3, 0);
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && !view.popup);
    setByte(3, 1);
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 0 && !view.popup);
    setByte(3, 0);
    testFrames(1);
    /* the mission ends with it under way: no notice */
    gTestStage = -1;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && !view.popup);
    /* the next mission: it has its mark and is not explained again this session, and its loss is said again */
    gTestStage = 34;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && !view.popup);
    /* a Suspend Point taken in an opening shot is loaded: play has not begun again, and a loss there is not said */
    gTestPlaying = 0;
    portRaStateLoaded("no-such-point");
    testFrames(3); /* the set's progress was reset: the challenge is under way afresh */
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && !view.popup);
    gTestLog[0] = '\0';
    setByte(3, 1);
    testFrames(1);
    CHECK(strstr(gTestLog, "challenge lost: The Challenge (not said: the mission's play had not begun)\n") != NULL);
    setByte(3, 0);
    gTestPlaying = 1;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && !view.popup);
    setByte(3, 1);
    testFrames(1);
    CHECK(showUntil(PORT_RA_TOAST_CHALLENGE_ENDED, &view) && strcmp(view.title, "The Challenge") == 0);
    CHECK(strcmp(view.text, "It cannot be earned in this attempt now.") == 0);
    drainPopups();
    setByte(3, 0);
    testFrames(1);
    gTestStage = -1;
    testFrames(1);

    /* `ra sound`: the unlock's sound, or one of the ROM's by its number, to choose one by ear */
    gTestLog[0] = '\0';
    portRaConsole("sound", NULL);
    CHECK(gTestPreview == -1 && strstr(gTestLog, "ra: the unlock's sound\n") != NULL);
    portRaConsole("sound", "229");
    CHECK(gTestPreview == 229 && strstr(gTestLog, "ra: sound 229 ") != NULL);
    portRaConsole("sound", "256");
    portRaConsole("sound", "-3");
    portRaConsole("sound", "12x");
    CHECK(gTestPreview == 229 && strstr(gTestLog, "ra: usage: ra sound [0 to 255]") != NULL && gTestSounds == 0);
    /* `ra music`: one of the ROM's music tracks, over the level's music when it is short enough */
    portRaConsole("music", "54");
    CHECK(gTestMusic == 54 && strstr(gTestLog, "ra: music 54, over what is playing") != NULL);
    portRaConsole("music", "2");
    CHECK(gTestMusic == 2 && strstr(gTestLog, "ra: music 2 is too long to play over a level's music") != NULL);
    portRaConsole("music", "62");
    CHECK(gTestMusic == 62 && strstr(gTestLog, "ra: music 62 cannot be played") != NULL);
    portRaConsole("music", "63");
    portRaConsole("music", "x");
    CHECK(gTestMusic == 62 && strstr(gTestLog, "ra: usage: ra music [1 to 62]") != NULL);
    portRaConsole("music", NULL);
    CHECK(gTestMusic == 0 && strstr(gTestLog, "ra: music preview stopped\n") != NULL);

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
    /* the sound plays as the pop-up comes up, not as the achievement is earned */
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

    /* the last one, and completion; in a mission, a challenge that ends by being earned is not said lost */
    gTestStage = 33;
    testFrames(1); /* after a reset an achievement sees its conditions false first */
    setByte(2, 1);
    testFrames(2);
    CHECK(strstr(gTestLog, "ge: ra: unlocked: The Challenge (25 points)\n") != NULL && gTestSounds == 2);
    CHECK(strstr(gTestLog, "challenge lost") == NULL);
    gTestStage = -1;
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

/* A set with a challenge whose description names a mission and a difficulty
 * and one whose description names neither. Both are under way while the top
 * byte is 0. */
static const char *const sMissionSetJson =
    "{\"Success\":true,\"GameId\":4242,\"Title\":\"Play Game\",\"ConsoleId\":2,"
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"RichPresenceGameId\":4242,\"RichPresencePatch\":\"Display:\\nPlaying\\n\","
    "\"Sets\":[{"
    "\"AchievementSetId\":4243,\"GameId\":4242,\"Title\":null,\"Type\":\"core\","
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"Achievements\":["
    "{\"ID\":7201,\"Title\":\"Quick Depot\",\"Description\":\"Finish Depot on 00 Agent in time\",\"Flags\":3,"
    "\"Points\":5,\"MemAddr\":\"0xH0023=0_T:0xH0022=1\",\"Author\":\"a\",\"BadgeName\":\"00001\","
    "\"Created\":1,\"Modified\":1},"
    "{\"ID\":7202,\"Title\":\"Anywhere\",\"Description\":\"Hurt no one\",\"Flags\":3,\"Points\":5,"
    "\"MemAddr\":\"0xH0023=0_T:0xH0022=2\",\"Author\":\"a\",\"BadgeName\":\"00002\","
    "\"Created\":1,\"Modified\":1}"
    "],\"Leaderboards\":[]}]}";

/* A challenge is shown, explained and said lost only in a mission its
 * description names, at the difficulty it names, and the
 * Achievement Challenges control opens the marks into cards. The made-up
 * missions are Dam (stage 33, level 0) and Depot (stage 30, level 12), as
 * port_ra_game.c would give them; the difficulty is 00 Agent but where a
 * step says otherwise. */
void caseMissions(void)
{
    PortRaToastView view;

    gTestSetJson = sMissionSetJson;
    gTestMapped = 0;
    testSaveLogin();
    portRaRomLoaded(gTestRom, sizeof(gTestRom));
    testFrames(10);
    CHECK(strstr(gTestLog, "ge: ra: challenge began: Anywhere\n") != NULL);
    CHECK(strstr(gTestLog, "ge: ra: challenge began: Quick Depot (not shown: its description names another mission or "
                           "difficulty)\n") != NULL);
    drainPopups();
    /* in the menus only the one that names no mission has a mark */
    portRaPlayView(nowMs(), &view);
    CHECK(view.challenges == 1 && strcmp(view.challenge[0], "Anywhere") == 0);

    /* Dam: the Depot challenge is under way and is neither shown nor explained */
    gTestStage = 33;
    gTestLevel = 0;
    testFrames(1);
    CHECK(showUntil(PORT_RA_TOAST_CHALLENGE, &view) && strcmp(view.title, "Anywhere") == 0);
    gTestMicros += (unsigned long long) portRaToastMillis(PORT_RA_TOAST_CHALLENGE) * 1000ull;
    portRaPlayView(nowMs(), &view);
    CHECK(!view.popup && view.challenges == 1 && strcmp(view.challenge[0], "Anywhere") == 0);
    gTestLog[0] = '\0';
    portRaConsole("status", NULL);
    CHECK(strstr(gTestLog, "ra: challenge under way: Anywhere\n") != NULL);
    CHECK(strstr(gTestLog, "ra: challenge under way: Quick Depot (for another mission or difficulty: not shown here)\n") !=
          NULL);
    /* the control opens the mark into a card with the description, and closes it */
    gTestPressed = 1;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.cards && view.challenges == 1 && strcmp(view.challenge_text[0], "Hurt no one") == 0);
    gTestPressed = 1;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(!view.cards && view.challenges == 1);
    /* both are lost on Dam: only the one shown there is said lost */
    gTestLog[0] = '\0';
    setByte(3, 1);
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: challenge lost: Anywhere\n") != NULL);
    CHECK(strstr(gTestLog, "challenge lost: Quick Depot") == NULL);
    CHECK(showUntil(PORT_RA_TOAST_CHALLENGE_ENDED, &view) && strcmp(view.title, "Anywhere") == 0);
    drainPopups();
    setByte(3, 0);
    testFrames(1);
    drainPopups();

    /* a press in the menus opens nothing, and is not kept for the next mission */
    gTestStage = -1;
    gTestLevel = -1;
    testFrames(1);
    gTestPressed = 1;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(!view.cards);

    /* Depot on Agent: its challenge asks for 00 Agent, so it is neither shown nor explained there */
    gTestStage = 30;
    gTestLevel = 12;
    gTestDifficulty = 0;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(!view.popup && view.challenges == 1 && strcmp(view.challenge[0], "Anywhere") == 0);
    gTestStage = -1;
    gTestLevel = -1;
    testFrames(1);

    /* Depot on 00 Agent: its challenge has its mark and is explained as the mission starts, once */
    gTestStage = 30;
    gTestLevel = 12;
    gTestDifficulty = 2;
    testFrames(1);
    CHECK(showUntil(PORT_RA_TOAST_CHALLENGE, &view) && strcmp(view.title, "Quick Depot") == 0);
    CHECK(strcmp(view.text, "Finish Depot on 00 Agent in time") == 0);
    gTestMicros += (unsigned long long) portRaToastMillis(PORT_RA_TOAST_CHALLENGE) * 1000ull;
    portRaPlayView(nowMs(), &view);
    CHECK(!view.popup && !view.cards && view.challenges == 2);
    gTestPressed = 1;
    testFrames(1);
    portRaPlayView(nowMs(), &view);
    CHECK(view.cards && view.challenges == 2 && strcmp(view.challenge[0], "Quick Depot") == 0);
    CHECK(strcmp(view.challenge_text[0], "Finish Depot on 00 Agent in time") == 0);
    /* lost on Depot: said */
    gTestLog[0] = '\0';
    setByte(3, 1);
    testFrames(1);
    CHECK(strstr(gTestLog, "ge: ra: challenge lost: Quick Depot\n") != NULL);
    portRaPlayView(nowMs(), &view);
    CHECK(!view.cards && view.challenges == 0); /* with no challenge left the cards are gone */
    gTestStage = -1;
    gTestLevel = -1;
    testFrames(1);
    CHECK(strstr(gTestLog, TEST_TOKEN) == NULL);
}
