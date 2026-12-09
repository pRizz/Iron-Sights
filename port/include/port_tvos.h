/* The tvOS app's links to the system (TV-003 Task 6, port/src/port_tvos.m):
 * where the remote's Menu reaches the Home screen, and what the game does
 * while the app is away. Built only into the tvOS video trees. */
#ifndef PORT_TVOS_H
#define PORT_TVOS_H

/* 1: controller presses reach the system, so the remote's Menu shows the
 * Home screen; 0: the game gets them all. Sets
 * SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS only when ALLOW changes. Called
 * each front-end frame with portTvosHomeMenuAllowed's answer. */
void portTvosAllowHomeMenu(int allow);

/* Takes one of SDL's application events (SDL_APP_WILLENTERBACKGROUND and
 * the three after it); input_pc.c's event watch passes them on. */
void portTvosAppEvent(unsigned type);

/* At each scheduler pump: while the app is in the background, pauses the
 * sound, lets the render thread finish its frame, then pumps SDL's events
 * until the app comes back, and resumes the sound. tvOS ends an app that
 * draws in the background, and one that takes more than about 5 s inside
 * its own background notification, so the wait is here and not there.
 * Logs "ge: tvos: background" and "ge: tvos: foreground". */
void portTvosWaitInBackground(void);

/* For player 1's controller at each poll (input_pc.c), PLAY_LIVE when play
 * owns the controls: 1 while Start is held because the app began to leave
 * the foreground, so the watch, or the pause menu in multiplayer, is open on
 * the return; a leave that finds play not live is dropped
 * (port_tvos_life.h). */
int portTvosStartHeld(int play_live);

/* At each game tick: one tick of that Start press is over. */
void portTvosLifeTickConsume(void);

#endif
