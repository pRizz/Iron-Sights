/* RetroAchievements memory map for the US game (FORK-136, RA-002): which of
 * the port's variables hold what the console holds at each N64 address an
 * achievement set reads. port_ra_memory.c turns reads into bytes through it.
 *
 * Every row is an address of the original game and the decomp's own name
 * for what lives there. Where the sources carry the address in a comment
 * the row follows it; the others were worked out from the order of each
 * file's declarations and checked against the initial values of the ROM's
 * data (scripts/port/retro_achievements_plan.md, RA-002). Nothing here says
 * what a set compares or counts, and no text of RetroAchievements' is here.
 *
 * Three things the port cannot hold where the console does:
 *  - A record on the heap (the player, the guards) is wherever the host put
 *    it. Each gets a stand-in address in the expansion memory, which this
 *    game never uses: the pointer to it reads as that address, and a read
 *    there is answered from the record's members by name, so a 64-bit
 *    build, whose records are laid out differently, answers the same.
 *  - Memory below the game's data is the console's own: its exception
 *    vectors and the code the ROM starts with. A set reaches it when it
 *    follows a pointer that is null, and the console answers with what is
 *    there, so this map does too, from the player's ROM.
 *  - An address in the console's heap that a set reads directly has no
 *    counterpart here and is not covered: the read fails and rcheevos
 *    marks the achievements that need it unsupported. */
#include <stddef.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "platform_info.h"
#include "fr.h"
#include "game/bg.h"
#include "game/bondview.h"
#include "game/cheat.h"
#include "game/chr.h"
#include "game/chrai.h"
#include "game/front.h"
#include "game/objective_status.h"
#include "game/options.h"
#include "game/player.h"
#include "game/propobj.h"
#include "port_ra_memory.h"
#include "romdata.h"

/* Declared in their own files only. */
extern struct VideoSettings_s g_ViDataArray[];
extern s32 g_BgStack[];
extern s16 word_CODE_bss_8007A0F2;

/* The regions, in address order: a pointer row names its target by these. */
enum {
    REGION_VECTORS,
    REGION_CODE,
    REGION_DATA,
    REGION_PROPS,
    REGION_BSS,
    REGION_PLAYER_DATA,
    REGION_BSS_END,
    REGION_PLAYER,
    REGION_CHRS,
    REGION_TILE
};

#define N64_CODE 0x80000400u       /* where the console puts the start of the ROM's code */
#define N64_DATA 0x80020D90u       /* the game's data; its bss follows */
#define N64_PROPS 0x80069C38u      /* g_Props */
#define N64_PROPS_END 0x80071618u  /* 600 records of 0x34 bytes */
#define N64_PLAYER_DATA 0x80079EF0u /* g_playerPlayerData */
#define N64_BSS_END 0x8007A0B0u    /* g_CurrentPlayer and what follows it in bss */
#define N64_PLAYER 0x80400000u     /* stand-in: the record g_CurrentPlayer points at */
#define N64_CHRS 0x80410000u       /* stand-in: g_ChrSlots' records */
#define N64_TILE 0x80440000u       /* stand-in: the tile the player's prop stands on */
#define ROM_CODE 0x1000u           /* where that code is in the ROM */
#define N64_PROP_SIZE 0x34u
#define N64_CHR_SIZE 0x1DCu
#define N64_CHRS_MOST 256u

/* Rows. V: values at an address. A: an array's member, one per record. */
#define VALUE(base, address, object, elements) \
    { (address) - (base), (elements), 0, sizeof((object)[0]), PORT_RA_VALUE, 0, (object), 0, 0, NULL }
#define ONE(base, address, object) \
    { (address) - (base), 1, 0, sizeof(object), PORT_RA_VALUE, 0, &(object), 0, 0, NULL }
#define COLUMN(base, address, array, member, elements, n64_step) \
    { (address) - (base), (elements), (n64_step), sizeof((array)[0].member), PORT_RA_VALUE, 0, &(array)[0].member, 0, \
      sizeof((array)[0]), NULL }
#define POINTER(base, address, object, region) \
    { (address) - (base), 1, 0, 4, PORT_RA_POINTER, (region), &(object), 0, sizeof(void *), NULL }
#define MEMBER(type, n64_offset, member, elements, element_bytes) \
    { (n64_offset), (elements), 0, (element_bytes), PORT_RA_VALUE, 0, NULL, offsetof(type, member), 0, NULL }
#define MEMBER_POINTER(type, n64_offset, member, region) \
    { (n64_offset), 1, 0, 4, PORT_RA_POINTER, (region), NULL, offsetof(type, member), sizeof(void *), NULL }
#define COUNT(fields) (sizeof(fields) / sizeof((fields)[0]))

/* The widths the rows above take from the host's types are the console's. */
_Static_assert(sizeof(current_menu) == 4 && sizeof(selected_difficulty) == 4 && sizeof(objectiveStatuses[0]) == 4 &&
               sizeof(g_PlayerInvincible) == 4, "an enum or bool the map reads is not 4 bytes");
_Static_assert(sizeof(struct game_options) == 12 && sizeof(struct player_data) == 0x70,
               "a record the map steps through has another size than the console's");
_Static_assert(CHEAT_MAX >= 0x50 && CHEAT_INVALID + 1 >= 0x4C && MAX_PROPS >= 600 && MAXROOMCOUNT == 150,
               "an array the map reads is shorter than the console's");
#if !IS_64_BIT
/* A 32-bit build keeps the console's layout: a member that moves there has
 * moved in the map too, and the row for it is wrong. */
_Static_assert(offsetof(struct player, crouchpos) == 0x9C && offsetof(struct player, prop) == 0xA8 &&
               offsetof(struct player, bonddead) == 0xD8 && offsetof(struct player, bondhealth) == 0xDC &&
               offsetof(struct player, hands[0].field_8EC) == 0x8EC && offsetof(struct player, gunsightmode) == 0x1128 &&
               offsetof(struct player, swayoffset0) == 0x1278, "struct player no longer has the console's layout");
_Static_assert(sizeof(ChrRecord) == N64_CHR_SIZE && offsetof(ChrRecord, damage) == 0xFC &&
               sizeof(PropRecord) == N64_PROP_SIZE && offsetof(PropRecord, pos) == 0x8 &&
               offsetof(PropRecord, stan) == 0x14 && offsetof(PropRecord, child) == 0x20,
               "a guard or prop record no longer has the console's layout");
_Static_assert(offsetof(struct VideoSettings_s, usezbuf) == 0x24 && sizeof(struct VideoSettings_s) == 0x2C &&
               sizeof(s_room_info) == 0x50 && offsetof(s_room_info, portal_visit_count) == 0x3,
               "a video or room record no longer has the console's layout");
#endif

/* ---- the console's own memory, from the ROM -------------------------------- */

/* The code the ROM starts with, which the console copies to N64_CODE and
 * never changes; the game's data begins where it ends. */
static int raCodeByte(uint32_t offset, uint8_t *out)
{
    u32 size = 0;
    const u8 *rom = romdataRom(&size);

    if (rom == NULL || ROM_CODE + offset >= size) {
        return 0;
    }
    *out = rom[ROM_CODE + offset];
    return 1;
}

/* The four exception vectors, 0x80 bytes apart from address 0: each starts
 * with the same four instructions, which the system library copies there
 * from its own code as it starts, and nothing writes the rest. The
 * instructions are found in the ROM once: load the handler's address into
 * k0 (lui, addiu), jump to it (jr k0), and a nop. */
static int raVectorByte(uint32_t offset, uint8_t *out)
{
    static int sFound; /* 0 not looked for, -1 not there, else the ROM offset */
    u32 size = 0;
    const u8 *rom = romdataRom(&size);
    u32 at;

    if (rom == NULL) {
        return 0;
    }
    if (sFound == 0) {
        sFound = -1;
        for (at = ROM_CODE; at + 16 <= size && at < ROM_CODE + (N64_DATA - N64_CODE); at += 4) {
            if (rom[at] == 0x3C && rom[at + 1] == 0x1A && rom[at + 4] == 0x27 && rom[at + 5] == 0x5A && rom[at + 8] == 0x03 &&
                rom[at + 9] == 0x40 && rom[at + 10] == 0x00 && rom[at + 11] == 0x08 && rom[at + 12] == 0x00 &&
                rom[at + 13] == 0x00 && rom[at + 14] == 0x00 && rom[at + 15] == 0x00) {
                sFound = (int) at;
                break;
            }
        }
    }
    if (sFound < 0) {
        return 0;
    }
    *out = offset % 0x80 < 16 ? rom[(u32) sFound + offset % 0x80] : 0;
    return 1;
}

/* ---- where the records are -------------------------------------------------- */

static const void *raProps(uint32_t *count)
{
    *count = 600; /* the console's; the port's array is longer, for what the fork adds */
    return g_Props;
}

static const void *raPlayerData(uint32_t *count)
{
    *count = 4;
    return g_playerPlayerData;
}

static const void *raPlayer(uint32_t *count)
{
    *count = 1;
    return g_CurrentPlayer;
}

static const void *raChrs(uint32_t *count)
{
    *count = g_ChrSlots != NULL && g_NumChrSlots > 0 ? (uint32_t) g_NumChrSlots : 0;
    return g_ChrSlots;
}

static const void *raTile(uint32_t *count)
{
    *count = 1;
    return g_CurrentPlayer != NULL && g_CurrentPlayer->prop != NULL ? g_CurrentPlayer->prop->stan : NULL;
}

/* A tile's first word on the console: its id in the top 24 bits and its
 * room in the low 8. The host packs the two the other way round. */
static uint32_t raTileWord(const void *record)
{
    const StandTile *tile = (const StandTile *) record;

    return ((uint32_t) tile->id << 8) | (uint32_t) tile->room;
}

/* ---- the rows ---------------------------------------------------------------- */

static const PortRaField sData[] = {
    ONE(N64_DATA, 0x80023294u, g_ViDataArray[1].usezbuf),
    ONE(N64_DATA, 0x8002A8C0u, current_menu),
    ONE(N64_DATA, 0x8002A8D4u, tab_next_selected),
    ONE(N64_DATA, 0x8002A8F8u, briefingpage),
    ONE(N64_DATA, 0x8002A8FCu, selected_difficulty),
    ONE(N64_DATA, 0x8002A9A0u, slider_007_mode_reaction),
    ONE(N64_DATA, 0x8002A9A4u, slider_007_mode_health),
    ONE(N64_DATA, 0x8002A9A8u, slider_007_mode_damage),
    ONE(N64_DATA, 0x8002A9ACu, slider_007_mode_accuracy),
    POINTER(N64_DATA, 0x8002CC64u, g_ChrSlots, REGION_CHRS),
    ONE(N64_DATA, 0x80030AF0u, clock_time),
    ONE(N64_DATA, 0x80036448u, g_PlayerIsInTank),
    ONE(N64_DATA, 0x800364B4u, g_PlayerInvincible),
    COLUMN(N64_DATA, 0x80040A84u, game_options_entries, current_value, 8, 12),
    COLUMN(N64_DATA, 0x80041417u, g_BgRoomInfo, portal_visit_count, 150, 0x50),
    VALUE(N64_DATA, 0x800448A8u, g_BgStack, 20),
    VALUE(N64_DATA, 0x800696A0u, g_CheatActivated, 0x50),
};

static const PortRaField sProp[] = {
    MEMBER(PropRecord, 0x00, type, 1, 1),
    MEMBER(PropRecord, 0x01, flags, 1, 1),
    MEMBER(PropRecord, 0x02, timetoregen, 1, 2),
    MEMBER(PropRecord, 0x08, pos, 3, 4),
    MEMBER_POINTER(PropRecord, 0x14, stan, REGION_TILE),
    MEMBER_POINTER(PropRecord, 0x1C, parent, REGION_PROPS),
    MEMBER_POINTER(PropRecord, 0x20, child, REGION_PROPS),
    MEMBER_POINTER(PropRecord, 0x24, prev, REGION_PROPS),
    MEMBER_POINTER(PropRecord, 0x28, next, REGION_PROPS),
};

static const PortRaField sBss[] = {
    VALUE(N64_PROPS_END, 0x80075D58u, objectiveStatuses, OBJECTIVES_MAX),
    ONE(N64_PROPS_END, 0x80079A20u, mission_timer),
    VALUE(N64_PROPS_END, 0x80079E30u, g_CheatPlayerTextRelated, 0x4C),
};

static const PortRaField sPlayerData[] = {
    MEMBER(struct player_data, 0x00, shot_count, 7, 4),
    MEMBER(struct player_data, 0x1C, kill_count, 1, 4),
    MEMBER(struct player_data, 0x6C, killed_civilians, 1, 4),
};

static const PortRaField sBssEnd[] = {
    POINTER(N64_BSS_END, 0x8007A0B0u, g_CurrentPlayer, REGION_PLAYER),
    ONE(N64_BSS_END, 0x8007A0F2u, word_CODE_bss_8007A0F2),
};

static const PortRaField sPlayer[] = {
    MEMBER(struct player, 0x009C, crouchpos, 1, 4),
    MEMBER_POINTER(struct player, 0x00A8, prop, REGION_PROPS),
    MEMBER(struct player, 0x00D8, bonddead, 1, 4),
    MEMBER(struct player, 0x00DC, bondhealth, 1, 4),
    MEMBER(struct player, 0x00E0, bondarmour, 1, 4),
    MEMBER(struct player, 0x08EC, hands[0].field_8EC, 16, 4),
    MEMBER(struct player, 0x1128, gunsightmode, 1, 4),
    MEMBER(struct player, 0x1278, swayoffset0, 1, 4),
};

static const PortRaField sChr[] = {
    MEMBER(ChrRecord, 0x00, chrnum, 1, 2),
    MEMBER(ChrRecord, 0xFC, damage, 1, 4),
};

static const PortRaField sTile[] = {
    { 0, 1, 0, 4, PORT_RA_WORD, 0, NULL, 0, 0, raTileWord },
};

static const PortRaRegion sRegions[] = {
    [REGION_VECTORS] = { "exception vectors", 0x80000000u, 0x200, 0, 0, NULL, raVectorByte, NULL, 0 },
    [REGION_CODE] = { "boot and library code", N64_CODE, N64_DATA - N64_CODE, 0, 0, NULL, raCodeByte, NULL, 0 },
    [REGION_DATA] = { "data and bss", N64_DATA, N64_PROPS - N64_DATA, 0, 0, NULL, NULL, sData, COUNT(sData) },
    [REGION_PROPS] = { "g_Props", N64_PROPS, N64_PROPS_END - N64_PROPS, N64_PROP_SIZE, sizeof(PropRecord), raProps, NULL,
                       sProp, COUNT(sProp) },
    [REGION_BSS] = { "bss", N64_PROPS_END, N64_PLAYER_DATA - N64_PROPS_END, 0, 0, NULL, NULL, sBss, COUNT(sBss) },
    [REGION_PLAYER_DATA] = { "g_playerPlayerData", N64_PLAYER_DATA, N64_BSS_END - N64_PLAYER_DATA, 0x70,
                             sizeof(struct player_data), raPlayerData, NULL, sPlayerData, COUNT(sPlayerData) },
    [REGION_BSS_END] = { "bss", N64_BSS_END, 0x44, 0, 0, NULL, NULL, sBssEnd, COUNT(sBssEnd) },
    [REGION_PLAYER] = { "the player (stand-in)", N64_PLAYER, 0x2A80, 0, 0, raPlayer, NULL, sPlayer, COUNT(sPlayer) },
    [REGION_CHRS] = { "g_ChrSlots (stand-in)", N64_CHRS, N64_CHRS_MOST * N64_CHR_SIZE, N64_CHR_SIZE, sizeof(ChrRecord),
                      raChrs, NULL, sChr, COUNT(sChr) },
    [REGION_TILE] = { "the player's tile (stand-in)", N64_TILE, 8, 0, 0, raTile, NULL, sTile, COUNT(sTile) },
};

static const PortRaMap sMap = { sRegions, COUNT(sRegions) };

const PortRaMap *portRaMemmap(void)
{
    return &sMap;
}
