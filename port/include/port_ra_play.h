/* RetroAchievements in play (FORK-136, RA-003; port/src/port_ra_play.c):
 * what port_ra_client.c hands on once a set is loaded. The set's logic each
 * tick and what it costs, the fair-play pause, the pop-ups for rcheevos'
 * events, and a Suspend Point's copy of the set's progress.
 *
 * Compiled as port_ra_client.c is, beside rcheevos and without the game's
 * headers. What it needs of the game is port_ra_game.h's four functions,
 * which port_ra_game.c gives and a harness stands in for. */
#ifndef PORT_RA_PLAY_H
#define PORT_RA_PLAY_H

#include "port_ra_fairplay.h"
#include "port_ra_game.h"
#include "rc_client.h"

/* The server puts its own notices in a set as achievements numbered from
 * here: "Unknown Emulator", until RetroAchievements has this client's
 * User-Agent on its list (RA-005), and "Unsupported Game Version". rcheevos
 * raises them as earned and sends nothing; they are shown as the notices
 * they are, never as an unlock. (rc_client.c's
 * RC_CLIENT_ACHIEVEMENT_WARNING_ID, which its public header does not give.) */
#define PORT_RA_WARNING_ID 101000001u

/* port_ra_client.c's: the client while a game's set is loaded, else NULL. */
rc_client_t *portRaClientWithGame(void);

/* Before a game's set is asked for. A run with a debug switch that changes
 * play, and a study build's report run (no_unlocks), are put in rcheevos'
 * spectator mode first: rcheevos then starts no session and keeps the mode
 * for the game, so nothing such a run does can be sent. */
void portRaPlayBeforeLoad(rc_client_t *client, int no_unlocks);

/* The set has loaded: the login summary's pop-up, and a fresh look at fair
 * play, so that a pause already in force is announced. */
void portRaPlayGameLoaded(rc_client_t *client);

/* Logged out: nothing is shown and nothing is remembered. */
void portRaPlayReset(void);

/* rc_client's event, after port_ra_client.c has logged it: the pop-up, the
 * progress line or the challenge it asks for, and the unlock's sound. */
void portRaPlayEvent(const rc_client_event_t *event, rc_client_t *client);

/* One tick with a set loaded: looks at fair play, then runs the set's logic
 * once for each of the tick's fields (at most 12), or only idles the client
 * when fields is 0 or achievements are paused. study is a study build's
 * report run: it is never paused, since it can send nothing. */
void portRaPlayFrames(rc_client_t *client, int fields, int study);

/* Why achievements are paused for fair play, as `ra status` says it, or
 * NULL while they are active. */
const char *portRaPlayPaused(void);

/* `ra status`: whether achievements are active or paused and why, what the
 * set's logic has cost, and the rich presence line. */
void portRaPlayStatus(rc_client_t *client);

/* The console's `ra sound [number]`: plays the unlock's sound, or the ROM's
 * sound of that number, so one can be chosen by ear. It needs no login. */
void portRaPlaySoundCommand(const char *maybe_arg);

/* The console's `ra music [number]`: plays one of the ROM's music tracks, to
 * choose a cue by ear; no number, or 0, stops it. It needs no login. */
void portRaPlayMusicCommand(const char *maybe_arg);

/* "N frames, mean M us, most K us in a tick's frame": what rc_client_do_frame
 * has cost since the set loaded. Returns 0, and "", before any frame. */
int portRaPlayCost(char *out, size_t size);

#endif
