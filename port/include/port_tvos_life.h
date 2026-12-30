/* Leaving and coming back on tvOS (TV-003 Task 6,
 * scripts/port/apple_tv_tv_003.md). Plain C with no SDL or UIKit, so
 * scripts/port/test_tvos_life.sh tests it on any host; port_tvos.m feeds it
 * SDL's application events and acts on its answers. */
#ifndef PORT_TVOS_LIFE_H
#define PORT_TVOS_LIFE_H

/* SDL's four application events, as this file names them. */
enum
{
    PORT_TVOS_WILL_BACKGROUND, /* SDL_EVENT_WILL_ENTER_BACKGROUND: resigning active */
    PORT_TVOS_DID_BACKGROUND,  /* SDL_EVENT_DID_ENTER_BACKGROUND */
    PORT_TVOS_WILL_FOREGROUND, /* SDL_EVENT_WILL_ENTER_FOREGROUND */
    PORT_TVOS_DID_FOREGROUND   /* SDL_EVENT_DID_ENTER_FOREGROUND: active again */
};

/* Game ticks the Start press lasts: the game reads each tick's last
 * controller sample, and the first tick after the press may have read it
 * before the press was polled; the second cannot have (port_remote.h). */
#define PORT_TVOS_START_TICKS 2

typedef struct
{
    int background;  /* in the background: the game waits */
    int leave_watch; /* left since play last looked: Start is pressed */
    int start_ticks; /* of the Start press still to run */
    int last_event;  /* the event taken last, plus 1; 0 before the first */
} PortTvosLife;

/* Takes one of the events above; 1 when it was taken, 0 when it repeats the
 * one before it and so did nothing. SDL3 sends each twice, from its scene
 * delegate and from the application's notification (UPS-004, FORK-148): a
 * second Start press could close the watch the first one opened. */
int portTvosLifeEvent(PortTvosLife *life, int event);

/* 1 while the app is in the background, so the game draws nothing and waits
 * for the foreground. Resigning active alone (an overlay over the app) is
 * not the background. */
int portTvosLifeWaiting(const PortTvosLife *life);

/* For player 1's controller at each poll; PLAY_LIVE when play owns the
 * controls (a stage running, the watch and the pause menu closed, Bond alive,
 * the controls not locked). 1 while Start is held because the app began to
 * leave the foreground, so the watch, or in multiplayer the pause menu, is
 * open on the return. A leave that finds play not live is dropped: a press
 * then could skip an intro camera or close a menu. */
int portTvosLifeStartHeld(PortTvosLife *life, int play_live);

/* At each game tick: one tick of the Start press is over. */
void portTvosLifeTick(PortTvosLife *life);

/* 1 when the remote's Menu should reach the Home screen: on the legal,
 * logo and title screens (INTRO_SCREEN), and on the Files screen with
 * nothing of its own for Menu to cancel (FILES_IDLE: no Copy or Erase
 * armed, no erase question, no box). */
int portTvosHomeMenuAllowed(int intro_screen, int files_idle);

#endif
