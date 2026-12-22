/* RetroAchievements badges: the game's side (port_ra_badges.h, FORK-136,
 * RA-004). It keeps each badge's texels where the game's image path can
 * draw them, draws one, and makes the renderer's first upload of a badge
 * part of the stage's load.
 *
 * A badge is a 64 by 64 RGBA16 picture kept as two images of 64 by 32, its
 * lower half and its upper, since one load of the console's texture memory
 * holds 4 KB and the renderer keeps to that: drawn as one load it showed
 * its lower half twice. So a badge on screen is two textured rectangles,
 * four triangles and two draw calls, and nothing at all while none is. In
 * play that is a pop-up's or a challenge card's badge; in the Options
 * folder, the titles on the list's screen.
 *
 * Load before play: in a stage's hidden warm-up frames, each badge the
 * mission can show (portRaBadgeDue) is drawn once, two units square and
 * clear, so the renderer takes its texture then. During the mission only a
 * badge drawn in those frames is shown; one that became ready later is left
 * out of its pop-up until the next load. The menus draw any that is ready. */
#include <string.h>
#include <ultra64.h>
#include <bondtypes.h>
#include <bondconstants.h>
#include "fr.h"
#include "game/bondwalk2.h"
#include "game/othermodemicrocode.h"
#include "port_ra_badges.h"
#include "port_ra_game.h"

extern void *portAllocHigh(u32 size); /* pcsched.c */
extern int portLateLoadWarming(void); /* port_late_loads.c */
extern s32 dynGetFreeGfx2(Gfx *gdl);

Gfx *portRaBadgeDraw(Gfx *g, s32 slot, f32 x, f32 y, f32 size, u32 alpha, s32 dim);
s32 portRaBadgeForPlay(unsigned achievement);
Gfx *portRaBadgesWarm(Gfx *g);

/* Each image has the 16 bytes texSelect looks at before an image's texels
 * (port_textures.c: 0xFFFF there is no pool texture's number). They come
 * from the high arena, as every address the renderer is given must, a block
 * of BADGE_BLOCK images at a time: each call is a reservation of its own. */
#define BADGE_HEADER 16
#define BADGE_HALVES 2
#define BADGE_HALF_ROWS (PORT_RA_BADGE_SIDE / BADGE_HALVES)
#define BADGE_HALF_TEXELS (PORT_RA_BADGE_SIDE * BADGE_HALF_ROWS)
#define BADGE_HALF_BYTES (BADGE_HEADER + BADGE_HALF_TEXELS * sizeof(u16))
#define BADGE_BYTES (BADGE_HALVES * BADGE_HALF_BYTES)
#define BADGE_BLOCK 32
#define BADGE_WARM_A_FRAME 64

static u8 *sBlock[PORT_RA_BADGES / BADGE_BLOCK];
static struct sImageTableEntry sEntry[PORT_RA_BADGES][BADGE_HALVES]; /* [0] the lower half, [1] the upper */
static u8 sStored[PORT_RA_BADGES];
static u8 sWarm[PORT_RA_BADGES]; /* drawn in the warm-up frames of the stage being played */
static s32 sWarming;

int portRaGameLoadTime(void)
{
    if (portLateLoadWarming()) {
        return 2;
    }
    return portRaGameStage() < 0;
}

int portRaGameBadgeStore(int slot, const unsigned short *texels)
{
    u8 *image;
    s32 half;

    if (slot < 0 || slot >= PORT_RA_BADGES) {
        return 0;
    }
    if (sBlock[slot / BADGE_BLOCK] == NULL) {
        sBlock[slot / BADGE_BLOCK] = portAllocHigh((u32) (BADGE_BYTES * BADGE_BLOCK));
        if (sBlock[slot / BADGE_BLOCK] == NULL) {
            return 0;
        }
    }
    image = sBlock[slot / BADGE_BLOCK] + BADGE_BYTES * (size_t) (slot % BADGE_BLOCK);
    for (half = 0; half < BADGE_HALVES; half++, image += BADGE_HALF_BYTES) {
        struct sImageTableEntry *entry = &sEntry[slot][half];

        /* texels has the picture's bottom row first, so its first rows are the lower half */
        memset(image, 0xFF, BADGE_HEADER);
        memcpy(image + BADGE_HEADER, texels + half * BADGE_HALF_TEXELS, BADGE_HALF_TEXELS * sizeof(u16));
        memset(entry, 0, sizeof(*entry));
        entry->index = (uintptr_t) (image + BADGE_HEADER);
        entry->width = PORT_RA_BADGE_SIDE;
        entry->height = BADGE_HALF_ROWS;
        entry->level = 0;
        entry->format = G_IM_FMT_RGBA;
        entry->depth = G_IM_SIZ_16b;
        entry->flagsS = G_TX_NOMIRROR | G_TX_CLAMP;
        entry->flagsT = G_TX_NOMIRROR | G_TX_CLAMP;
    }
    sStored[slot] = 1;
    sWarm[slot] = 0;
    return 1;
}

/* Slot's badge with its top left at (x, y), size units a side, in the
 * screen's units. dim draws it dark, as one not yet earned. */
Gfx *portRaBadgeDraw(Gfx *g, s32 slot, f32 x, f32 y, f32 size, u32 alpha, s32 dim)
{
    const u32 shade = dim ? 0x58 : 0xFF;
    f32 position[2], extent[2];
    s32 half;

    if (slot < 0 || slot >= PORT_RA_BADGES || !sStored[slot] || dynGetFreeGfx2(g) < 1024) {
        return g;
    }
    gDPPipeSync(g++);
    gDPSetCycleType(g++, G_CYC_1CYCLE);
    gDPSetRenderMode(g++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    extent[0] = size * 0.5f;
    extent[1] = size * 0.25f;
    position[0] = x + size * 0.5f;
    for (half = 0; half < BADGE_HALVES; half++) {
        /* the lower half below the upper; each is stored bottom row first, as the
         * game's own images are, and so drawn flipped */
        position[1] = y + size * (half == 0 ? 0.75f : 0.25f);
        texSelect(&g, &sEntry[slot][half], 4, 0, 0);
        display_image_at_position(&g, position, extent, PORT_RA_BADGE_SIDE, BADGE_HALF_ROWS, 0, 0, 1, shade, shade,
                                  shade, alpha, 0, 0);
    }
    return g;
}

/* The slot to draw for an achievement's badge in a pop-up or a card, or -1
 * to leave it out: in a mission, one the warm-up frames did not draw. */
s32 portRaBadgeForPlay(unsigned achievement)
{
    const s32 slot = achievement != 0 ? (s32) portRaBadgeSlot(achievement) : -1;

    if (slot < 0 || !sStored[slot]) {
        return -1;
    }
    return (portRaGameStage() < 0 || sWarm[slot]) ? slot : -1;
}

/* Each frame, from the pop-ups' draw hook. In a stage's frames before its
 * first is shown, draws the badges the mission can show, clear and two units
 * square in the view's corner. */
Gfx *portRaBadgesWarm(Gfx *g)
{
    const s32 warming = portLateLoadWarming();
    s32 slot, drawn = 0;

    if (warming && !sWarming) {
        memset(sWarm, 0, sizeof(sWarm)); /* another stage's load */
    }
    sWarming = warming;
    if (!warming) {
        return g;
    }
    for (slot = 0; slot < PORT_RA_BADGES && drawn < BADGE_WARM_A_FRAME; slot++) {
        if (sStored[slot] && !sWarm[slot] && portRaBadgeDue((int) slot, portRaGameLevel())) {
            if (dynGetFreeGfx2(g) < 2048) {
                break;
            }
            g = portRaBadgeDraw(g, slot, (f32) viGetViewLeft(), (f32) viGetViewTop(), 2.0f, 0, 0);
            sWarm[slot] = 1;
            drawn++;
        }
    }
    return g;
}
