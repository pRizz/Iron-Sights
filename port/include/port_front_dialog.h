#ifndef PORT_FRONT_DIALOG_H
#define PORT_FRONT_DIALOG_H
/* The folder menus' own dialog (the "Are you sure?" sheet of src/game/front.c)
 * for a question asked outside those menus: the in-game updater's on the legal
 * screen (FORK-095). Defined in front.c. One dialog is open at a time; the
 * folder menus do not see one opened here as theirs. Game thread only. */
#include <ultra64.h>

#define PORT_FRONT_DLG_RUNNING (-2)
#define PORT_FRONT_DLG_CANCELLED (-1)

/* Asks TITLE, which may hold several lines, each ending in a newline and all
 * of them under 128 characters. The first N of ANSWERS (three at most) stand
 * left to right, LIT the one picked at first. TITLE is copied; the answers'
 * texts must outlive the dialog. The pointer goes under the sheet, and back to
 * its place when the dialog closes. The fonts must be loaded, as they are from
 * a stage's first frame on. */
void portFrontDlgOpen(const char *title, const char *const *answers, s32 n, s32 lit);
/* 1 while a dialog opened here is up. The File Select closes it as it opens. */
s32 portFrontDlgIsOpen(void);
/* Hears this frame's input: RUNNING, CANCELLED, or the index of the answer
 * given, which closes it. RUNNING when none is open. */
s32 portFrontDlgTick(void);
/* Moves the lit answer one to the left (DIR < 0) or the right (DIR > 0), no
 * further than the last one, as the dialog's own buttons do; the pointer stays.
 * For a key the folder menus' dialogs do not hear. Nothing when none is open. */
void portFrontDlgStep(s32 dir);
/* A layer of colour DIM (RGBA) over the whole picture, the dialog and the
 * menus' pointer; DL as it came when none is open. */
Gfx *portFrontDlgDraw(Gfx *DL, u32 dim);
void portFrontDlgClose(void);

#endif
