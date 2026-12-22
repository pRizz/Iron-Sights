/* RetroAchievements: the console's `ra` command (port_ra.h, FORK-136). It
 * was port_ra_client.c's until RA-004, when the menus came to ask the client
 * the same things (port_ra_client.h).
 *
 * `ra login <username>` asks for the password in secret (port_console.h):
 * it is handed to rcheevos and the console wipes its own copy; it is never
 * stored or logged. The Options folder's Achievements page logs in with the
 * on-screen keyboard instead, on every input. */
#include <stdio.h>
#include <string.h>

#include "port_http_async.h"
#include "port_ra.h"
#include "port_ra_badges.h"
#include "port_ra_client.h"
#include "port_ra_play.h"

/* port_console.h's, declared here rather than included: that header brings
 * in the game's, and the ROM-free harness (scripts/port/test_ra_client.sh)
 * compiles this file without them. */
extern void portConPrintf(int showmsg, const char *fmt, ...);
typedef void (*PortConSecretFn)(const char *maybe_text, void *user);
extern void portConAskSecret(PortConSecretFn fn, void *user);

static char sPendingUser[PORT_RA_USERNAME_MAX]; /* `ra login`: the name the password is for */

const char *portRaConsolePendingUser(void)
{
    return sPendingUser;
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

/* The password typed in secret for sPendingUser. */
static void raPasswordTyped(const char *maybe_text, void *user)
{
    (void) user;
    if (maybe_text == NULL || maybe_text[0] == '\0') {
        portConPrintf(0, "ra: login cancelled\n");
    } else if (portRaClientLogin(sPendingUser, maybe_text)) {
        portConPrintf(0, "ra: logging in as %s...\n", sPendingUser);
    } else {
        portConPrintf(0, "ra: the login could not be sent (see the log)\n");
    }
    memset(sPendingUser, 0, sizeof(sPendingUser));
}

static void raConsoleStatus(void)
{
    PortRaClientState state;
    const rc_client_user_t *user;

    portRaClientState(&state);
    user = state.client != NULL ? rc_client_get_user_info(state.client) : NULL;
    if (!state.players) {
        portConPrintf(0, "ra: off in this run (a harness or recorded-input run never reaches RetroAchievements)\n");
        return;
    }
    if (user == NULL || !state.logged_in) {
        portConPrintf(0, "ra: not logged in%s - type  ra login <username>\n",
                      portHttpAsyncPending() > 0 ? " (a request is out)" : "");
        return;
    }
    portConPrintf(0, "ra: logged in as %s, casual mode (hardcore is not available to ports)\n", user->display_name);
    if (state.game_loaded) {
        const rc_client_game_t *game = rc_client_get_game_info(state.client);
        rc_client_user_game_summary_t summary;
        int ready = 0, total = 0;

        memset(&summary, 0, sizeof(summary));
        rc_client_get_user_game_summary(state.client, &summary);
        portConPrintf(0, "ra: %s: %u achievements, %u unlocked, %u unsupported by this build\n",
                      game != NULL ? game->title : "?", summary.num_core_achievements,
                      summary.num_unlocked_achievements, summary.num_unsupported_achievements);
        portRaBadgesCounts(&ready, &total);
        portConPrintf(0, "ra: badges: %d of %d ready\n", ready, total);
        portRaPlayStatus(state.client);
    } else {
        portConPrintf(0, "ra: no game loaded%s\n", portHttpAsyncPending() > 0 ? " yet (a request is out)" : "");
    }
}

void portRaConsole(const char *maybe_verb, const char *maybe_arg)
{
    if (maybe_verb == NULL || raEqI(maybe_verb, "status")) {
        raConsoleStatus();
        return;
    }
    if (raEqI(maybe_verb, "login")) {
        PortRaClientState state;

        portRaClientState(&state);
        if (!state.players) {
            raConsoleStatus();
            return;
        }
        if (maybe_arg == NULL || !portRaUsernameValid(maybe_arg)) {
            portConPrintf(0, "ra: usage: ra login <username>\n");
            return;
        }
        if (!portRaClientReady()) {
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
        portRaClientLogout();
        portConPrintf(0, "ra: logged out; the stored login is deleted\n");
        return;
    }
    if (raEqI(maybe_verb, "report")) {
        portRaClientReport();
        return;
    }
    if (raEqI(maybe_verb, "sound") || raEqI(maybe_verb, "music")) {
        (raEqI(maybe_verb, "sound") ? portRaPlaySoundCommand : portRaPlayMusicCommand)(maybe_arg);
        return;
    }
    portConPrintf(0, "ra: commands: ra status, login <username>, logout, report, sound [number], music [number]\n");
}
