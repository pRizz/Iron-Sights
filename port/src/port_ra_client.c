/* RetroAchievements: the game's side of rcheevos' rc_client (port_ra.h,
 * FORK-136, scripts/port/retro_achievements_plan.md).
 *
 * RA-001, the skeleton: the client is made when a login is stored or a
 * player logs in, signs in with the token, loads the game by the ROM's hash
 * and logs what the server answers. It reads no game memory yet (RA-002), so
 * every achievement that reads memory is Unsupported and none can unlock.
 *
 * Rules this file keeps:
 * - Casual mode only. Hardcore is turned off as the client is made and
 *   nothing here turns it on.
 * - The password is handed to rcheevos and wiped; it is never stored or
 *   logged. The token is written only to the login file and never logged.
 * - Every rc_client call is on the game thread: requests are sent by
 *   port_http_async and their answers come back through portHttpAsyncPump,
 *   which portRaFrame calls directly.
 * - A run that is not a player's (a harness, benchmark, audit or recorded
 *   input) never makes the client. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "port_buildinfo.h"
#include "port_http_async.h"
#include "port_ra.h"

/* port_console.h's, declared here rather than included: that header brings
 * in the game's, and the ROM-free harness (scripts/port/test_ra_client.sh)
 * compiles this file without them. s32 is int. */
extern void portConLogf(const char *fmt, ...);
extern void portConPrintf(int showmsg, const char *fmt, ...);
typedef void (*PortConSecretFn)(const char *maybe_text, void *user);
extern void portConAskSecret(PortConSecretFn fn, void *user);

#include "rc_client.h"
#include "rc_consoles.h"
#include "rc_hash.h"

#if defined(_WIN32)
#define RA_OS "Windows"
#elif defined(__APPLE__)
#define RA_OS "macOS"
#elif defined(__linux__)
#define RA_OS "Linux"
#else
#define RA_OS "Unknown"
#endif

/* The most 60 Hz fields one tick runs the set's logic for. A tick that
 * covered more (a stall, a stage load) did not show the set those frames
 * either on a console; rcheevos is given a bounded catch-up. */
#define RA_MAX_FIELDS 12

static rc_client_t *sClient;
static char sUserAgent[PORT_RA_USER_AGENT_MAX];
static char sRomHash[33];   /* the ROM's RetroAchievements hash; "" until a ROM is hashed */
static int sStarted;        /* the first frame's start has run */
static int sPlayers;        /* this run is a player's (portRaRunIsPlayers) */
static int sLoggedIn;
static int sGameLoaded;
static char sPendingUser[PORT_RA_USERNAME_MAX]; /* `ra login`: the name the password is for */

/* ---- small helpers -------------------------------------------------------- */

static const char *raGetenv(const char *name)
{
    return getenv(name);
}

/* The game's <string.h> gives strlen an unsigned char argument. */
static size_t raLen(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

static int raEqI(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; a++, b++) {
        const char ca = (*a >= 'A' && *a <= 'Z') ? (char) (*a + 32) : *a;
        const char cb = (*b >= 'A' && *b <= 'Z') ? (char) (*b + 32) : *b;

        if (ca != cb) {
            return 0;
        }
    }
    return *a == *b;
}

#ifdef GE_RA_TEST
/* A test build's stand-in server (scripts/port/ra_stub_server.py): only an
 * address on this machine is taken. No release is configured with
 * GE_RA_TEST. */
static const char *raTestHost(void)
{
    static const char local[] = "http://127.0.0.1:";
    const char *host = getenv("GE_RA_TEST_HOST");

    if (host == NULL || memcmp(host, local, sizeof(local) - 1) != 0) {
        return NULL;
    }
    return host;
}

/* A test types the stand-in server's made-up password through the console's
 * own keys (GE_CONSOLE=1, GE_CONCMD="ra login <name>"), so the secret line
 * itself is under test: what it draws, logs and keeps. The variable's name
 * does not start with GE_, since the game logs each of those at startup
 * (sysstubs.c) and the test looks for the password in the log. */
static void raTestTypePassword(const char *pending_user)
{
    extern void portConTextChar(int ch);
    extern void portConKey(int key);
    const char *text = getenv("MIDAS_RA_TEST_PASSWORD");

    if (text == NULL || pending_user[0] == '\0' || raTestHost() == NULL) {
        return;
    }
    for (; *text != '\0'; text++) {
        portConTextChar(*text);
    }
    portConKey(1); /* PORTCON_KEY_ENTER */
}
#endif

/* ---- what the set read and got no answer to ------------------------------- */

/* RA-002's study: each address the loaded set read that this build could not
 * answer, with the sizes asked for. rcheevos reads every address once as it
 * loads a set and never again once a read fails, so this costs play nothing.
 * `ra report` writes the list to a file on the player's machine; it names
 * what RetroAchievements' set reads, so it is never logged or sent. */
#define RA_MAX_UNANSWERED 4096

typedef struct RaUnanswered {
    uint32_t address; /* RetroAchievements' address: the console's RAM from 0 */
    uint8_t sizes;    /* bit n-1 set: a read of n bytes (1 to 8) */
} RaUnanswered;

static RaUnanswered sUnanswered[RA_MAX_UNANSWERED];
static int sUnansweredCount;
static int sUnansweredLost; /* reads the table had no room for */

static void raNoteUnanswered(uint32_t address, uint32_t num_bytes)
{
    const uint8_t bit = (uint8_t) (1u << ((num_bytes >= 1 && num_bytes <= 8 ? num_bytes : 8) - 1));
    int low = 0, high = sUnansweredCount;

    while (low < high) { /* the first entry not below address */
        const int mid = (low + high) / 2;

        if (sUnanswered[mid].address < address) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    if (low < sUnansweredCount && sUnanswered[low].address == address) {
        sUnanswered[low].sizes |= bit;
        return;
    }
    if (sUnansweredCount == RA_MAX_UNANSWERED) {
        sUnansweredLost++;
        return;
    }
    memmove(&sUnanswered[low + 1], &sUnanswered[low], (size_t) (sUnansweredCount - low) * sizeof(sUnanswered[0]));
    sUnanswered[low].address = address;
    sUnanswered[low].sizes = bit;
    sUnansweredCount++;
}

/* ---- rc_client's callbacks ------------------------------------------------ */

/* RA-001 reads no game memory: a read that returns 0 bytes marks the address
 * invalid, so rcheevos disables each achievement that uses it rather than
 * evaluate it on made-up values. RA-002 answers reads from the memory map. */
static uint32_t RC_CCONV raReadMemory(uint32_t address, uint8_t *buffer, uint32_t num_bytes, rc_client_t *client)
{
    (void) buffer;
    (void) client;
    raNoteUnanswered(address, num_bytes);
    return 0;
}

typedef struct RaCall {
    rc_client_server_callback_t callback;
    void *data;
} RaCall;

/* A request's answer, from portHttpAsyncPump on the game thread. */
static void raHttpDone(const PortHttpAnswer *answer, void *user)
{
    RaCall *call = (RaCall *) user;
    rc_api_server_response_t response;

    memset(&response, 0, sizeof(response));
    if (answer->answered) {
        response.body = answer->body;
        response.body_length = answer->body_size;
        response.http_status_code = answer->status;
    } else {
        /* no server answered: rcheevos retries what is worth retrying */
        response.body = answer->reason;
        response.body_length = raLen(answer->reason);
        response.http_status_code = RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR;
    }
    call->callback(&response, call->data);
    free(call);
}

/* rc_client asks for a request. Only starts it: the answer comes from the
 * pump, never from inside this call. The URL and form data can hold the
 * token, so neither is logged. */
static void RC_CCONV raServerCall(const rc_api_request_t *request, rc_client_server_callback_t callback,
                                  void *callback_data, rc_client_t *client)
{
    RaCall *call = (RaCall *) malloc(sizeof(*call));

    (void) client;
    if (call == NULL) {
        rc_api_server_response_t response;

        memset(&response, 0, sizeof(response));
        response.body = "";
        response.http_status_code = RC_API_SERVER_RESPONSE_CLIENT_ERROR;
        callback(&response, callback_data);
        return;
    }
    call->callback = callback;
    call->data = callback_data;
    portHttpAsyncStart(request->url, request->post_data, request->content_type, sUserAgent, raHttpDone, call);
}

/* rcheevos' own log lines. At its INFO level they name the user and the
 * game, never the password or the token. */
static void RC_CCONV raLogMessage(const char *message, const rc_client_t *client)
{
    (void) client;
    portConLogf("ge: ra: %s\n", message);
}

static void RC_CCONV raEvent(const rc_client_event_t *event, rc_client_t *client)
{
    (void) client;
    switch (event->type) {
    case RC_CLIENT_EVENT_ACHIEVEMENT_TRIGGERED:
        portConLogf("ge: ra: unlocked: %s (%u points)\n", event->achievement->title, event->achievement->points);
        break;
    case RC_CLIENT_EVENT_GAME_COMPLETED:
        portConLogf("ge: ra: every achievement of the game is earned\n");
        break;
    case RC_CLIENT_EVENT_SERVER_ERROR:
        portConLogf("ge: ra: server error (%s): %s\n", event->server_error->api, event->server_error->error_message);
        break;
    case RC_CLIENT_EVENT_DISCONNECTED:
        portConLogf("ge: ra: an unlock could not be sent; it will be sent again\n");
        break;
    case RC_CLIENT_EVENT_RECONNECTED:
        portConLogf("ge: ra: every waiting unlock has been sent\n");
        break;
    case RC_CLIENT_EVENT_RESET:
        /* only enabling hardcore raises this, and nothing here does */
        portConLogf("ge: ra: a reset was asked for and ignored (hardcore is never on)\n");
        rc_client_set_hardcore_enabled(sClient, 0);
        break;
    default:
        break; /* indicators, trackers and leaderboards: RA-003 */
    }
}

/* ---- the client's life ---------------------------------------------------- */

static int raEnsureClient(void)
{
    char clause[64];

    if (sClient != NULL) {
        return 1;
    }
    if (!sPlayers) {
        return 0;
    }
    if (!portHttpAsyncAvailable()) {
        portConLogf("ge: ra: no HTTPS transport on this machine (libcurl was not found)\n");
        return 0;
    }
    sClient = rc_client_create(raReadMemory, raServerCall);
    if (sClient == NULL) {
        portConLogf("ge: ra: the client could not be made\n");
        return 0;
    }
    /* Casual mode only (RetroAchievements' terms for a port): rc_client
     * starts in hardcore, so this comes before anything else. */
    rc_client_set_hardcore_enabled(sClient, 0);
    rc_client_enable_logging(sClient, RC_CLIENT_LOG_LEVEL_INFO, raLogMessage);
    rc_client_set_event_handler(sClient, raEvent);

    clause[0] = '\0';
    rc_client_get_user_agent_clause(sClient, clause, sizeof(clause));
    if (!portRaUserAgent(sUserAgent, sizeof(sUserAgent), PORT_BUILD_NUMBER, PORT_BUILD_COMMIT, RA_OS, clause)) {
        portRaUserAgent(sUserAgent, sizeof(sUserAgent), PORT_BUILD_NUMBER, NULL, RA_OS, NULL);
    }
#ifdef GE_RA_TEST
    if (raTestHost() != NULL) {
        rc_client_set_host(sClient, raTestHost());
        portConLogf("ge: ra: TEST BUILD: requests go to %s\n", raTestHost());
    }
#endif
    portConLogf("ge: ra: client ready, casual mode, as \"%s\"\n", sUserAgent);
    return 1;
}

static void RC_CCONV raLoadDone(int result, const char *error_message, rc_client_t *client, void *userdata)
{
    const rc_client_game_t *game;
    rc_client_user_game_summary_t summary;

    (void) userdata;
    if (result != RC_OK) {
        portConLogf("ge: ra: the game was not loaded: %s\n", error_message != NULL ? error_message : rc_error_str(result));
        return;
    }
    sGameLoaded = 1;
    game = rc_client_get_game_info(client);
    memset(&summary, 0, sizeof(summary));
    rc_client_get_user_game_summary(client, &summary);
    portConLogf("ge: ra: game \"%s\" (id %u): %u achievements, %u unlocked, %u unsupported by this build\n",
                game != NULL ? game->title : "?", game != NULL ? game->id : 0u, summary.num_core_achievements,
                summary.num_unlocked_achievements, summary.num_unsupported_achievements);
    if (rc_client_get_hardcore_enabled(client)) {
        rc_client_set_hardcore_enabled(client, 0);
    }
}

static void raLoadGame(void)
{
    if (sRomHash[0] == '\0') {
        portConLogf("ge: ra: no ROM hash, so no game to load\n");
        return;
    }
    sGameLoaded = 0;
    sUnansweredCount = 0;
    sUnansweredLost = 0;
    rc_client_begin_load_game(sClient, sRomHash, raLoadDone, NULL);
}

static void RC_CCONV raLoginDone(int result, const char *error_message, rc_client_t *client, void *userdata)
{
    const rc_client_user_t *user;
    PortRaLogin login;

    (void) userdata;
    if (result != RC_OK) {
        sLoggedIn = 0;
        portConLogf("ge: ra: login failed: %s\n", error_message != NULL ? error_message : rc_error_str(result));
        if (result == RC_INVALID_CREDENTIALS || result == RC_EXPIRED_TOKEN) {
            portConLogf("ge: ra: log in again: open the console and type  ra login <username>\n");
        }
        return;
    }
    user = rc_client_get_user_info(client);
    if (user == NULL) {
        return;
    }
    sLoggedIn = 1;
    memset(&login, 0, sizeof(login));
    snprintf(login.username, sizeof(login.username), "%s", user->username);
    snprintf(login.token, sizeof(login.token), "%s", user->token);
    if (!portRaLoginSave(&login)) {
        portConLogf("ge: ra: the login could not be saved; it lasts until the game closes\n");
    }
    memset(&login, 0, sizeof(login));
    portConLogf("ge: ra: logged in as %s (%u points in casual mode)\n", user->display_name, user->score_softcore);
    raLoadGame();
}

/* The first frame's start: decide whose run this is, and sign in when a
 * login is stored. With none stored nothing is made and nothing is sent. */
static void raStartOnce(void)
{
    PortRaLogin login;

    if (sStarted) {
        return;
    }
    sStarted = 1;
    sPlayers = portRaRunIsPlayers(raGetenv);
#ifdef GE_RA_TEST
    if (raTestHost() != NULL) {
        sPlayers = 1; /* a test drives the game against its own stand-in server */
    }
#endif
    if (!sPlayers || !portRaLoginLoad(&login)) {
        return;
    }
    if (raEnsureClient()) {
        rc_client_begin_login_with_token(sClient, login.username, login.token, raLoginDone, NULL);
    }
    memset(&login, 0, sizeof(login));
}

/* ---- hooks ---------------------------------------------------------------- */

void portRaRomLoaded(const unsigned char *rom, unsigned int size)
{
    const clock_t began = clock();
    int wanted = portRaRunIsPlayers(raGetenv);

    sRomHash[0] = '\0';
#ifdef GE_RA_TEST
    if (raTestHost() != NULL) {
        wanted = 1;
    }
#endif
    /* a harness run never reaches RetroAchievements, so it skips the hash */
    if (rom == NULL || size == 0 || !wanted) {
        return;
    }
    if (!rc_hash_generate_from_buffer(sRomHash, RC_CONSOLE_NINTENDO_64, rom, size)) {
        sRomHash[0] = '\0';
        portConLogf("ge: ra: the ROM could not be hashed\n");
        return;
    }
    portConLogf("ge: ra: ROM hash %s (%ld ms)\n", sRomHash, (long) ((clock() - began) * 1000 / CLOCKS_PER_SEC));
}

void portRaFrame(int fields)
{
    int i;

    raStartOnce();
#ifdef GE_RA_TEST
    raTestTypePassword(sPendingUser);
#endif
    if (sClient == NULL) {
        return;
    }
    portHttpAsyncPump();
    if (fields <= 0) {
        rc_client_idle(sClient);
        return;
    }
    if (fields > RA_MAX_FIELDS) {
        fields = RA_MAX_FIELDS;
    }
    for (i = 0; i < fields; i++) {
        rc_client_do_frame(sClient);
    }
}

/* ---- the console's `ra` command ------------------------------------------- */

/* The password typed in secret for sPendingUser (port_console.h). It is
 * handed to rcheevos, which copies it into the request, and the console
 * wipes its own copy when this returns. */
static void raPasswordTyped(const char *maybe_text, void *user)
{
    (void) user;
    if (maybe_text == NULL || maybe_text[0] == '\0') {
        portConPrintf(0, "ra: login cancelled\n");
    } else if (raEnsureClient()) {
        portConPrintf(0, "ra: logging in as %s...\n", sPendingUser);
        rc_client_begin_login_with_password(sClient, sPendingUser, maybe_text, raLoginDone, NULL);
    }
    memset(sPendingUser, 0, sizeof(sPendingUser));
}

static void raConsoleStatus(void)
{
    const rc_client_user_t *user = sClient != NULL ? rc_client_get_user_info(sClient) : NULL;

    if (!sPlayers) {
        portConPrintf(0, "ra: off in this run (a harness or recorded-input run never reaches RetroAchievements)\n");
        return;
    }
    if (user == NULL || !sLoggedIn) {
        portConPrintf(0, "ra: not logged in%s - type  ra login <username>\n",
                      portHttpAsyncPending() > 0 ? " (a request is out)" : "");
        return;
    }
    portConPrintf(0, "ra: logged in as %s, casual mode (hardcore is not available to ports)\n", user->display_name);
    if (sGameLoaded) {
        const rc_client_game_t *game = rc_client_get_game_info(sClient);
        rc_client_user_game_summary_t summary;

        memset(&summary, 0, sizeof(summary));
        rc_client_get_user_game_summary(sClient, &summary);
        portConPrintf(0, "ra: %s: %u achievements, %u unlocked, %u unsupported by this build\n",
                      game != NULL ? game->title : "?", summary.num_core_achievements,
                      summary.num_unlocked_achievements, summary.num_unsupported_achievements);
    } else {
        portConPrintf(0, "ra: no game loaded%s\n", portHttpAsyncPending() > 0 ? " yet (a request is out)" : "");
    }
}

/* `ra report`: the loaded set's achievements, each with whether this build
 * can evaluate it, and every address read without an answer. */
static void raConsoleReport(void)
{
    const rc_client_game_t *game = sGameLoaded ? rc_client_get_game_info(sClient) : NULL;
    rc_client_achievement_list_t *list;
    rc_client_user_game_summary_t summary;
    const char *path;
    FILE *f;
    uint32_t b, a;
    int i, n;

    if (game == NULL) {
        portConPrintf(0, "ra: no game loaded, so nothing to report\n");
        return;
    }
    path = portRaReportPath();
    f = fopen(path, "wb");
    if (f == NULL) {
        portConPrintf(0, "ra: the report could not be written\n");
        return;
    }
    memset(&summary, 0, sizeof(summary));
    rc_client_get_user_game_summary(sClient, &summary);
    fprintf(f, "# RetroAchievements coverage of this build. Local only: it lists what\n");
    fprintf(f, "# RetroAchievements' set reads, so do not commit, post or share it.\n");
    fprintf(f, "client: %s\n", sUserAgent);
    fprintf(f, "game: %u \"%s\" hash %s\n", game->id, game->title, sRomHash);
    fprintf(f, "achievements: %u, unsupported: %u\n", summary.num_core_achievements, summary.num_unsupported_achievements);
    fprintf(f, "\n[achievements]  id, points, supported or unsupported, title\n");
    list = rc_client_create_achievement_list(sClient, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE,
                                             RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    for (b = 0; list != NULL && b < list->num_buckets; b++) {
        for (a = 0; a < list->buckets[b].num_achievements; a++) {
            const rc_client_achievement_t *item = list->buckets[b].achievements[a];

            fprintf(f, "%u, %u, %s, %s\n", item->id, item->points,
                    item->state == RC_CLIENT_ACHIEVEMENT_STATE_DISABLED ? "unsupported" : "supported", item->title);
        }
    }
    if (list != NULL) {
        rc_client_destroy_achievement_list(list);
    }
    fprintf(f, "\n[unanswered reads]  %d addresses%s\n", sUnansweredCount, sUnansweredLost > 0 ? " (more were not kept)" : "");
    fprintf(f, "# RetroAchievements' address, then for each size read: bytes -> the N64 address read\n");
    for (i = 0; i < sUnansweredCount; i++) {
        fprintf(f, "0x%06x", (unsigned) sUnanswered[i].address);
        for (n = 1; n <= 8; n++) {
            if (sUnanswered[i].sizes & (1u << (n - 1))) {
                fprintf(f, "  %d -> 0x%08x", n, portRaN64Address(sUnanswered[i].address, (unsigned) n));
            }
        }
        fprintf(f, "\n");
    }
#ifdef GE_RA_STUDY
    {   /* a study build adds every reference, its size and chain, and each achievement's (port_ra_study.c) */
        extern void portRaStudyWrite(FILE *file, rc_client_t *client);
        portRaStudyWrite(f, sClient);
    }
#endif
    if (fclose(f) != 0) {
        portConPrintf(0, "ra: the report could not be written\n");
        return;
    }
    portConPrintf(0, "ra: %u achievements, %u unsupported, %d addresses read without an answer\n",
                  summary.num_core_achievements, summary.num_unsupported_achievements, sUnansweredCount);
    portConPrintf(0, "ra: written to %s (keep it on this machine)\n", path);
}

void portRaConsole(const char *maybe_verb, const char *maybe_arg)
{
    raStartOnce();
    if (maybe_verb == NULL || raEqI(maybe_verb, "status")) {
        raConsoleStatus();
        return;
    }
    if (raEqI(maybe_verb, "login")) {
        if (!sPlayers) {
            raConsoleStatus();
            return;
        }
        if (maybe_arg == NULL || !portRaUsernameValid(maybe_arg)) {
            portConPrintf(0, "ra: usage: ra login <username>\n");
            return;
        }
        if (!raEnsureClient()) {
            portConPrintf(0, "ra: the client could not start (see the log)\n");
            return;
        }
        snprintf(sPendingUser, sizeof(sPendingUser), "%s", maybe_arg);
        portConPrintf(0, "ra: type the RetroAchievements password for %s and press Enter (Esc cancels).\n", sPendingUser);
        portConPrintf(0, "ra: it is sent to RetroAchievements once and never stored; only a login token is kept.\n");
        portConAskSecret(raPasswordTyped, NULL);
        return;
    }
    if (raEqI(maybe_verb, "logout")) {
        if (sClient != NULL) {
            rc_client_logout(sClient);
        }
        sLoggedIn = 0;
        sGameLoaded = 0;
        portRaLoginForget();
        portConPrintf(0, "ra: logged out; the stored login is deleted\n");
        return;
    }
    if (raEqI(maybe_verb, "report")) {
        raConsoleReport();
        return;
    }
    portConPrintf(0, "ra: commands: ra status, ra login <username>, ra logout, ra report\n");
}
