#ifndef PORT_HITMAP_H
#define PORT_HITMAP_H
/* Debrief hit map (FORK-048): where each of the player's bullets struck a
 * character in the current solo mission, drawn on front and back body figures
 * on the mission debrief. port_hitmap.c is the pure placement and layout core,
 * port_hitmap_game.c records hits and port_hitmap_draw.c draws the debrief. */
#include <ultra64.h>
#include <bondtypes.h>

#define PORT_HITMAP_MAX_HITS  1024
#define PORT_HITMAP_MAX_BOXES 24

/* PortHitMapHit.flags */
#define PORT_HITMAP_BACK 1 /* entered through the box's back half */
#define PORT_HITMAP_KILL 2 /* the hit that took the character past its health */

/* One hit, relative to its body part's hit box: u runs along the box's local
 * x from its low side, v along its local y, both 0..65535. A box keeps that
 * frame in every pose, so the point lands on the same part of the figure. */
typedef struct PortHitMapHit {
    u8 box;   /* index into the figure's boxes */
    u8 flags;
    u16 u;
    u16 v;
    /* Damage in thousandths of the victim's full health (portHitMapDamageUnits):
     * all of it, and the part a kill shot spent past the health left. 0 when
     * the hit did no damage, as on a character already dying. */
    u16 damage;
    u16 overkill;
    u8 weapon; /* the ITEM_IDS gun that fired it, for the closer look's gun filter */
} PortHitMapHit;

/* The Parts view's rows: left and right sides counted together. */
enum {
    PORT_HITMAP_GROUP_HEAD,
    PORT_HITMAP_GROUP_CHEST,
    PORT_HITMAP_GROUP_PELVIS,
    PORT_HITMAP_GROUP_UPPER_ARM,
    PORT_HITMAP_GROUP_FOREARM,
    PORT_HITMAP_GROUP_HAND,
    PORT_HITMAP_GROUP_THIGH,
    PORT_HITMAP_GROUP_SHIN,
    PORT_HITMAP_GROUP_FOOT,
    PORT_HITMAP_GROUPS
};

#define PORT_HITMAP_HEALTH 1000 /* PortHitMapHit damage units in one full health */

typedef struct PortHitMapGroupStats {
    s32 hits, kills;
    u32 damage; /* PortHitMapHit damage units */
} PortHitMapGroupStats;

typedef struct PortHitMapStats {
    PortHitMapGroupStats groups[PORT_HITMAP_GROUPS];
    s32 hits, kills;
    u32 damage, overkill;
} PortHitMapStats;

/* The closer look's gun filter: every gun, or one ITEM_IDS gun. */
#define PORT_HITMAP_ALL_GUNS (-1)

/* One gun's share of the debrief's counters (SHOT_REGISTER_*), counted where
 * the game counts them. hitShots is the shots that hit anything, so a
 * shotgun's pellets count one shot, and accuracy never passes 100%. */
typedef struct PortHitMapGunCounts {
    s32 shots, hitShots;
    s32 head, body, limb, gun, hat, object;
} PortHitMapGunCounts;

typedef struct PortHitMapGunTally {
    PortHitMapGunCounts guns[ITEM_IDS_MAX];
    s32 pullGun;    /* the latest shot's gun, or -1 */
    s32 pullScored; /* that shot has already hit something */
} PortHitMapGunTally;

/* How a kill in the debrief's Kill total came about. The closer look's
 * FIGURES view lists every kind but the first, which the kill shot dots show. */
enum {
    PORT_HITMAP_DEATH_SHOT,      /* the player's gun */
    PORT_HITMAP_DEATH_EXPLOSION, /* any blast, and a rocket's direct hit */
    PORT_HITMAP_DEATH_MELEE,     /* the player's fists or knife slash */
    PORT_HITMAP_DEATH_THROWN,    /* the player's thrown knife */
    PORT_HITMAP_DEATH_RUNOVER,   /* under the tank the player drives */
    PORT_HITMAP_DEATH_OTHERS,    /* not the player's hit: a guard's shot, a script */
    PORT_HITMAP_DEATH_KINDS
};

/* The characters the player's hits have taken past their health and that
 * have not been counted as kills yet (the death can start a few ticks later,
 * after a hit reaction). The oldest is forgotten when it is full. */
#define PORT_HITMAP_LETHAL_MAX 16
typedef struct PortHitMapLethal {
    const void *chrs[PORT_HITMAP_LETHAL_MAX];
    s32 next;
} PortHitMapLethal;

/* Where the FIGURES view's legend and the lines under it go, in native page
 * rows: the three dot entries, the shading key, then the tally's first line
 * and the step between its lines. */
typedef struct PortHitMapLegendRows {
    s32 dot[3];
    s32 heat;
    s32 tally, pitch;
} PortHitMapLegendRows;

/* A body part's hit box, drawn as the ellipse inscribed in it. GE's unanimated
 * skeleton spreads every limb out sideways along its bone's local x, so
 * portHitMapPose swings the leg chains down about the hips and the arms into
 * an A-pose about the shoulders. */
typedef struct PortHitMapBox {
    s32 part;    /* HIT_* body part */
    s32 ordinal; /* nth box of this part in node order */
    f32 jointX, jointY; /* unanimated joint position, model units, y up */
    f32 x0, x1, y0, y1; /* bounds in the joint's frame */
    /* Posed (portHitMapPose): centre, turn and direction of local +x, half extents. */
    f32 cx, cy, angle, ax, ay, hx, hy;
} PortHitMapBox;

typedef struct PortHitMapFigure {
    s32 count;
    PortHitMapBox boxes[PORT_HITMAP_MAX_BOXES];
} PortHitMapFigure;

/* Screen placement of one figure: screen = origin + scale * posed point. */
typedef struct PortHitMapView {
    f32 originX, originY;
    f32 scaleX, scaleY; /* scaleX < 0 mirrors (back view); scaleY < 0 (y up) */
    f32 width, height;  /* the fitted figure, centred in the rectangle */
} PortHitMapView;

/* Core (pure). */
s32 portHitMapRayToLocal(const Mtxf *mtx, const coord3d *origin, const coord3d *dir,
                         coord3d *localOrigin, coord3d *localDir);
s32 portHitMapBoxEntry(const struct bbox *box, const coord3d *origin, const coord3d *dir, coord3d *entry);
PortHitMapHit portHitMapPlace(s32 boxIndex, const struct bbox *box, const coord3d *entry,
                              const coord3d *localDir);
s32 portHitMapFigureFind(const PortHitMapFigure *figure, s32 part, s32 ordinal);
/* A HIT_* body part's Parts view row, or -1. */
s32 portHitMapGroup(s32 part);
/* A hit's damage from the victim's damage before and after it and its full
 * health, in PortHitMapHit units (each clamped to u16). */
void portHitMapDamageUnits(f32 before, f32 after, f32 maxdamage, u16 *damage, u16 *overkill);
/* Hits, kill shots and damage by Parts view row, and their totals, for one
 * gun or PORT_HITMAP_ALL_GUNS. */
void portHitMapStatsCompute(const PortHitMapFigure *figure, const PortHitMapHit *hits, s32 count,
                            s32 gun, PortHitMapStats *stats);
/* TRUE when the hit counts under the gun filter. */
s32 portHitMapGunMatch(const PortHitMapHit *hit, s32 gun);
void portHitMapGunTallyReset(PortHitMapGunTally *tally);
/* One of the debrief's counter bumps (SHOT_REGISTER_*) for a gun. Hits are
 * resolved straight after the shot that fired them, so a hit scores the
 * latest shot if it is the same gun's and has not scored yet. */
void portHitMapGunTallyAdd(PortHitMapGunTally *tally, s32 gun, s32 shotRegister);
/* One gun's counts, or every gun's added up (PORT_HITMAP_ALL_GUNS). */
PortHitMapGunCounts portHitMapGunTotals(const PortHitMapGunTally *tally, s32 gun);
/* Hits on characters: head, body, limb, gun and hat, as the debrief counts them. */
s32 portHitMapGunHits(const PortHitMapGunCounts *counts);
/* Shots that hit, in whole percent of the shots fired; -1 with no shots. */
s32 portHitMapGunAccuracy(const PortHitMapGunCounts *counts);
/* The guns that fired or hit, most hits first, then most shots, then item
 * order. Returns how many were written (at most max). */
s32 portHitMapGunList(const PortHitMapGunTally *tally, s32 *guns, s32 max);
/* The kind of a death by a hit with an ITEM_IDS item, the player's or not. */
s32 portHitMapDeathKind(s32 item, s32 byPlayer);
/* The kind of a death chrlvExplosionDamage dealt: a blast's, or, outside
 * one, the tank's when the player is driving it. */
s32 portHitMapBlastKind(s32 inBlast, s32 inTank);
void portHitMapLethalNote(PortHitMapLethal *lethal, const void *chr);
/* TRUE when the character was noted; it is forgotten either way. */
s32 portHitMapLethalTake(PortHitMapLethal *lethal, const void *chr);
/* The legend's rows for a tally of this many lines: the roomy layout while
 * they fit above the page's foot, else everything closer together. */
PortHitMapLegendRows portHitMapLegendRows(s32 lines);
void portHitMapPose(PortHitMapFigure *figure);
/* Fit a posed figure in a screen rectangle; back views mirror it. */
PortHitMapView portHitMapLayout(const PortHitMapFigure *figure, s32 back,
                                f32 x, f32 y, f32 w, f32 h);
/* A hit on its part's ellipse, in posed figure units. */
void portHitMapHitPoint(const PortHitMapFigure *figure, const PortHitMapHit *hit, f32 *x, f32 *y);

/* Recording (port_hitmap_game.c). */
s32 portHitMapOptionGet(const char *key, s32 *value);
s32 portHitMapOptionSet(const char *key, s32 value);
void portHitMapReset(void);
struct ShotData;
struct BulletHit;
void portHitMapBullet(struct ShotData *shot, struct BulletHit *bhit);
void portHitMapDamage(struct ChrRecord *chr, f32 before);
/* inc_curplayer_hitcount_with_weapon (gunfire.c): a counter the debrief keeps, by gun. */
void portHitMapShotRegister(s32 gun, s32 shotRegister);
const PortHitMapGunTally *portHitMapGuns(void);
/* triggered_on_shot_hit (chraction.c): a hit's death, as Kill total counts it. */
void portHitMapDeath(struct ChrRecord *chr, s32 item);
/* chrlvExplosionDamage (chraction.c): its death, as Kill total counts it. */
void portHitMapBlastDeath(struct ChrRecord *chr);
/* explosion.c, around its chrlvExplosionDamage call: a blast is dealing damage. */
void portHitMapBlast(s32 on);
/* This mission's deaths of a PORT_HITMAP_DEATH_* kind. */
s32 portHitMapDeaths(s32 kind);
/* Test harness only (GE_HITMAP_PROBE odd=): count n more deaths of a kind. */
void portHitMapDeathsAdd(s32 kind, s32 n);
s32 portHitMapCount(void);
/* Test harness only (GE_HITMAP_PROBE cap=<n>): record at most limit hits. */
void portHitMapLimitSet(s32 limit);
const PortHitMapHit *portHitMapHits(void);
const PortHitMapFigure *portHitMapFigure(void);

/* Debrief (front.c constructor_menu0D_missioncomplete and its interface). */
s32 portHitMapShown(void);
/* TRUE while the debrief draws the map; it then prints the counts below. */
s32 portHitMapDebriefDrawn(void);
s32 portHitMapZoomed(void);
/* Closing the closer look from outside (the debrief's init) also returns it to FIGURES. */
void portHitMapZoomSet(s32 zoomed);
/* The closer look's view: FIGURES (0) or PARTS (1). */
s32 portHitMapPartsShown(void);
void portHitMapPartsSet(s32 parts);
/* onTab: the cursor is on NEXT or PREVIOUS. TRUE when the press was the map's. */
s32 portHitMapDebriefInput(s32 onTab, s32 *nextHighlight);
/* Rows the debrief reports, so the overview keeps clear of them. */
#define PORT_HITMAP_ROW_STATS  0 /* a statistics value above the weapon */
#define PORT_HITMAP_ROW_WEAPON 1 /* the weapon of choice */
/* A row printed at x. */
void portHitMapDebriefText(s32 row, s32 x, const char *text);
/* The shot and kill totals with the head, body, limb and other hits stacked
 * under them, leaving the lower-right corner to the map. */
Gfx *portHitMapDebriefCounts(Gfx *gdl, s32 shots, s32 kills, s32 head, s32 body, s32 limb, s32 other, s32 allHits);
Gfx *portHitMapDebriefDraw(Gfx *gdl, s32 bodyHits);
#endif
