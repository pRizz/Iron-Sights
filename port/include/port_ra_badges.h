/* RetroAchievements badges: each achievement's picture (FORK-136, RA-004).
 *
 * Once a set is loaded, each achievement's badge is fetched from the address
 * the server gave for it, on port_http_async's worker threads, and kept as
 * the PNG it came as in Data/RetroAchievements/Badges, so a later run reads
 * the file and asks the server for nothing. A badge is decoded to the
 * game's own texture form, 64 by 64 texels of RGBA16, and drawn through the
 * game's image path (port_ra_badge_draw.c).
 *
 * Load before play (scripts/port/late_loads.md): nothing here reads a file,
 * writes one or decodes a picture while a mission is being played. That
 * work is done in the menus, a few badges a tick, and in a stage's hidden
 * warm-up frames, all that are waiting; a badge fetched during a mission is
 * held as its bytes until then. The renderer's first upload of a badge's
 * texture is at the load too: the warm-up frames draw each badge the
 * mission can show. A badge that is not ready is left out of its pop-up.
 *
 * Plain C types only: port_ra_badges.c is compiled beside rcheevos and
 * port_ra_badge_draw.c with the game's headers. Game thread only. */
#ifndef PORT_RA_BADGES_H
#define PORT_RA_BADGES_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PORT_RA_BADGE_SIDE 64     /* texels a side: RetroAchievements' own size (drawn as two halves, port_ra_badge_draw.c) */
#define PORT_RA_BADGES 256        /* pictures kept; a larger set has none for the rest */
#define PORT_RA_BADGE_FETCHES 4   /* requests out at once: each is a thread of its own */
#define PORT_RA_BADGE_A_TICK 8    /* badges read or decoded in one tick of a menu */
#define PORT_RA_BADGE_BYTES 262144 /* a PNG larger than this is not kept */
#define PORT_RA_BADGE_NAME 16     /* a badge's name and its terminator */

/* ---- port_ra_badges.c -------------------------------------------------------- */

/* Each tick, from port_ra_client.c: starts the fetches that are due and,
 * at load time, reads and decodes what is waiting. */
void portRaBadgesFrame(void);
/* How many of the set's badges are ready to draw, and how many it has. */
void portRaBadgesCounts(int *ready, int *total);
/* The picture slot of an achievement's badge, or -1 while it is not ready. */
int portRaBadgeSlot(unsigned achievement);
/* 1 when slot's badge can come up in mission level (PORT_RA_LEVEL_..., -1
 * for none): its achievement is not earned yet and its description names
 * that mission or none, or a pop-up for it is still up or waiting
 * (portRaToastHolds). The warm-up frames draw these. */
int portRaBadgeDue(int slot, int level);

/* ---- port_ra_badge_rules.c ---------------------------------------------------- */

/* Pure, for the harness too. A badge's name is part of a file's name, so
 * only letters, digits, '_' and '-' are taken, at most 15 of them. */
int portRaBadgeNameValid(const char *name);
/* 1 when a badge may be fetched from url: an https address, or, in a test
 * build, one on the stand-in server maybe_test_host ("http://127.0.0.1:"
 * and a port). The address is the server's answer, so nothing else is
 * followed. */
int portRaBadgeAddressAllowed(const char *url, const char *maybe_test_host);
/* A picture of width by height RGBA bytes, top row first, as
 * PORT_RA_BADGE_SIDE squared texels of RGBA16 (rrrrrgggggbbbbba in the
 * host's order), bottom row first, as the game's image path draws them.
 * Another size is sampled to fit. A texel under half opaque is clear. */
void portRaBadgeTexels(const unsigned char *rgba, int width, int height, unsigned short *texels);

/* ---- port_ra_badge_png.cpp --------------------------------------------------- */

/* Decodes a PNG to texels (as portRaBadgeTexels). 0 for one it cannot read. */
int portRaBadgePng(const unsigned char *png, size_t size, unsigned short *texels);

/* ---- port_ra_badge_draw.c, or a harness's stand-in --------------------------- */

/* 1 while reading and decoding belong to a load: in the menus, and in a
 * stage's frames before its first is shown. 2 for the second, when nothing
 * is rationed. */
int portRaGameLoadTime(void);
/* Keeps slot's texels (it copies them). 0 when there was no memory. */
int portRaGameBadgeStore(int slot, const unsigned short *texels);

#ifdef __cplusplus
}
#endif

#endif
