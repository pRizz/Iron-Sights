/* UPS-000's Mac probe: what probe_mac.c and probe_mac_sitting.c share. */
#ifndef PROBE_MAC_H
#define PROBE_MAC_H

#include <SDL3/SDL.h>
/* The program keeps its own main, as the game does (UPS-000, B2). */
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#define GL_SILENCE_DEPRECATION 1
#include <OpenGL/gl3.h>

#include "probe_mac_window.h"

#define PROBE_TAU 6.283185307179586

extern SDL_Window *gWindow;
extern SDL_AtomicInt gScene; /* 0 the triangle, 1 two halves: white and twice white */

void answer(const char *question, bool yes, const char *format, ...);
void note(const char *format, ...);
void *ns_window(SDL_Window *window);
void read_metrics(void);
void pump(void);
bool make_window(const char *title, bool hidden, bool floatBuffer);
SDL_Thread *start_render_thread(void);
void stop_render_thread(SDL_Thread *thread);
SDL_AudioStream *tone_start(bool audible);

/* probe_mac_sitting.c */
void sitting_event(const SDL_Event *event);
/* CHECK: no window is shown and each step runs to its deadline. ONLYHDR: the
 * brightness step alone. */
int sitting_run(bool check, bool onlyHdr);

#endif
