/* RetroAchievements: what port_ra_client.c gives the files beside it
 * (FORK-136): the console's `ra` command (port_ra_console.c), the menus
 * (port_ra_menu.c) and the badges (port_ra_badges.c). They are compiled as
 * it is, beside rcheevos and without the game's headers. Game thread only. */
#ifndef PORT_RA_CLIENT_H
#define PORT_RA_CLIENT_H

#include "rc_client.h"

enum { PORT_RA_BUSY_NO, PORT_RA_BUSY_LOGIN, PORT_RA_BUSY_LOAD };

typedef struct PortRaClientState {
    rc_client_t *client;    /* NULL until a login is stored or a player logs in */
    int players;            /* this run is a player's: it may reach RetroAchievements */
    int transport;          /* this machine can send a request */
    int logged_in;
    int game_loaded;
    int busy;               /* PORT_RA_BUSY_...: the request that is out */
    const char *error;      /* what the last login or load came to; "" for nothing */
    unsigned generation;    /* grows when the account or an achievement's state changes */
    const char *user_agent;
    const char *rom_hash;
} PortRaClientState;

#ifndef _WIN32
/* Milliseconds of real time from a fixed start, which only rise and go on
 * while the game waits or sleeps (CLOCK_MONOTONIC); 0 if the system has no
 * such clock. RA-TV: an Apple TV build gives it to rcheevos, whose own
 * clock for an Apple target that is not a Mac is clock(), the processor's
 * time. The other builds do not call it. */
unsigned long long portRaRealMs(void);
#endif

/* Where the client stands. The first call decides whose run this is and
 * signs in with a stored login, as the first frame does. */
void portRaClientState(PortRaClientState *out);
/* 1 when the client is there to log in with: the run is a player's and the
 * client could be made. */
int portRaClientReady(void);
/* Sends a login. The password is handed to rcheevos, which copies it into
 * the request; nothing here keeps or logs it, and the caller wipes its own
 * copy. A player who is logged in is logged out first. Returns 1 when the
 * request went out and 0 when it could not (no client, or a login is
 * already out). */
int portRaClientLogin(const char *username, const char *password);
/* Logs out and deletes the stored login. */
void portRaClientLogout(void);
/* `ra report`: writes what the loaded set read and got no answer to. */
void portRaClientReport(void);

/* port_ra_badges.c's: a set has loaded, so its badges are made ready. */
void portRaBadgesGameLoaded(rc_client_t *client, const char *user_agent);

/* port_ra_console.c's: the name `ra login` is waiting for a password for,
 * "" for none (a test build types its stand-in password for it). */
const char *portRaConsolePendingUser(void);

#endif
