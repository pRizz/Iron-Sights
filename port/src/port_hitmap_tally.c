/* Debrief hit map tally (FORK-048): the lines under the FIGURES view's
 * legend. Hits shown is always there; every other line appears only when
 * its count is not 0: the hits the map could not record, the shown guns'
 * hat and gun hits (never placed on the figures), and, with every gun
 * shown, the kills in Kill total that no kill shot dot stands for, by how
 * they came about. Coordinates are the dossier's native 440x330 page. */
#include <stdio.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "port_hitmap.h"
#include "port_hitmap_draw.h"

#define TALLY_X     320
#define TALLY_RIGHT 384  /* the page's edge, where CLOSE ends */
#define TALLY_SCALE 0.55f
#define TALLY_MAX   (4 + PORT_HITMAP_DEATH_KINDS)

typedef struct TallyLine {
    const char *label;
    s32 count;
} TallyLine;

/* A death kind's line; the player's gun kills are the kill shot dots. */
static const char *const tallyDeathLabels[PORT_HITMAP_DEATH_KINDS] = {
    NULL, "Explosion kills", "Melee kills", "Thrown knife kills", "Run-over kills", "Kills by others"
};

static s32 tallyAdd(TallyLine *lines, s32 n, const char *label, s32 count)
{
    if (count <= 0 || label == NULL) return n;
    lines[n].label = label;
    lines[n].count = count;
    return n + 1;
}

/* shown: the dots on the figures; bodyHits: the debrief's head, body and
 * limb hits for the shown guns. Fists and knives never count as debrief hits
 * (no WEAPONSTATBITFLAG_PLAYER_STAT_HIT), so Not recorded is bullet hits the
 * map could not record: past its cap, or a box it could not find. */
static s32 tallyLines(s32 shown, s32 bodyHits, TallyLine *lines)
{
    const s32 gun = portHitMapGunShown();
    const PortHitMapGunCounts counts = portHitMapGunTotals(portHitMapGuns(), gun);
    s32 kind, n = 1;

    lines[0].label = "Hits shown";
    lines[0].count = shown;
    n = tallyAdd(lines, n, "Not recorded", bodyHits - shown);
    n = tallyAdd(lines, n, "Hat hits", counts.hat);
    n = tallyAdd(lines, n, "Gun hits", counts.gun);
    if (gun != PORT_HITMAP_ALL_GUNS) return n;
    for (kind = 0; kind < PORT_HITMAP_DEATH_KINDS; kind++) {
        n = tallyAdd(lines, n, tallyDeathLabels[kind], portHitMapDeaths(kind));
    }
    return n;
}

s32 portHitMapTallyCount(s32 shown, s32 bodyHits)
{
    TallyLine lines[TALLY_MAX];

    return tallyLines(shown, bodyHits, lines);
}

/* Each line at the tally's size, or narrower when it would pass the page's edge. */
Gfx *portHitMapTallyDraw(Gfx *g, s32 shown, s32 bodyHits, s32 top, s32 pitch)
{
    TallyLine lines[TALLY_MAX];
    const s32 n = tallyLines(shown, bodyHits, lines);
    s32 i;

    for (i = 0; i < n; i++) {
        char text[48];
        f32 scale = TALLY_SCALE;
        s32 width;

        snprintf(text, sizeof(text), "%s: %d", lines[i].label, lines[i].count);
        width = portHitMapInkWidth(text, scale);
        if (width > TALLY_RIGHT - TALLY_X) scale *= (f32)(TALLY_RIGHT - TALLY_X) / width;
        g = portHitMapInk(g, text, TALLY_X, top + i * pitch, scale, PAPER_TEXT);
    }
    return g;
}
