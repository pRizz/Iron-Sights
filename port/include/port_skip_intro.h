/* Skip Intro (FORK-121): the legal screen shown as the game starts goes
 * straight to the file select.
 *
 * `[display] skip_intro` (default 0) is the setting. With it on, that legal
 * screen leaves for the file select when its four seconds are up, so the
 * Nintendo and Rareware logos, the gun barrel and the GoldenEye logo are not
 * played, and a press leaves it sooner. A press counts only once the screen
 * has been drawn: the updater takes a drawn legal screen as the proof that a
 * newly installed build started (port_update.h), and the screen carries the
 * original credits and the build stamp.
 *
 * Only the launch's pass changes. The idle loop from the file select (legal
 * screen, logos, cast, demos) plays every screen as Rare made it, where one
 * press already returns to the file select. */
#ifndef PORT_SKIP_INTRO_H
#define PORT_SKIP_INTRO_H

#include <ultra64.h>

#define PORT_SKIP_INTRO_DEFAULT 0

s32 portSkipIntroOptionGet(const char *key, s32 *value);
s32 portSkipIntroOptionSet(const char *key, s32 value);

/* port_startup.c, each time the legal screen's text is drawn. */
void portSkipIntroLegalDrawn(void);

/* front.c's legal screen, each tick: TRUE when it leaves for the file select
 * now. firstPass is the launch's pass through the intro (front.c's
 * is_first_time_on_main_menu), timedOut the screen's own four seconds, pressed
 * any button of player 1 this tick. */
s32 portSkipIntroLeavesLegal(s32 firstPass, s32 timedOut, s32 pressed);

#endif
