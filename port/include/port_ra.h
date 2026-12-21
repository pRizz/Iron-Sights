#ifndef PORT_RA_H
#define PORT_RA_H

/* RetroAchievements (FORK-136, scripts/port/retro_achievements_plan.md): the
 * game's side of rcheevos' rc_client. Casual mode only: hardcore is turned off
 * when the client is made and is never turned on. Built only with
 * -DGE_RETROACHIEVEMENTS=ON; the hooks below are compiled out otherwise.
 *
 * Nothing reaches the network until a player has logged in, and never in a
 * harness, benchmark, audit or recorded-input run (portRaRunIsPlayers,
 * port_ra_core.h). Every function here is the game thread's. Plain C types
 * only. */

#include "port_ra_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* romdata.c, as soon as the ROM is accepted and before the game converts any
 * of it in place: takes the image's RetroAchievements hash (rcheevos'
 * rc_hash for the Nintendo 64, the MD5 of the image in z64 order). */
void portRaRomLoaded(const unsigned char *rom, unsigned int size);

/* boss.c's main loop, once a tick, after lvlTick: hands finished requests
 * back, starts the client on the first call when a login is stored, and
 * runs the set's logic once for each 60 Hz field the tick covered (fields is
 * g_ClockTimer; 0 while the simulation is held, when the client only idles). */
void portRaFrame(int fields);

/* port_state.c: a Suspend Point was written to state_path, or loaded from
 * it. The loaded set's progress (hit counts, what each achievement has seen)
 * is kept beside the point in "<state_path>.ra" and put back on its load; a
 * point without one resets the progress, so nothing counted before the load
 * carries into the state it restores (port_ra_play.c). */
void portRaStateSaved(const char *state_path);
void portRaStateLoaded(const char *state_path);

/* port_console.c: the console's `ra` command. `ra` or `ra status` says where
 * the client stands (and, with a set loaded, whether achievements are active
 * or paused for fair play), `ra login <username>` asks for the password in
 * secret, `ra logout` forgets the login. */
void portRaConsole(const char *maybe_verb, const char *maybe_arg);

/* The login file, Data/RetroAchievements/login.ini under the game's root
 * (port_ra_login.c): the username and token, never the password, and never
 * in midas.ini, so Reset Settings cannot reach it. */
int portRaLoginLoad(PortRaLogin *out);        /* 1 when a valid login is stored */
int portRaLoginSave(const PortRaLogin *login); /* 1 when written */
void portRaLoginForget(void);                  /* deletes the file */
/* The path of the file `ra report` writes, beside the login file (its folder
 * is made): what the loaded set read and got no answer to. It lists what
 * RetroAchievements' set reads, so it stays on the player's machine. */
const char *portRaReportPath(void);

#ifdef __cplusplus
}
#endif

#endif
