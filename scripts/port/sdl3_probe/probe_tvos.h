/* UPS-000's Apple TV probe: what probe_tvos.m and probe_tvos_sitting.m share. */
#ifndef PROBE_TVOS_H
#define PROBE_TVOS_H

#import <UIKit/UIKit.h>
#include <SDL3/SDL.h>

/* probe_tvos.m */
void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
void answer(const char *question, bool yes, const char *format, ...) __attribute__((format(printf, 3, 4)));
/* The UIWindow behind the probe's SDL window, or nil before there is one. */
UIWindow *ui_window(void);
/* Pumps events and draws for MS; draws nothing while the app is away. */
void frames_for(int ms, float red, float green, float blue, unsigned char *maybePixel);
bool tone_start(bool audible);

/* probe_tvos_sitting.m */
extern bool gSitting; /* the owner's sitting is running */
extern bool gHintSet; /* SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS is "1" */
/* Phase 0 asks for Menu with the hint clear, 1 with it set, 2 for anything. */
void sitting_phase(int phase);
/* An input reached the program; MAYBEMENU when it can be the remote's Menu. */
void sitting_input(const char *what, bool maybeMenu);
/* The program is on its way to the background. */
void sitting_background(void);
int sitting_run(bool audible);

#endif
