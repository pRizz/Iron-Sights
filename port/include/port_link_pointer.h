/* The system's hand pointer over a link (FORK-138). Where a press would open
 * the system's web browser, the menus leave their red reticle out and the
 * system's own hand pointer, the one a web browser shows over a link, stands
 * in its place. The menus say each frame whether their cursor is on such a
 * thing; the input layer (input_pc.c), which already hides the system's
 * pointer under the reticle, puts the hand up while it can stand exactly
 * where the reticle would be drawn.
 *
 * Plain C types only. */
#ifndef PORT_LINK_POINTER_H
#define PORT_LINK_POINTER_H

/* How long the menus' last "on a link" stands with no word after it: a menu
 * that stops drawing its cursor (it closed, a keyboard covered it) says
 * nothing more, and the reticle's place must not be left to a hand. */
#define PORT_LINK_POINTER_HOLD_MS 250u

/* 1 when the hand stands in for the reticle. That needs the mouse feature on
 * and the pointer free, since a captured pointer is hidden and held; the
 * window focused with the pointer within it, since only then is the system's
 * pointer where the reticle is; and the menus' word that the cursor is on a
 * link, no older than the hold. Pure. */
int portLinkPointerWanted(int mouse_on, int captured, int focused, int pointer_in_window, int over_link,
                          unsigned now_ms, unsigned over_at_ms);

/* The menus, each frame they are about to draw their reticle: over is 1 when
 * the cursor is on something whose press opens the system's browser. Returns
 * 1 when the hand is up, so the caller leaves the reticle out. Always 0 in
 * the browser build, on an Apple TV and in a build with no window. */
int portInputLinkPointer(int over);

#endif
