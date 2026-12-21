#ifndef PORT_HUD_H
#define PORT_HUD_H
#include <ultra64.h>
#include <bondtypes.h>
#include "port/fast3d/hud_touch_clearance.h"
#define PORT_HUD_WEAPON_BOTTOM 36

s32 portHudOptionGet(const char *key, s32 *value);
s32 portHudOptionSet(const char *key, s32 value);
void portHudReset(s32 player);
void portHudTick(void);
/* kill: the hit left its target dead (Kill Markers, FORK-106). */
void portHudHit(s32 attacker, s32 headshot, s32 kill);
void portHudDamage(s32 victim, f32 incomingX, f32 incomingZ);
s32 portHudObjective(s32 index, s32 letter, s32 status, const char *text);
/* True while an alert for this objective result is shown or waiting. */
s32 portHudObjectiveQueued(s32 index, s32 status);
struct objective_entry;
void portHudObjectiveProgress(s32 stage, s32 difficulty, s32 count,
    struct objective_entry *const *objectives, const OBJECTIVESTATUS *statuses);
s32 portHudWeaponStripShown(void);
/* Distance from the viewport bottom to the top of the strip. */
s32 portHudWeaponStripTopInset(void);
s32 portHudAlwaysHealthShown(void);
struct damage_display_val;
void portHudStyleGauge(struct damage_display_val *vertices, s32 count);
/* HUD ammo icon slot (gunfire.c portAmmoIconPtr order), or -1 (FORK-053). */
struct sImageTableEntry;
s32 portHudAmmoIconSlot(const struct sImageTableEntry *image);
/* Tags the following ammo icon draw for the HD texture pack's art; NULL ends the tag. */
Gfx *portHudAmmoIconTag(Gfx *gdl, const struct sImageTableEntry *image);
/* Brackets the first-person weapon and hands: their textures stay the game's
 * own whatever an HD texture pack holds (arm_rendering.md). */
Gfx *portHudViewmodelTag(Gfx *gdl, s32 on);
/* Brackets a bottom-corner ammo element (hud_touch_clearance.h slot, 0 ends) so
 * browser touch controls over that corner cannot hide it (FORK-028). */
Gfx *portHudTouchClearTag(Gfx *gdl, s32 slot);
/* buildGaugeBarDL's 46-vertex gauge: 22 loads, at most 22 quads, one end. */
#define PORT_GAUGE_BAR_GFX 48
Gfx *portHudDraw(Gfx *gdl);
void portHudGunSight(Gfx **gdl);
/* Shared port overlay primitives, in native viewport coordinates. */
Gfx *portHudPanel(Gfx *gdl, f32 x, f32 y, f32 w, f32 h, u32 color);
Gfx *portHudLabel(Gfx *gdl, const char *text, s32 x, s32 y, f32 scale, u32 color, s32 maxWidth);
/* A label's size at a scale, to centre it; zero before the font is loaded (port_hud_label.c). */
void portHudLabelSize(const char *text, f32 scale, s32 *width, s32 *height);
/* Ellipse centred at x,y with radii along an axis turned by angle radians;
 * outline is a stroke width, or 0 to fill it. */
Gfx *portHudEllipse(Gfx *gdl, f32 x, f32 y, f32 radiusX, f32 radiusY, f32 angle, f32 outline, u32 color);
/* Two right-pointing chevrons (>>) centred at x,y, each halfHeight tall above
 * and below its tip; stroke scales the crosshair's line width (FORK-006). */
Gfx *portHudChevrons(Gfx *gdl, f32 x, f32 y, f32 halfHeight, f32 stroke, u32 color);
/* Cheat targets apply only to the corresponding solo stage and difficulty. */
s32 portHudMissionTargetSeconds(s32 stage, s32 difficulty);
s32 portHudMissionBestSeconds(s32 stage, s32 difficulty);
/* The same, and whether it is the save's 1023-second cap ("17:03+"). */
s32 portHudMissionBest(s32 stage, s32 difficulty, s32 *capped);
void portHudMissionTimerText(s32 ticks, s32 target, char *text, s32 size);
u32 portHudMissionTargetColor(s32 ticks, s32 target);
/* Shared smooth strokes for gameplay sights and menu/watch cursors. */
/* The reticle's and crosshairs' red while Crosshair Color is not set: the red of the original
 * cursor image (FORK-010). It was 0xff3a32, lighter and nearer orange than the menus' red text. */
#define PORT_HUD_RETICLE_RED 0xff0000
Gfx *portHudReticle(Gfx *gdl, f32 x, f32 y, f32 scaleX, f32 scaleY, u32 color, s32 ring);
Gfx *portHudReticleDashed(Gfx *gdl, f32 x, f32 y, f32 scaleX, f32 scaleY, u32 color, f32 phase);
#endif
