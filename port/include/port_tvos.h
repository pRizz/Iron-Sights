/* The tvOS app's links to the system (TV-003 Tasks 6 and 7,
 * port/src/port_tvos.m): where the remote's Menu reaches the Home screen, the
 * system's alert, and what the game does while the app is away. Built only into the tvOS video trees. */
#ifndef PORT_TVOS_H
#define PORT_TVOS_H

/* 1: controller presses reach the system, so the remote's Menu shows the
 * Home screen; 0: the game gets them all. Sets
 * SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS only when ALLOW changes. Called
 * each front-end frame with portTvosHomeMenuAllowed's answer. */
void portTvosAllowHomeMenu(int allow);

/* Around one of SDL's message boxes, a UIAlertController on tvOS (TV-003
 * Task 7, decision 3): the remote's presses reach the alert only while
 * SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS is on, so Begin turns it on and End
 * puts back what portTvosAllowHomeMenu last asked for. They nest. */
void portTvosAlertBegin(void);
void portTvosAlertEnd(void);

/* Takes one of SDL's application events (SDL_EVENT_WILL_ENTER_BACKGROUND
 * and the three after it); input_kbm.c's event watch passes them on, from
 * inside UIKit's own call. One that repeats the event before it does
 * nothing. On the way out the store keeps every changed save at once, as
 * the scene delegate did before SDL3 (port_tvos.m). */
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

/* TV-004 Task 2, a harness variable: GE_TVOS_LOG=<name> sends the game's
 * log (stderr) to <name> in the app's Library/Caches, appended, so a run on
 * the Apple TV leaves it where `devicectl device copy from` can fetch it.
 * Called before the root is chosen, so the root's and the store's lines are
 * in it. Unset, nothing changes. */
void portTvosOpenLog(void);

/* FORK-019: the weapon icon progress screen (port_tvos_progress.m), from
 * the in-process icon stage's state (port_icon_progress.h): shown over the
 * game's window while VISIBLE, "Preparing weapon icons COMPLETED/TOTAL"
 * above a bar; removed when not. Any thread; UIKit work runs on the main
 * thread. Logs "ge: tvos: icon progress shown" and "... hidden". */
void portTvosIconProgressShow(int visible, int completed, int total);

#endif
