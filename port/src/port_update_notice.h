#ifndef PORT_UPDATE_NOTICE_H
#define PORT_UPDATE_NOTICE_H
/* The pop-up that tells the player, once, that the in-game updater moved a Mac's
 * app (FORK-095 UPD-007): when it is owed, what it says and how it fades
 * (port_update_notice.c, free of SDL and of files, so that test_update.sh can ask
 * every case), and when it is asked for (port_update_notice_ui.c, which also draws
 * it for src/boss.c). */
#include <stddef.h>

/* How long it stays, its fades included: 12 seconds of drawn frames. */
#define PORT_UPDATE_NOTICE_FRAMES 720

/* 1 when the app at RUNNING is the one a move placed at MOVEDTO, and TOLD, the
 * place the player was last told of, is another. */
int portUpdateNoticeOwed(const char *movedTo, const char *told, const char *running);
/* 0 to 255 at FRAME, counted from 0; 0 outside the pop-up's time. */
int portUpdateNoticeAlpha(int frame);
/* 0 when the copy at MOVEDFROM is on a mounted volume, as a disk image's is, or
 * is not known. */
int portUpdateNoticeOldDeletable(const char *movedFrom);
/* The folder the Updates page names RUNSFROM (portUpdateUiRunsFrom), in words. */
const char *portUpdateNoticePlace(const char *runsFrom);
const char *portUpdateNoticeHeading(void);
void portUpdateNoticeBody(char *out, size_t size, const char *place, int oldDeletable);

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
