/* RetroAchievements pop-ups (FORK-136, RA-003): what is on screen now.
 *
 * Three things can show at once, top right, one under the other:
 * - a pop-up: an unlock, the login summary, completion, a server error, or
 *   the fair-play pause beginning or ending. They queue and show one at a
 *   time, each for its kind's time, fading in and out.
 * - the progress line: the one achievement rcheevos is reporting progress
 *   for ("12/20"), shown until rcheevos hides it.
 * - the challenges: the achievements whose challenge is under way, each
 *   until it ends.
 *
 * Pure: no game, no rcheevos, and time is the caller's milliseconds, so the
 * ROM-free harness (scripts/port/test_ra_play.sh) runs it on a made-up
 * clock. port_ra_play.c fills it from rcheevos' events and port_ra_game.c
 * draws what portRaToastView gives. Text is kept as printable ASCII, which
 * is all the game's fonts draw. */
#ifndef PORT_RA_TOAST_H
#define PORT_RA_TOAST_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PORT_RA_TOAST_UNLOCK,      /* an achievement was earned and is being sent */
    PORT_RA_TOAST_NOT_AWARDED, /* its conditions were met while nothing can be sent (a study run) */
    PORT_RA_TOAST_LOGIN,       /* logged in and the set loaded: the game and how much of it is earned */
    PORT_RA_TOAST_COMPLETE,    /* every achievement of the game is earned */
    PORT_RA_TOAST_ERROR,       /* the server refused something, or an unlock is waiting to be sent */
    PORT_RA_TOAST_PAUSED,      /* fair play: achievements are paused, and why */
    PORT_RA_TOAST_RESUMED,     /* fair play: achievements are active again */
    PORT_RA_TOAST_KINDS
};

#define PORT_RA_TOAST_TITLE 64
#define PORT_RA_TOAST_TEXT 96
#define PORT_RA_TOAST_QUEUE 8      /* pop-ups waiting, the one shown among them */
#define PORT_RA_TOAST_CHALLENGES 4 /* challenges listed; more are counted and not listed */

/* What to draw now. The strings are this file's and last until the next call
 * of any function here. */
typedef struct PortRaToastView {
    int popup;              /* 1 while a pop-up is shown */
    int began;              /* 1 on the one call that brings this pop-up up: its sound rings now */
    int kind;               /* PORT_RA_TOAST_... */
    const char *label;      /* the kind's heading, "ACHIEVEMENT UNLOCKED" */
    const char *title;
    const char *text;       /* "" when the pop-up has two lines */
    unsigned alpha;         /* 0 to 255 */
    int progress;           /* 1 while the progress line is shown */
    const char *progress_title;
    const char *progress_text;
    int challenges;         /* how many of challenge[] are set */
    const char *challenge[PORT_RA_TOAST_CHALLENGES];
} PortRaToastView;

/* Forgets everything: at logout, and before another game's set. */
void portRaToastReset(void);

/* Queues a pop-up. maybe_text may be NULL. Returns 1 when queued and 0 when
 * the same pop-up is already waiting or the queue had no room for it: a full
 * queue gives up its oldest waiting pop-up that is not an unlock, and drops
 * the new one only when every waiting one is an unlock. */
int portRaToastPush(int kind, const char *title, const char *maybe_text);

/* The progress line: shown, or updated, for one achievement; and hidden. */
void portRaToastProgress(const char *title, const char *measured);
void portRaToastProgressHide(void);

/* A challenge begins (on) or ends for achievement id. */
void portRaToastChallenge(unsigned id, const char *title, int on);

/* Hides the progress line and every challenge, leaving the pop-ups: when
 * the set's progress is reset or replaced, and rcheevos will say afresh
 * what is under way. */
void portRaToastIndicatorsClear(void);

/* 1 when anything would be drawn: the game's draw hook tests this first. */
int portRaToastAny(void);

/* What to draw at now_ms (any clock in milliseconds that only grows; it may
 * wrap). Starts the next pop-up when the one shown has had its time. */
void portRaToastView(unsigned now_ms, PortRaToastView *out);

/* A kind's heading, and how long its pop-up stays, fades included. */
const char *portRaToastLabel(int kind);
unsigned portRaToastMillis(int kind);
/* 1 when a pop-up of this kind has a sound: an unlock and completion. It
 * rings as the pop-up comes up, so achievements earned in one frame ring
 * one after another, each with its pop-up, and never several at once. */
int portRaToastRings(int kind);

/* Copies text as the game's fonts can draw it: printable ASCII, with the
 * usual typographic quotes, dashes and ellipsis written plainly, any other
 * character as '?', and line breaks and tabs as spaces. Always terminates;
 * returns the length written. */
size_t portRaToastAscii(char *out, size_t size, const char *maybe_text);

#ifdef __cplusplus
}
#endif

#endif
