#ifndef PORT_UPDATE_NOTICE_H
#define PORT_UPDATE_NOTICE_H
/* The pop-up that tells the player, once, that the in-game updater moved a Mac's
 * app (FORK-095 UPD-007): when it is owed, what it says and how it fades
 * (port_update_notice.c, free of SDL and of files, so that test_update.sh can ask
 * every case), and when it is asked for (port_update_notice_ui.c, which also draws
 * it for src/boss.c). */
#include <stddef.h>

/* How long it stays, its fades included, in the game's own time: 60ths of a second,
 * whatever the frame rate, so 12 seconds. */
#define PORT_UPDATE_NOTICE_FRAMES 720

/* 1 when the app at RUNNING is the one a move placed at MOVEDTO, and TOLD, the
 * place the player was last told of, is another. */
int portUpdateNoticeOwed(const char *movedTo, const char *told, const char *running);
/* 0 to 255 at FRAME, a 60th of a second counted from 0; 0 outside the pop-up's time. */
int portUpdateNoticeAlpha(int frame);
/* The pop-up's time after a drawn frame that took TICKS 60ths of a second (a half at
 * 120 frames a second), from AT; -1 once it is over. */
float portUpdateNoticeAdvance(float at, float ticks);
/* 0 when the copy at MOVEDFROM is on a mounted volume, as a disk image's is, or
 * is not known. */
int portUpdateNoticeOldDeletable(const char *movedFrom);
/* The folder the Updates page names RUNSFROM (portUpdateUiRunsFrom), in words. */
const char *portUpdateNoticePlace(const char *runsFrom);
const char *portUpdateNoticeHeading(void);
void portUpdateNoticeBody(char *out, size_t size, const char *place, int oldDeletable);
/* What the message box says when the app at APP, which did not start, is about to
 * be removed and no other is put in its place. */
void portUpdateNoticeRemoved(char *out, size_t size, const char *app);

/* The width of LINE, in the units of the wrap's WIDTH. */
typedef int (*PortUpdateNoticeMeasure)(const char *line);
/* Cuts TEXT in place, at spaces, into at most MOST lines of WIDTH; returns how many
 * there are. A single word may be wider, and the last line takes what is left. */
int portUpdateNoticeWrap(char *text, int width, PortUpdateNoticeMeasure measure, const char **lines, int most);

/* ---- port_update_notice_ui.c, game thread only --------------------------- */

/* The legal screen was drawn, and this start confirmed: the pop-up may be asked
 * for from now on. */
void portUpdateNoticeLegalScreen(void);
/* Each game frame, after a finished run was collected. */
void portUpdateNoticeFrame(void);

#endif
