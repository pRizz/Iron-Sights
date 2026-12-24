/* RetroAchievements client harness (FORK-136, RA-001): port_ra_core.c's rules,
 * and port_ra_client.c with rcheevos against a stand-in server in this
 * process. No ROM and no network: the "server" below answers the requests
 * rc_client makes, with a made-up set that is nothing like a real one.
 *
 *   test_ra_client core              the pure rules
 *   test_ra_client password DIR      log in by password in an empty DIR
 *   test_ra_client token DIR         start again in that DIR: log in by token
 *   test_ra_client harness DIR       a harness run reaches nothing
 *   test_ra_client down DIR          a stored login and no connection
 *   test_ra_client study DIR         a study build's report run
 *   test_ra_client play DIR          RA-003: the pause, the pop-ups, a Suspend Point (test_ra_client_play.c)
 *   test_ra_client switch DIR        RA-003: a run with a debug switch that changes play
 *   test_ra_client menu DIR          RA-004: the menus' pages, a login from them, the badges (test_ra_client_menu.c)
 */
#include <stdarg.h>

#include "port_ra_memory.h"
#include "test_ra_client.h"

/* ---- what the client calls in the game ------------------------------------ */

char gTestLog[32768];
#define sLog gTestLog

/* This harness's memory map (the game's is port_ra_memmap_us.c): one word,
 * at the console's 0x80000020. */
uint32_t gTestMapped = 7;
static const PortRaField sMappedField[] = {
    { .offset = 0, .count = 1, .step = 0, .width = 4, .kind = PORT_RA_VALUE, .host = &gTestMapped },
};
static const PortRaRegion sMappedRegion[] = {
    { .name = "harness", .n64 = 0x80000020u, .size = 4, .fields = sMappedField, .num_fields = 1 },
};
static const PortRaMap sMappedMap = { sMappedRegion, 1 };

const PortRaMap *portRaMemmap(void)
{
    return &sMappedMap;
}
static const char *sRoot = "";

static void logAppend(const char *fmt, va_list args)
{
    const size_t used = strlen(sLog);

    vsnprintf(sLog + used, sizeof(sLog) - used, fmt, args);
}

void portConLogf(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    logAppend(fmt, args);
    va_end(args);
}

void portConPrintf(int showmsg, const char *fmt, ...)
{
    va_list args;

    (void) showmsg;
    va_start(args, fmt);
    logAppend(fmt, args);
    va_end(args);
}

typedef void (*PortConSecretFn)(const char *maybe_text, void *user);
static PortConSecretFn sSecretFn;
static void *sSecretUser;

void portConAskSecret(PortConSecretFn fn, void *user)
{
    sSecretFn = fn;
    sSecretUser = user;
}

const char *portRootPath(const char *name)
{
    static char path[1200];

    snprintf(path, sizeof(path), "%s/%s", sRoot, name);
    return path;
}

/* The game's side of play (port_ra_game.h), as a test sets it. */
PortRaFairInput gTestFair;
int gTestStage = -1;
int gTestLevel = -1;
int gTestDifficulty = 2;
int gTestPressed;
int gTestSounds;
int gTestPreview = -2;
int gTestMusic = -2;
unsigned long long gTestMicros = 1000000ull;

void portRaGameFairInput(PortRaFairInput *out)
{
    *out = gTestFair;
}

unsigned long long portRaGameMicros(void)
{
    return gTestMicros;
}

int portRaGameStage(void)
{
    return gTestStage;
}

int portRaGameLevel(void)
{
    return gTestLevel;
}

int portRaGameDifficulty(void)
{
    return gTestDifficulty;
}

int portRaGameChallengesPressed(void)
{
    const int pressed = gTestPressed;

    gTestPressed = 0;
    return pressed;
}

void portRaGameSound(int toast_kind)
{
    (void) toast_kind;
    gTestSounds++;
}

int portRaGameSoundCount(void)
{
    return 256;
}

int portRaGameSoundPreview(int number)
{
    gTestPreview = number;
    return number < 256;
}

int portRaGameMusicCount(void)
{
    return 63;
}

/* as the game: tracks under 30 are too long for the small player, and 62 has no data */
int portRaGameMusicPreview(int number)
{
    gTestMusic = number;
    return number <= 0 || number == 62 ? PORT_RA_MUSIC_NONE : number < 30 ? PORT_RA_MUSIC_INSTEAD : PORT_RA_MUSIC_OVER;
}

/* ---- the stand-in server (port_http_async.h's functions) ------------------- */

Request gTestRequests[MAX_REQUESTS];
int gTestRequestCount;
#define sRequests gTestRequests
#define sRequestCount gTestRequestCount
static int sServerDown; /* answer nothing: no connection */

static const char *const sSetJson =
    "{\"Success\":true,\"GameId\":4242,\"Title\":\"Harness Game\",\"ConsoleId\":2,"
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"RichPresenceGameId\":4242,\"RichPresencePatch\":\"\",\"Sets\":[{"
    "\"AchievementSetId\":4243,\"GameId\":4242,\"Title\":null,\"Type\":\"core\","
    "\"ImageIconUrl\":\"http://127.0.0.1/Images/000001.png\","
    "\"Achievements\":["
    /* reads memory: unsupported until the memory map exists (RA-002) */
    "{\"ID\":7001,\"Title\":\"Reads Memory\",\"Description\":\"d\",\"Flags\":3,\"Points\":5,"
    "\"MemAddr\":\"0xH0001=3\",\"Author\":\"a\",\"BadgeName\":\"00001\",\"Created\":1,\"Modified\":1},"
    /* reads nothing: true on the third frame */
    "{\"ID\":7002,\"Title\":\"Third Frame\",\"Description\":\"d\",\"Flags\":3,\"Points\":2,"
    "\"MemAddr\":\"1=1.3.\",\"Author\":\"a\",\"BadgeName\":\"00002\",\"Created\":1,\"Modified\":1},"
    /* reads through a pointer: a 32-bit value at 0x10, then a byte 4 past where it points */
    "{\"ID\":7003,\"Title\":\"Through A Pointer\",\"Description\":\"d\",\"Flags\":3,\"Points\":1,"
    "\"MemAddr\":\"I:0xX0010_0xH0004=1\",\"Author\":\"a\",\"BadgeName\":\"00003\",\"Created\":1,\"Modified\":1},"
    /* reads a byte this harness's memory map has (sMapped's low byte), so it is supported */
    "{\"ID\":7004,\"Title\":\"In The Map\",\"Description\":\"d\",\"Flags\":3,\"Points\":1,"
    "\"MemAddr\":\"0xH0020=9\",\"Author\":\"a\",\"BadgeName\":\"00004\",\"Created\":1,\"Modified\":1}"
    "],\"Leaderboards\":[]}]}";
const char *gTestSetJson;

int portHttpAsyncAvailable(void)
{
    return 1;
}

int portHttpAsyncPending(void)
{
    int i, n = 0;

    for (i = 0; i < sRequestCount; i++) {
        n += !sRequests[i].handed;
    }
    return n;
}

void portHttpAsyncStart(const char *url, const char *maybe_post, const char *maybe_content_type, const char *user_agent,
                        PortHttpDone done, void *user)
{
    Request *request;
    const char *r;

    (void) maybe_content_type;
    CHECK(sRequestCount < MAX_REQUESTS);
    CHECK(url != NULL && user_agent != NULL);
    request = &sRequests[sRequestCount++];
    memset(request, 0, sizeof(*request));
    snprintf(request->agent, sizeof(request->agent), "%s", user_agent);
    snprintf(request->post, sizeof(request->post), "%s", maybe_post != NULL ? maybe_post : url);
    r = strstr(request->post, "r=");
    if (r != NULL) {
        size_t n = strcspn(r + 2, "&");

        if (n >= sizeof(request->api)) {
            n = sizeof(request->api) - 1;
        }
        memcpy(request->api, r + 2, n);
    }
    request->done = done;
    request->user = user;
}

void portHttpAsyncPump(void)
{
    int i;

    /* a function may start another request: sRequestCount can grow here */
    for (i = 0; i < sRequestCount; i++) {
        Request *request = &sRequests[i];
        PortHttpAnswer answer;
        const char *body = "{\"Success\":true}";

        if (request->handed) {
            continue;
        }
        request->handed = 1;
        memset(&answer, 0, sizeof(answer));
        if (sServerDown) {
            answer.body = "";
            answer.reason = "No connection";
            request->done(&answer, request->user);
            continue;
        }
        if (testBadgeAnswer(request, &answer)) {
            request->done(&answer, request->user);
            continue;
        }
        if (strcmp(request->api, "login2") == 0) {
            const int byPassword = strstr(request->post, "p=" TEST_PASSWORD) != NULL;
            const int byToken = strstr(request->post, "t=" TEST_TOKEN) != NULL;

            if (strstr(request->post, "u=tester") != NULL && (byPassword || byToken)) {
                body = "{\"Success\":true,\"User\":\"tester\",\"Token\":\"" TEST_TOKEN "\",\"Score\":100,"
                       "\"SoftcoreScore\":25,\"Messages\":0}";
            } else {
                body = "{\"Success\":false,\"Status\":401,\"Code\":\"invalid_credentials\","
                       "\"Error\":\"Invalid User/Password combination. Please try again\"}";
            }
        } else if (strcmp(request->api, "achievementsets") == 0) {
            body = gTestSetJson != NULL ? gTestSetJson : sSetJson;
        } else if (strcmp(request->api, "awardachievement") == 0) {
            static char award[160];
            const char *a = strstr(request->post, "a=");

            /* the play case's last achievement (7103) leaves none */
            snprintf(award, sizeof(award), "{\"Success\":true,\"Score\":100,\"SoftcoreScore\":27,"
                     "\"AchievementID\":%d,\"AchievementsRemaining\":%d}", a != NULL ? atoi(a + 2) : 0,
                     a != NULL && atoi(a + 2) == 7103 ? 0 : 1);
            body = award;
        }
        answer.answered = 1;
        answer.status = 200;
        answer.body = body;
        answer.body_size = strlen(body);
        answer.reason = "";
        request->done(&answer, request->user);
    }
}

const Request *testFindRequest(const char *api)
{
    int i;

    for (i = 0; i < sRequestCount; i++) {
        if (strcmp(sRequests[i].api, api) == 0) {
            return &sRequests[i];
        }
    }
    return NULL;
}

int testCountRequests(const char *api)
{
    int i, n = 0;

    for (i = 0; i < sRequestCount; i++) {
        n += strcmp(sRequests[i].api, api) == 0;
    }
    return n;
}

#define findRequest testFindRequest
#define frames testFrames
#define readFile testReadFile


/* ---- the cases ------------------------------------------------------------- */

void testFrames(int n)
{
    int i;

    for (i = 0; i < n; i++) {
        gTestMicros += 16667ull;
        portRaFrame(1);
    }
}

void testReadFile(const char *name, char *out, size_t size)
{
    FILE *f = fopen(portRootPath(name), "rb");
    size_t n = 0;

    if (f != NULL) {
        n = fread(out, 1, size - 1, f);
        fclose(f);
    }
    out[n] = '\0';
}

/* What every case with a session must hold: casual mode on the wire, one
 * User-Agent in RetroAchievements' form, and no secret in the log. */
static void checkSession(void)
{
    const Request *start = findRequest("startsession");
    const Request *sets = findRequest("achievementsets");
    const Request *award = findRequest("awardachievement");
    int i;

    CHECK(sets != NULL && start != NULL && award != NULL);
    CHECK(strstr(start->post, "h=0") != NULL && strstr(start->post, "h=1") == NULL);
    CHECK(strstr(award->post, "a=7002") != NULL);
    CHECK(strstr(award->post, "h=0") != NULL && strstr(award->post, "h=1") == NULL);
    CHECK(findRequest("submitlbentry") == NULL);
    for (i = 0; i < sRequestCount; i++) {
        CHECK(strcmp(sRequests[i].agent, sRequests[0].agent) == 0);
    }
    CHECK(strncmp(sRequests[0].agent, "IronSights/934-gabc1234 (", 25) == 0);
    CHECK(strstr(sRequests[0].agent, ") rcheevos/") != NULL);
    testTvosAgent(sRequests[0].agent);
    CHECK(strstr(sLog, "ge: ra: ROM hash ") != NULL);
    CHECK(strstr(sLog, "casual mode") != NULL);
    CHECK(strstr(sLog, "game \"Harness Game\" (id 4242): 4 achievements, 0 unlocked, 2 unsupported") != NULL);
    CHECK(strstr(sLog, "ge: ra: unlocked: Third Frame (2 points)") != NULL);
    CHECK(strstr(sLog, "Reads Memory") == NULL); /* never unlocked on memory it cannot read */
    CHECK(strstr(sLog, TEST_PASSWORD) == NULL);
    CHECK(strstr(sLog, TEST_TOKEN) == NULL);
}

unsigned char gTestRom[4096] = {0x80, 0x37, 0x12, 0x40};
#define sRom gTestRom
void testSaveLogin(void)
{
    PortRaLogin login;

    memset(&login, 0, sizeof(login));
    snprintf(login.username, sizeof(login.username), "tester");
    snprintf(login.token, sizeof(login.token), TEST_TOKEN);
    CHECK(portRaLoginSave(&login));
}

static void casePassword(void)
{
    char text[2048];

    portRaRomLoaded(sRom, sizeof(sRom));
    frames(3);
    CHECK(sRequestCount == 0); /* no login stored: nothing is sent */

    portRaConsole("login", "has space");
    CHECK(sSecretFn == NULL && sRequestCount == 0);
    portRaConsole("login", "tester");
    CHECK(sSecretFn != NULL && sRequestCount == 0);
    sSecretFn(NULL, sSecretUser); /* Esc */
    CHECK(sRequestCount == 0 && strstr(sLog, "login cancelled") != NULL);

    portRaConsole("login", "tester");
    sSecretFn("wrong", sSecretUser);
    frames(2);
    CHECK(strstr(sLog, "login failed") != NULL);
    readFile("Data/RetroAchievements/login.ini", text, sizeof(text));
    CHECK(text[0] == '\0'); /* nothing stored for a refused login */

    portRaConsole("login", "tester");
    sSecretFn(TEST_PASSWORD, sSecretUser);
    frames(10);
    checkSession();
    readFile("Data/RetroAchievements/login.ini", text, sizeof(text));
    CHECK(strstr(text, "username=tester\n") != NULL && strstr(text, "token=" TEST_TOKEN "\n") != NULL);
    CHECK(strstr(text, TEST_PASSWORD) == NULL && strstr(text, "password") == NULL);

    sLog[0] = '\0';
    portRaConsole(NULL, NULL);
    CHECK(strstr(sLog, "logged in as tester, casual mode") != NULL);

    /* the study's report: the achievement that could not be evaluated, and the read behind it */
    sLog[0] = '\0';
    portRaConsole("report", NULL);
    CHECK(strstr(sLog, "4 achievements, 2 unsupported, ") != NULL);
    readFile("Data/RetroAchievements/coverage.txt", text, sizeof(text));
    CHECK(strstr(text, "achievements: 4, unsupported: 2\n") != NULL);
    CHECK(strstr(text, "7003, 1, unsupported, Through A Pointer\n") != NULL);
    CHECK(strstr(text, "0x000010  1 -> 0x80000013\n") != NULL);
    /* a study build's part: each reference with its real size, the chain, and who reads what */
    CHECK(strstr(text, " 0x000001 8 0x80000002\n") != NULL);
    CHECK(strstr(text, " 0x000010 32 0x80000010\n") != NULL);
    CHECK(strstr(text, "M0 = D1:32 read-at 0x4 -> 8\n") != NULL);
    CHECK(strstr(text, "7001: D0\n") != NULL && strstr(text, "7002:\n") != NULL);
    CHECK(strstr(text, "7003: D1 M0\n") != NULL);
    /* the byte the map has is answered, so its achievement is supported and its address is not listed */
    CHECK(strstr(text, "7004, 1, supported, In The Map\n") != NULL && strstr(text, "7004: D2\n") != NULL);
    CHECK(strstr(text, " 0x000020 8 0x80000023\n") != NULL && strstr(text, "0x000020  1 -> ") == NULL);
    CHECK(strstr(text, "7001, 5, unsupported, Reads Memory\n") != NULL);
    CHECK(strstr(text, "7002, 2, supported, Third Frame\n") != NULL);
    CHECK(strstr(text, "0x000001  1 -> 0x80000002\n") != NULL);
    CHECK(strstr(text, TEST_TOKEN) == NULL && strstr(sLog, "0x000001") == NULL);
}

static void caseToken(void)
{
    char text[2048];

    portRaRomLoaded(sRom, sizeof(sRom));
    frames(10);
    CHECK(findRequest("login2") != NULL && strstr(findRequest("login2")->post, "p=") == NULL);
    checkSession();

    /* a held simulation only idles; nothing new unlocks */
    portRaFrame(0);

    portRaConsole("logout", NULL);
    readFile("Data/RetroAchievements/login.ini", text, sizeof(text));
    CHECK(text[0] == '\0');
    sLog[0] = '\0';
    portRaConsole("status", NULL);
    CHECK(strstr(sLog, "not logged in") != NULL);
    sLog[0] = '\0';
    portRaConsole("report", NULL);
    CHECK(strstr(sLog, "no game loaded") != NULL);
}

static void caseHarness(void)
{
    testSaveLogin();
    setenv("GE_FRAMES", "600", 1);
    portRaRomLoaded(sRom, sizeof(sRom));
    frames(10);
    portRaConsole("login", "tester");
    CHECK(sRequestCount == 0 && sSecretFn == NULL);
    CHECK(strstr(sLog, "ROM hash") == NULL);
    CHECK(strstr(sLog, "off in this run") != NULL);
}

/* GE_RA_STUDY_REPORT=1 in a hidden, frame-limited run: the one run of that
 * kind that logs in, to write its report. Without the variable the same run
 * reaches nothing (caseHarness). */
static void caseStudy(void)
{
    char text[2048];

    testSaveLogin();
    setenv("GE_FRAMES", "600", 1);
    setenv("GE_WINDOW_HIDDEN", "1", 1);
    setenv("GE_RA_STUDY_REPORT", "1", 1);
    portRaRomLoaded(sRom, sizeof(sRom));
    frames(40);
    CHECK(strstr(sLog, "STUDY RUN") != NULL && strstr(sLog, "study report written") == NULL);
    frames(60);
    CHECK(strstr(sLog, "ge: ra: study report written") != NULL);
    /* it loads the set in spectator mode: no session, and what its logic meets is never sent */
    CHECK(findRequest("achievementsets") != NULL && findRequest("startsession") == NULL);
    CHECK(strstr(sLog, "ge: ra: met, not sent: Third Frame") != NULL && strstr(sLog, "ge: ra: unlocked") == NULL);
    {
        PortRaToastView view;
        int i, met = 0;

        for (i = 0; i < 2 * PORT_RA_TOAST_QUEUE; i++) { /* every pop-up comes up; none of them rings */
            portRaPlayView((unsigned) (gTestMicros / 1000ull), &view);
            met |= view.popup && view.kind == PORT_RA_TOAST_NOT_AWARDED;
            gTestMicros += 10000000ull;
        }
        CHECK(met);
    }
    CHECK(findRequest("awardachievement") == NULL && gTestSounds == 0);
    CHECK(strstr(sLog, "ge: ra: study: the set's logic: ") != NULL && strstr(sLog, " frames, mean ") != NULL);
    readFile("Data/RetroAchievements/coverage.txt", text, sizeof(text));
    CHECK(strstr(text, "achievements: 4, unsupported: 2\n") != NULL && strstr(text, "7003: D1 M0\n") != NULL);
    CHECK(strstr(sLog, TEST_TOKEN) == NULL && strstr(sLog, "0x000010") == NULL);
}

static void caseDown(void)
{
    char text[2048];

    testSaveLogin();
    sServerDown = 1;
    portRaRomLoaded(sRom, sizeof(sRom));
    frames(10);
    CHECK(findRequest("login2") != NULL);
    CHECK(strstr(sLog, "login failed") != NULL);
    CHECK(findRequest("achievementsets") == NULL);
    /* a login that could not be checked is kept for the next start */
    readFile("Data/RetroAchievements/login.ini", text, sizeof(text));
    CHECK(strstr(text, "token=" TEST_TOKEN "\n") != NULL);
    CHECK(strstr(sLog, TEST_TOKEN) == NULL);
}

static const char *envNone(const char *name)
{
    (void) name;
    return NULL;
}

static const char *envBench(const char *name)
{
    return strcmp(name, "GE_BENCH") == 0 ? "1" : NULL;
}

static void caseCore(void)
{
    char agent[PORT_RA_USER_AGENT_MAX], text[512], small[8];
    PortRaLogin login, parsed;

    testRealMsFollowsTheWallClock();
    CHECK(portRaUserAgent(agent, sizeof(agent), 934, "9016d9a6f", "Windows", "rcheevos/12.5"));
    CHECK(strcmp(agent, "IronSights/934-g9016d9a6f (Windows) rcheevos/12.5") == 0);
    CHECK(portRaUserAgent(agent, sizeof(agent), 934, NULL, "Linux", NULL));
    CHECK(strcmp(agent, "IronSights/934 (Linux)") == 0);
    CHECK(!portRaUserAgent(agent, sizeof(agent), 934, "abc", "Win(dows)", NULL) && agent[0] == '\0');
    CHECK(!portRaUserAgent(agent, sizeof(agent), 934, "a/b", "Linux", NULL));
    CHECK(!portRaUserAgent(agent, sizeof(agent), 934, "a b", "Linux", NULL));
    CHECK(!portRaUserAgent(agent, sizeof(agent), -1, NULL, "Linux", NULL));
    CHECK(!portRaUserAgent(small, sizeof(small), 934, NULL, "Linux", NULL) && small[0] == '\0');
    CHECK(!portRaUserAgent(agent, sizeof(agent), 934, NULL, "Linux", "bad\nclause"));

    CHECK(portRaUsernameValid("tester") && portRaUsernameValid("A_b-9"));
    CHECK(!portRaUsernameValid("") && !portRaUsernameValid(NULL) && !portRaUsernameValid("two words"));
    CHECK(!portRaUsernameValid("a=b") && !portRaUsernameValid("a#b") && !portRaUsernameValid("line\n"));
    CHECK(!portRaUsernameValid("0123456789012345678901234567890123456789012345678901234567890123"));
    CHECK(portRaTokenValid(TEST_TOKEN) && !portRaTokenValid("") && !portRaTokenValid("a b"));

    memset(&login, 0, sizeof(login));
    snprintf(login.username, sizeof(login.username), "tester");
    snprintf(login.token, sizeof(login.token), TEST_TOKEN);
    CHECK(portRaLoginFormat(&login, text, sizeof(text)) == strlen(text) && text[0] == '#');
    CHECK(portRaLoginParse(text, &parsed));
    CHECK(strcmp(parsed.username, "tester") == 0 && strcmp(parsed.token, TEST_TOKEN) == 0);
    CHECK(portRaLoginFormat(&login, small, sizeof(small)) == 0 && small[0] == '\0');
    CHECK(portRaLoginParse("token=" TEST_TOKEN "\r\nusername=tester  \r\nother=1\r\n", &parsed));
    CHECK(strcmp(parsed.username, "tester") == 0);
    CHECK(!portRaLoginParse("username=tester\n", &parsed) && parsed.username[0] == '\0');
    CHECK(!portRaLoginParse("username=tester\ntoken=a b\n", &parsed));
    CHECK(!portRaLoginParse("#username=tester\n#token=x\n", &parsed));
    CHECK(!portRaLoginParse(NULL, &parsed) && !portRaLoginParse("", &parsed));
    login.token[0] = '\0';
    CHECK(portRaLoginFormat(&login, text, sizeof(text)) == 0);

    CHECK(portRaN64Address(0x000001, 1) == 0x80000002u && portRaN64Address(0x000003, 1) == 0x80000000u);
    CHECK(portRaN64Address(0x048364, 4) == 0x80048364u && portRaN64Address(0x048364, 2) == 0x80048366u);
    CHECK(portRaN64Address(0x048366, 2) == 0x80048364u && portRaN64Address(0x048365, 3) == 0x80048364u);

    CHECK(portRaRunIsPlayers(envNone));
    CHECK(!portRaRunIsPlayers(envBench));
    CHECK(!portRaRunIsPlayers(NULL));
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "";

    if (strcmp(mode, "core") == 0) {
        caseCore();
    } else if (argc > 2 && strcmp(mode, "password") == 0) {
        sRoot = argv[2];
        casePassword();
    } else if (argc > 2 && strcmp(mode, "token") == 0) {
        sRoot = argv[2];
        caseToken();
    } else if (argc > 2 && strcmp(mode, "harness") == 0) {
        sRoot = argv[2];
        caseHarness();
    } else if (argc > 2 && strcmp(mode, "study") == 0) {
        sRoot = argv[2];
        caseStudy();
    } else if (argc > 2 && strcmp(mode, "down") == 0) {
        sRoot = argv[2];
        caseDown();
    } else if (argc > 2 && strcmp(mode, "play") == 0) {
        sRoot = argv[2];
        casePlay();
    } else if (argc > 2 && strcmp(mode, "switch") == 0) {
        sRoot = argv[2];
        caseSwitch();
    } else if (argc > 2 && strcmp(mode, "missions") == 0) {
        sRoot = argv[2];
        caseMissions();
    } else if (argc > 2 && strcmp(mode, "menu") == 0) {
        sRoot = argv[2];
        caseMenu();
    } else {
        fprintf(stderr, "usage: test_ra_client core | password DIR | token DIR | harness DIR | down DIR | study DIR"
                        " | play DIR | switch DIR | missions DIR | menu DIR\n");
        return 2;
    }
    if (getenv("TEST_RA_DUMP") != NULL) {
        fputs(sLog, stdout); /* what the client logged, for a look by eye */
    }
    printf("test_ra_client %s: ok\n", mode);
    return 0;
}
