#ifndef PORT_WHATS_NEW_UI_H
#define PORT_WHATS_NEW_UI_H
/* What's New (FORK-117): the file-select screen's notice
 * (port/src/port_whats_new_ui.c). port_whats_new.h has the list. */
#include <ultra64.h>

/* Draws "What's New" and its dot at the upper right while lines are unread,
 * and keeps its click box; draws nothing and empties the box otherwise. */
Gfx *portWhatsNewNoticeDraw(Gfx *gdl);
/* 1 when the menu cursor (front.c's coordinates) is on the drawn notice. */
s32 portWhatsNewNoticeHit(f32 x, f32 y);

#endif
