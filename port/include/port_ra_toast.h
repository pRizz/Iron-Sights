/* RetroAchievements pop-ups (FORK-136, RA-003): what is on screen now.
 *
 * Three things can show at once, top right, one under the other:
 * - a pop-up: an unlock, the login summary, completion, a server error, or
 *   the fair-play pause beginning or ending. They queue and show one at a
 *   time, each for its kind's time, fading in and out.
 * - the progress line: the one achievement rcheevos is reporting progress
 *   for ("12/20"), shown until rcheevos hides it.
 * - the challenges: the achievements whose challenge is under way, each
 *   until it ends. They are drawn as small marks with no text; a pop-up
 *   says what each is as it begins and when it is lost, and a control
 *   opens them into cards with their titles and descriptions for a while.
 *   One whose description names missions, or a difficulty, is shown only
 *   there (port_ra_levels.h). Marks left alone dim, as the health and
 *   armour gauges do.
 *
 * Pure: no game, no rcheevos, and time is the caller's milliseconds, so the
 * ROM-free harness (scripts/port/test_ra_play.sh) runs it on a made-up
 * clock. port_ra_play.c fills it from rcheevos' events and port_ra_game.c
 * draws what portRaToastView gives. Text is kept as printable ASCII, which
 * is all the game's fonts draw. */
#ifndef PORT_RA_TOAST_H
#define PORT_RA_TOAST_H

#include <stddef.h>

#include "port_ra_levels.h"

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
    PORT_RA_TOAST_CHALLENGE,   /* a challenge began: the achievement and what it asks */
    PORT_RA_TOAST_CHALLENGE_ENDED, /* a challenge was lost: its mark has gone */
    PORT_RA_TOAST_KINDS
};

#define PORT_RA_TOAST_TITLE 64
#define PORT_RA_TOAST_TEXT 256     /* a whole description: RetroAchievements keeps one under 256 */
#define PORT_RA_TOAST_LINES 4      /* the most lines a description is drawn on */
#define PORT_RA_TOAST_QUEUE 8      /* pop-ups waiting, the one shown among them */
#define PORT_RA_TOAST_CHALLENGES 4 /* challenges marked; a fifth is under way with no mark */
#define PORT_RA_TOAST_CHALLENGES_KEPT 16 /* under way, those of other missions among them */

/* What to draw now. The strings are this file's and last until the next call
 * of any function here. */
typedef struct PortRaToastView {
    int popup;              /* 1 while a pop-up is shown; 0 for one that only rings (pop-ups are off) */
    int began;              /* 1 on the one call that brings this pop-up up: its sound rings now */
    int kind;               /* PORT_RA_TOAST_... */
    unsigned achievement;   /* the achievement it is about, for its badge; 0 for none */
    const char *label;      /* the kind's heading, "ACHIEVEMENT UNLOCKED" */
    const char *title;
    const char *text;       /* "" when the pop-up has two lines */
    unsigned alpha;         /* 0 to 255 */
    int progress;           /* 1 while the progress line is shown */
    const char *progress_title;
    const char *progress_text;
    int challenges;         /* how many of challenge[] are set: those shown in this mission */
    int cards;              /* 1 while they are open as cards, 0 while they are marks */
    unsigned marks_alpha;   /* the marks' opacity, 255 down to PORT_RA_TOAST_MARKS_DIM when left alone */
    const char *challenge[PORT_RA_TOAST_CHALLENGES];
    const char *challenge_text[PORT_RA_TOAST_CHALLENGES]; /* the description, "" for none */
    unsigned challenge_id[PORT_RA_TOAST_CHALLENGES];      /* the achievement, for its badge */
} PortRaToastView;

/* The Achievements page's settings (RA-004). Achievement Pop-ups: All shows
 * everything; Unlocks Only leaves out the login summary, the challenges'
 * pop-ups and the progress line, keeping an unlock, completion, an error
 * and the fair-play pause; Off shows none. Challenge Marks off hides the
 * marks and their cards. A pop-up that rings (portRaToastRings) still takes
 * its turn while pop-ups are off, unseen and for
 * PORT_RA_TOAST_UNSEEN_MS, so unlocks earned together still ring one after
 * another; the Unlock Sound setting is the game's (portRaGameSound). */
enum { PORT_RA_POPUPS_OFF, PORT_RA_POPUPS_UNLOCKS, PORT_RA_POPUPS_ALL };
#define PORT_RA_TOAST_UNSEEN_MS 1200u
void portRaToastSettings(int popups, int marks);

/* Forgets everything: at logout, and before another game's set. */
void portRaToastReset(void);

/* Queues a pop-up. maybe_text may be NULL. Returns 1 when queued and 0 when
 * the same pop-up is already waiting or the queue had no room for it: a full
 * queue gives up its oldest waiting pop-up that is not an unlock, and drops
 * the new one only when every waiting one is an unlock. */
int portRaToastPush(int kind, const char *title, const char *maybe_text);
/* The same for a pop-up about one achievement, whose badge is drawn in it. */
int portRaToastPushFor(int kind, const char *title, const char *maybe_text, unsigned achievement);
/* 1 while a pop-up for achievement is up or waiting its turn: a mission's
 * load makes its badge ready too, since the pop-up outlasts the load. */
int portRaToastHolds(unsigned achievement);

/* The progress line: shown, or updated, for one achievement; and hidden. */
void portRaToastProgress(const char *title, const char *measured);
void portRaToastProgressHide(void);

/* A challenge begins (on) or ends for achievement id. named is where its
 * description says it belongs (portRaWhereNamed). */
void portRaToastChallenge(unsigned id, const char *title, const char *maybe_text, PortRaWhere named, int on);

/* The mission being played (PORT_RA_LEVEL_..., or -1 for none) and its
 * difficulty (PORT_RA_DIFFICULTY_..., or -1): a challenge is shown when
 * portRaWhereShows says so for it. */
void portRaToastMission(int level, int difficulty);

/* The marks are whole for PORT_RA_TOAST_MARKS_QUIET_MS after a challenge
 * shown here begins or ends, a mission starts, or the cards close; then
 * they dim over PORT_RA_TOAST_MARKS_FADE_MS to PORT_RA_TOAST_MARKS_DIM of
 * 255 and stay there. The times and the dimmed opacity are the health and
 * armour gauges' (FORK-013): three quiet seconds, one of fading, 25%. */
#define PORT_RA_TOAST_MARKS_QUIET_MS 3000u
#define PORT_RA_TOAST_MARKS_FADE_MS 1000u
#define PORT_RA_TOAST_MARKS_DIM 64u

/* The control that opens the challenges into cards, and closes them, was
 * pressed. It is acted on at the next portRaToastView, on its clock. Cards
 * open only while a challenge is shown, and close by themselves after
 * PORT_RA_TOAST_CARDS_MS, longer for long descriptions up to twice that. */
#define PORT_RA_TOAST_CARDS_MS 10000u
void portRaToastCardsToggle(void);

/* Hides the progress line and every challenge, leaving the pop-ups: when
 * the set's progress is reset or replaced, and rcheevos will say afresh
 * what is under way. */
void portRaToastIndicatorsClear(void);

/* 1 when anything would be drawn: the game's draw hook tests this first. */
int portRaToastAny(void);

/* What to draw at now_ms (any clock in milliseconds that only grows; it may
 * wrap). Starts the next pop-up when the one shown has had its time. */
void portRaToastView(unsigned now_ms, PortRaToastView *out);

/* Where the first of the three starts: 24 units under the view's top, the
 * row under the Suspend Points notice, or 3 under reserved_bottom, the
 * lowest edge of what the HUD drew across the top this frame (the subtitle
 * bar, an objective card, the NOCLIP label; 0 for none), when that is
 * lower. So a pop-up never covers one of those; it moves down for as long
 * as they show. */
int portRaToastTop(int view_top, int reserved_bottom);

/* The clock the draw hook gives portRaToastView: it counts only time that
 * was drawn. Each call adds the host clock's step since the last, a quarter
 * of a second at most, so a pop-up's time does not run out behind a level
 * load or a stall, which is when a mission's last achievements are earned. */
unsigned portRaToastDrawnMs(unsigned host_ms);

/* A kind's heading, and how long its pop-up stays, fades included:
 * portRaToastMillis for one with up to 60 characters of title and text, and
 * portRaToastTime for one with characters of them, which adds 60 ms for each
 * character past 60 up to twice the kind's time. A long description is
 * given the time it takes to read. */
const char *portRaToastLabel(int kind);
unsigned portRaToastMillis(int kind);
unsigned portRaToastTime(int kind, size_t characters);

/* Challenge index of those under way (0 is the oldest), shown or not: its
 * achievement, its title and whether it is shown in this mission. Returns 0
 * past the last. Any pointer may be NULL. */
int portRaToastChallengeAt(int index, unsigned *id, const char **title, int *shown);

/* A description on lines. measure gives the width of the first length
 * characters of text in the caller's units, or 0 when it cannot say (no
 * font yet, or more characters than it measures). Each line but the last
 * is the longest run of whole words measure puts within width; the last of
 * most lines takes the rest, which the caller cuts to the width. A word
 * that does not fit ends the splitting: it and the rest are one line.
 * Returns how many lines were written, 0 for no text. Each line points
 * into text and is not terminated. */
typedef struct PortRaToastLine {
    const char *start;
    size_t length;
} PortRaToastLine;
typedef int (*PortRaToastMeasure)(const char *text, size_t length, void *context);
int portRaToastWrap(const char *text, int width, PortRaToastMeasure measure, void *context, PortRaToastLine *lines,
                    int most);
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
