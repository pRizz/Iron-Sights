/* RetroAchievements: what play asks of the game (FORK-136, RA-003).
 * port_ra_game.c gives these; a ROM-free harness stands in for them, so
 * port_ra_play.c compiles without the game's headers. Plain C types only. */
#ifndef PORT_RA_GAME_H
#define PORT_RA_GAME_H

#include "port_ra_fairplay.h"
#include "port_ra_toast.h"

/* The fair-play settings as the game holds them now. */
void portRaGameFairInput(PortRaFairInput *out);
/* The host's clock in microseconds. */
unsigned long long portRaGameMicros(void);
/* The mission being played, or -1 in the menus: a change is a level load. */
int portRaGameStage(void);
/* Plays the sound of a pop-up of this kind (PORT_RA_TOAST_...). */
void portRaGameSound(int toast_kind);

/* port_ra_play.c's, for the game's draw hook: what to draw at now_ms, as
 * portRaToastView gives it, with the sound of a pop-up that comes up on
 * this call. */
void portRaPlayView(unsigned now_ms, PortRaToastView *out);

#endif
