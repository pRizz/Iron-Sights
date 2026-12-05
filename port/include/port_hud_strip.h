#ifndef PORT_HUD_STRIP_H
#define PORT_HUD_STRIP_H
#include <ultra64.h>

/* Where the weapon strip (FORK-009) sits in a view, in native viewport units. */
#define PORT_HUD_STRIP_SCALE 0.7f
/* One card and the space after it. */
#define PORT_HUD_STRIP_PITCH (54 * PORT_HUD_STRIP_SCALE)

typedef struct {
    s32 slots;        /* cards drawn; 0 when none fits */
    s32 labels;       /* room for the +N overflow counts beside the cards */
    f32 x, y;         /* the first card's top left corner */
    f32 captionY;     /* top of the selected weapon's name */
    f32 left, right;  /* the name stays between these */
} HudStripLayout;

/* caption: the strip shows the selected weapon's name (Icons style). */
HudStripLayout portHudStripLayout(s32 count, s32 caption);
/* Distance from the view's bottom to the strip's top, its name row included. */
s32 portHudStripTopInset(s32 caption);
/* The widest part of lo..hi that at most two blocks (start, end) leave free. */
void portHudStripGap(f32 lo, f32 hi, f32 (*blocks)[2], s32 n, f32 *gapLo, f32 *gapHi);
/* Cards for a gap, as near centre as the gap allows: sets slots, labels and x. */
void portHudStripFit(HudStripLayout *layout, s32 count, f32 lo, f32 hi, f32 centre);
#endif
