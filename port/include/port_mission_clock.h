#ifndef PORT_MISSION_CLOCK_H
#define PORT_MISSION_CLOCK_H
#include <ultra64.h>

typedef struct {
    s32 x, elapsedY, bestY, bottom, toastY;
} PortMissionClockLayout;

/* Native viewport units; shrinking the legacy HUD only increases clearance. */
PortMissionClockLayout portMissionClockLayout(s32 left, s32 top, s32 lineHeight, s32 hasBest);

/* The top-left text corner. The show_fps counter, the mission clock,
 * subtitles, objective alerts, the debug readouts and console notices share
 * one layout, so none draws over another. Boxes are in screen units (after
 * HUD Scale); a hidden element's box is all zero. `safeX/safeY` is the
 * browser's safe-area inset in HUD units (port/web/lifecycle.c), 0 natively. */
typedef struct {
    s32 x, y, right, bottom;
} PortHudBox;
/* The FPS counter's text origin (inside its one-unit outline) and outer edges. */
PortHudBox portHudFpsLayout(s32 left, s32 top, s32 safeX, s32 safeY, s32 textWidth, s32 textHeight);
/* Layout-unit x offset for the clock, so its left edge clears the safe area
 * and, after HUD Scale (`scale` 1 or 2), the FPS counter's right edge. */
s32 portHudClockOffsetX(s32 left, s32 fpsRight, s32 safeX, s32 scale);
/* Keep the native subtitle bar below the complete clock block, when enabled,
 * and below `screenBottom` (the FPS counter where it shares the text's columns). */
s32 portHudSubtitleLayoutTop(s32 viewTop, s32 textY, s32 clockBottom, s32 smallHud, s32 screenBottom);
s32 portHudSubtitleTop(s32 textX, s32 textY);
/* Actual subtitle bar bounds, after native HUD scaling; reset each render. */
void portHudSubtitleBottom(s32 bottom);
/* The objective alert card's bottom edge while it shows, else 0; reset each render. */
void portHudObjectiveCardBottom(s32 bottom);
/* The top line the objective card and the achievement pop-ups share, under
 * the view's top (FORK-147; the card's had been 28). */
#define PORT_HUD_OBJECTIVE_TOP 24
s32 portHudObjectiveLayoutTop(s32 viewTop, s32 clockToastY, s32 subtitleBottom, s32 screenBottom);
/* The debug readout rows (testing-man position, show_input) start at `base`
 * unless the corner's FPS counter, clock or NOCLIP label reach below it. */
s32 portHudDebugLayoutTop(s32 base, s32 fpsBottom, s32 clockBottom, s32 labelBottom);
s32 portHudDebugRowsTop(void);
/* The Mission Status Mark's top (FORK-147): seven units under `top`, and
 * three under the NOCLIP label and the subtitle bar while they show. */
s32 portHudMissionMarkLayoutTop(s32 top, s32 labelBottom, s32 subtitleBottom);
#define PORT_HUD_MISSION_MARK_SIZE 10
/* Its corner box this frame, `size` units square at the view's top right, in
 * from the safe area. `share` is how far the mark is in it, 0 to 1: 0 while
 * it is on the objective card. Calling this records the share, and the box's
 * bottom edge while the mark is there, for the frame. */
PortHudBox portHudMissionMarkBox(s32 size, f32 share);
/* Where a row `height` units tall goes on the corner's line: its right edge
 * and its top, on the box's centre line. The row ends at the box's right
 * edge while the mark is away and `gap` left of the box when it is there,
 * by `share` between. The achievements' challenge marks sit there (FORK-136). */
void portHudMissionMarkRow(const PortHudBox *mark, f32 share, s32 height, s32 gap, s32 *right, f32 *top);
/* The corner as the HUD last laid it out, for what shares its row: 0 when no
 * gameplay HUD drew, 1 with its box and the mark's share of it, 2 when that
 * box is drawn at the window's right edge (HUD Layout Wide), as
 * PORT_HUD_ANCHOR_RIGHT places it. Read once a frame: it is cleared, so a
 * frame with no HUD has none. */
s32 portHudTakeMissionMark(PortHudBox *out, f32 *share);
/* Whether the corner's row is drawn: not while the game has its HUD messages
 * off, as it does for the health display after a hit and for a scripted
 * moment. The Mission Status Mark is not drawn then (port_hud.c), and what
 * shares its row goes with it (owner decision, 2026-12-26). */
s32 portHudCornerRowShown(void);
Gfx *portHudDrawMissionTimer(Gfx *gdl);
s32 portHudObjectiveTop(void);
/* show_fps: draws the counter (player one only) and records how far down the
 * corner's text reaches this frame, for console notices. */
Gfx *portHudDrawFpsCounter(Gfx *gdl);
/* The lowest edge of this frame's top-left text, in screen units; 0 once read
 * or when no gameplay HUD drew. The console's notices start below it. */
s32 portHudTakeTopReserved(void);
/* The lowest edge of what reached the view's right side at the top this
 * frame (the subtitle bar, the objective card, the NOCLIP label, the
 * Mission Status Mark), in the
 * same units; 0 once read or when no gameplay HUD drew. Whatever draws at
 * the top right starts below it. */
s32 portHudTakeTopWideReserved(void);
/* Something else is drawn there down to `bottom` this frame, before the edge is
 * read: the updater's pop-up in the menus (FORK-095). */
void portHudReserveTopWide(s32 bottom);
/* The safe-area inset in HUD units for the current frame (0 natively). */
void portHudSafeArea(s32 *dx, s32 *dy);
#endif
