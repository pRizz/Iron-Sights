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
 * Four things the port cannot hold where the console does:
 *  - A record on the heap (the player, the guards) is wherever the host put
 *    it. Each gets a stand-in address in the expansion memory, which this
 *    game never uses: the pointer to it reads as that address, and a read
 *    there is answered from the record's members by name, so a 64-bit
 *    build, whose records are laid out differently, answers the same.
 *  - Memory below the game's data is the console's own: its exception
 *    vectors and the code the ROM starts with. A set reaches it when it
 *    follows a pointer that is null, and the console answers with what is
 *    there, so this map does too, from the player's ROM.
 *  - The console's level memory starts where its bss ends and each level
 *    fills it in the same order, so a record there is at one address for
 *    the whole of a level, and a set may read it by that address. Two
 *    kinds are placed here as the console places them: the first player's
 *    record, which follows the level's own room memory, and records of four
 *    levels' object files ("the console's level memory" below). In any
 *    other level the console holds something else at those addresses, which
 *    this port cannot know: RA_OTHER_LEVEL says what they read as there.
 *    Any other address in that memory is not covered: the read fails and
 *    rcheevos marks the achievements that need it unsupported.
 *  - The console's threads have their stacks in its memory, and a set may
 *    read a byte of one. What is there is whatever the last function to
 *    reach that depth left, which is no state of the game. One such byte is
 *    answered, with a value that stands for it ("the console's main thread
 *    stack" below). */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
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
#include "game/loadobjectmodel.h"
#include "boss.h"
#include "token.h"
#include "port_ra_memory.h"
#include "romdata.h"

/* Declared in their own files only. */
extern struct VideoSettings_s g_ViDataArray[];
extern s32 g_BgStack[];
extern s16 word_CODE_bss_8007A0F2;
extern struct memallocstring memallocstringtable[];

/* The regions, in address order: a pointer row names its target by these. */
enum {
    REGION_VECTORS,
    REGION_CODE,
    REGION_DATA,
    REGION_PROPS,
    REGION_BSS,
    REGION_PLAYER_DATA,
    REGION_BSS_END,
    REGION_LEVEL_PLAYER,
    REGION_STREETS_JEEP,
    REGION_SILO_DOOR,
    REGION_CONTROL_GUN_1,
    REGION_CONTROL_GUN_2,
    REGION_CONTROL_GUN_3,
    REGION_CONTROL_GUN_4,
    REGION_CONTROL_GUN_5,
    REGION_CONTROL_GUN_6,
    REGION_CONTROL_GUN_7,
    REGION_BUNKER2_DOOR,
    REGION_MAIN_STACK,
    REGION_PLAYER,
    REGION_CHRS,
    REGION_TILE
};

/* What a record of one level reads as in another level, where the console
 * holds whatever that level put there: 0 for its members (owner decision,
 * 2026-12-21). It is one of the two places the map answers with a value the
 * game does not hold; the main thread's stack byte is the other. rcheevos
 * gives up on an achievement for the session at the first read of a fixed
 * address that fails, and the first such read is on the title screen, so a
 * read that failed there would leave every achievement that reads these
 * rows unsupported. PORT_RA_ABSENT_FAILS restores that. */
#define RA_OTHER_LEVEL PORT_RA_ABSENT_ZERO

#define N64_CODE 0x80000400u       /* where the console puts the start of the ROM's code */
#define N64_DATA 0x80020D90u       /* the game's data; its bss follows */
#define N64_PROPS 0x80069C38u      /* g_Props */
#define N64_PROPS_END 0x80071618u  /* 600 records of 0x34 bytes */
#define N64_PLAYER_DATA 0x80079EF0u /* g_playerPlayerData */
#define N64_BSS_END 0x8007A0B0u    /* g_CurrentPlayer and what follows it in bss */
/* Where the console's bss ends and its level memory starts: the ROM's first
 * instructions clear 0x31080 bytes from 0x8005D2E0. */
#define N64_LEVEL_MEMORY 0x8008E360u
#define N64_PLAYER_SIZE 0x2A80u
#define N64_ROOM_MEMORY_MOST (400u * 1024u) /* the largest "-ma" of the game's table, in bytes */
#define N64_PLAYER 0x80400000u     /* stand-in: the record g_CurrentPlayer points at */
#define N64_CHRS 0x80410000u       /* stand-in: g_ChrSlots' records */
#define N64_TILE 0x80440000u       /* stand-in: the tile the player's prop stands on */
/* Stand-in: the sound that plays the alarm. The console keeps its sounds'
 * records in its permanent memory, which ends at 0x802F6000; the owner's
 * reading of the set's note puts the alarm's in the 64K that starts here.
 * Which record it is there is not known, so the pointer reads as this
 * address while the alarm sounds and as 0 while it does not. */
#define N64_SOUNDS 0x802F0000u
#define ROM_CODE 0x1000u           /* where that code is in the ROM */
#define N64_PROP_SIZE 0x34u
#define N64_CHR_SIZE 0x1DCu
#define N64_CHRS_MOST 256u

/* Rows. V: values at an address. A: an array's member, one per record. */
#define VALUE(base, address, object, elements) \
    { (address) - (base), (elements), 0, sizeof((object)[0]), PORT_RA_VALUE, 0, (object), 0, 0, NULL }
#undef ONE /* include/CPPLib.h's ONE(), which bondconstants.h brings in and nothing here uses */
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
_Static_assert(sizeof(struct player) == N64_PLAYER_SIZE && offsetof(struct player, field_488.collision_position) == 0x48C &&
               offsetof(struct player, hands[0].weaponnum) == 0x870 &&
               offsetof(struct player, hands[0].weapon_ammo_in_magazine) == 0x89C &&
               offsetof(struct player, ammoheldarr) == 0x1130 && offsetof(struct player, bondmesscnt) == 0x11DC &&
               offsetof(struct player, equipcuritem) == 0x11F0, "struct player no longer has the console's layout");
_Static_assert(offsetof(ObjectRecord, flags) == 0x08 && sizeof(AutogunRecord) == 0xD8 && sizeof(VehichleRecord) == 0xB0 &&
               sizeof(DoorRecord) == 0x100 && offsetof(DoorRecord, openPosition) == 0xB4 &&
               offsetof(DoorRecord, openedTime) == 0xEC, "an object record no longer has the console's layout");
#endif
_Static_assert(sizeof(((struct player *) 0)->hands[0].weaponnum) == 4 &&
               sizeof(((struct player *) 0)->hands[0].weapon_ammo_in_magazine) == 4 &&
               sizeof(((struct player *) 0)->ammoheldarr) == 30 * 4 && sizeof(((struct player *) 0)->bondmesscnt) == 4 &&
               sizeof(((struct player *) 0)->equipcuritem) == 4 && sizeof(((ObjectRecord *) 0)->flags) == 4 &&
               sizeof(((DoorRecord *) 0)->openPosition) == 4 && sizeof(((DoorRecord *) 0)->openedTime) == 4,
               "a member the map reads as 4 bytes is not");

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

/* ---- the console's level memory ---------------------------------------------- */

/* The console starts each level's memory at N64_LEVEL_MEMORY and fills it in
 * one order, with sizes the level's own settings and files give, so what a
 * level allocates while it loads is at the same address every time. The
 * port's is laid out its own way (its buffers are larger and its files are
 * read differently), so the console's addresses are worked out here instead:
 *
 *   room memory        the level's "-ma" setting, in KB (memallocstringtable)
 *   the first player   0x2A80
 *   display lists      2 x "-mgfx" KB, then vertices, 2 x "-mvtx" KB
 *   textures           "-mt" KB
 *   image table, fonts 0x2400, 0x24B0, 0x3540
 *   background header  the background file up to its second room's points, to 16 bytes
 *   the stan file
 *   vertex store       0x81B0 (0x41A0 in Streets and Depot)
 *   lookup tables      0x400, a table by the level's room count, 0x2000
 *   the object file    whose records are its objects, in the file's order
 *
 * FORK-136 has the sums for the four levels below and how they were checked. */

/* Each "-ma" the game's table has, as the offset its room memory puts the
 * first player's record at, ascending. Filled from the table on first use. */
#define RA_PLACES_MOST 48
static uint32_t sPlayerPlaces[RA_PLACES_MOST];
static uint32_t sNumPlayerPlaces;

static uint32_t raRoomMemoryPlaces(void)
{
    uint32_t count = 0;
    uint32_t i;
    uint32_t at;

    for (i = 0; memallocstringtable[i].id != 0; i++) {
        const char *setting = strstr((const char *) memallocstringtable[i].string, "-ma");
        const uint32_t bytes = setting != NULL ? (uint32_t) strtol(setting + 3, NULL, 0) * 1024u : 0;

        for (at = 0; at < count && sPlayerPlaces[at] < bytes; at++) {
        }
        if (setting == NULL || (at < count && sPlayerPlaces[at] == bytes)) {
            continue;
        }
        if (count == RA_PLACES_MOST) {
            return 0; /* a table this one cannot hold: the map's check then refuses the region */
        }
        memmove(&sPlayerPlaces[at + 1], &sPlayerPlaces[at], (count - at) * sizeof(sPlayerPlaces[0]));
        sPlayerPlaces[at] = bytes;
        count++;
    }
    return count;
}

/* The first player's record, which the console allocates straight after the
 * level's room memory: in a level, on the title screen and in the menus. */
static const void *raFirstPlayer(uint32_t *count)
{
    *count = 1;
    return g_playerPointers[0];
}

/* Which place that is now: the room memory of the level that is loaded, as
 * the level load read it from the same setting. */
static int raFirstPlayerPlace(void)
{
    const char *setting = tokenFind(1, "-ma");
    uint32_t bytes;
    uint32_t i;

    if (setting == NULL) {
        return -1;
    }
    bytes = (uint32_t) strtol(setting, NULL, 0) * 1024u;
    for (i = 0; i < sNumPlayerPlaces; i++) {
        if (sPlayerPlaces[i] == bytes) {
            return (int) i;
        }
    }
    return -1;
}

/* Object number index of the level's object file, while that level is
 * loaded and the object there is of the kind expected; else NULL. */
static const void *raLevelObject(s32 level, s32 index, s32 type, uint32_t file_offset)
{
    PropDefHeaderRecord *object = g_CurrentSetup.propDefs;
    s32 i;

    if (object == NULL || bossGetStageNum() != level) {
        return NULL;
    }
    for (i = 0; i < index && object->type != PROPDEF_END; i++) {
        object = (PropDefHeaderRecord *) (((u32 *) object) + sizepropdef(object));
    }
    if (object->type != type) {
        return NULL;
    }
#if !IS_64_BIT
    /* a 32-bit build keeps the file as the console has it: another ROM's file would have the object elsewhere */
    if ((uint32_t) ((const u8 *) object - (const u8 *) g_ptrStageSetupFile) != file_offset) {
        return NULL;
    }
#else
    (void) file_offset;
#endif
    return object;
}

/* A record of a level's object file: the address the console loads the file
 * at, the record's offset in it, and which object of the file it is. */
#define LEVEL_OBJECT(function, level, index, type, file_offset) \
    static const void *function(uint32_t *count) \
    { \
        *count = 1; \
        return raLevelObject((level), (index), (type), (file_offset)); \
    }
#define N64_SETUP_SILO 0x801BFFA0u
#define N64_SETUP_STREETS 0x801C3AA0u
#define N64_SETUP_CONTROL 0x801CDC30u
#define N64_SETUP_BUNKER2 0x801D57A0u
#define STREETS_JEEP 0x7698u
#define SILO_DOOR 0xB51Cu
#define CONTROL_GUN_1 0x6DB8u
#define CONTROL_GUN_2 0x6EA0u
#define CONTROL_GUN_3 0x6F88u
#define CONTROL_GUN_4 0x7060u
#define CONTROL_GUN_5 0x7138u
#define CONTROL_GUN_6 0x7210u
#define CONTROL_GUN_7 0x72E8u
#define BUNKER2_DOOR 0x573Cu
LEVEL_OBJECT(raStreetsJeep, LEVELID_STREETS, 116, PROPDEF_VEHICHLE, STREETS_JEEP)
LEVEL_OBJECT(raSiloDoor, LEVELID_SILO, 127, PROPDEF_DOOR, SILO_DOOR)
LEVEL_OBJECT(raControlGun1, LEVELID_CONTROL, 62, PROPDEF_AUTOGUN, CONTROL_GUN_1)
LEVEL_OBJECT(raControlGun2, LEVELID_CONTROL, 64, PROPDEF_AUTOGUN, CONTROL_GUN_2)
LEVEL_OBJECT(raControlGun3, LEVELID_CONTROL, 66, PROPDEF_AUTOGUN, CONTROL_GUN_3)
LEVEL_OBJECT(raControlGun4, LEVELID_CONTROL, 67, PROPDEF_AUTOGUN, CONTROL_GUN_4)
LEVEL_OBJECT(raControlGun5, LEVELID_CONTROL, 68, PROPDEF_AUTOGUN, CONTROL_GUN_5)
LEVEL_OBJECT(raControlGun6, LEVELID_CONTROL, 69, PROPDEF_AUTOGUN, CONTROL_GUN_6)
LEVEL_OBJECT(raControlGun7, LEVELID_CONTROL, 70, PROPDEF_AUTOGUN, CONTROL_GUN_7)
LEVEL_OBJECT(raBunker2Door, LEVELID_BUNKER2, 77, PROPDEF_DOOR, BUNKER2_DOOR)

/* ptr_alarm_sfx as the console's word: the game's pointer to the sound that
 * plays the alarm, set while the alarm sounds and cleared by the sound
 * library when the sound ends. The host's record has no N64 address. */
static uint32_t raAlarmSoundWord(const void *record)
{
    (void) record;
    return ptr_alarm_sfx != NULL ? N64_SOUNDS : 0;
}

/* ---- the console's main thread stack ------------------------------------------ */

/* One byte of the console's main thread stack (sp_main, 0x803AB950 to
 * 0x803B3950), 0x5086 bytes below the thread's first frame. The frames that
 * reach that deep are the texture decoders' (texLoad's is 0xFF8 bytes, and
 * the three decoders under it hold 0x2BA8 to 0x30A8 each, by the ROM's own
 * code), so what the console holds there is what a decode left in one of
 * their tables: on the route from the draw path an entry the Huffman
 * decoder writes only for an image of more than 553 colours, on a deeper
 * route, which a level's loads take, another part of a table. The port
 * cannot work that value out: it depends on how deep the console's stack
 * was at each decode and on which texture came last, and the port decodes
 * at other times.
 *
 * So the byte is answered with a value that stands for it (owner decision,
 * 2026-12-21): 0 until a level has been loaded, then 1. It is the second
 * place the map answers with a value the game does not hold. The level is
 * noticed when the byte is read, so a session that starts reading on the
 * title screen, after a level was played, reads 0 until the next level. */
#define N64_MAIN_STACK_BYTE 0x803AE8B2u

static int raMainStackByte(uint32_t offset, uint8_t *out)
{
    static uint8_t sLevelLoaded;

    (void) offset;
    if (bossGetStageNum() != LEVELID_TITLE) {
        sLevelLoaded = 1;
    }
    *out = sLevelLoaded;
    return 1;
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
    { 0x80030AC4u - N64_DATA, 1, 0, 4, PORT_RA_WORD, 0, &ptr_alarm_sfx, 0, 0, raAlarmSoundWord },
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
    MEMBER(struct player, 0x048C, field_488.collision_position, 3, 4),
    MEMBER(struct player, 0x0870, hands[0].weaponnum, 1, 4),
    MEMBER(struct player, 0x089C, hands[0].weapon_ammo_in_magazine, 1, 4),
    MEMBER(struct player, 0x08EC, hands[0].field_8EC, 16, 4),
    MEMBER(struct player, 0x1128, gunsightmode, 1, 4),
    MEMBER(struct player, 0x1130, ammoheldarr, 30, 4),
    MEMBER(struct player, 0x11DC, bondmesscnt, 1, 4),
    MEMBER(struct player, 0x11F0, equipcuritem, 1, 4),
    MEMBER(struct player, 0x1278, swayoffset0, 1, 4),
};

/* An object of a level's file: a drone gun's or a vehicle's record starts as any object's does. */
static const PortRaField sObject[] = {
    MEMBER(ObjectRecord, 0x08, flags, 1, 4),
};

static const PortRaField sDoor[] = {
    MEMBER(ObjectRecord, 0x08, flags, 1, 4),
    MEMBER(DoorRecord, 0xB4, openPosition, 1, 4),
    MEMBER(DoorRecord, 0xEC, openedTime, 1, 4),
};

static const PortRaField sChr[] = {
    MEMBER(ChrRecord, 0x00, chrnum, 1, 2),
    MEMBER(ChrRecord, 0xFC, damage, 1, 4),
};

static const PortRaField sTile[] = {
    { 0, 1, 0, 4, PORT_RA_WORD, 0, NULL, 0, 0, raTileWord },
};

#define OBJECT_REGION(label, setup, file_offset, bytes, function, rows) \
    { .name = (label), .n64 = (setup) + (file_offset), .size = (bytes), .locate = (function), .fields = (rows), \
      .num_fields = COUNT(rows), .absent = RA_OTHER_LEVEL }

#define CONTROL_GUN(n) \
    OBJECT_REGION("Control, drone gun " #n, N64_SETUP_CONTROL, CONTROL_GUN_##n, 0xD8, raControlGun##n, sObject)

/* Not const: the first player's places are counted from the game's table on first use. */
static PortRaRegion sRegions[] = {
    [REGION_VECTORS] = { .name = "exception vectors", .n64 = 0x80000000u, .size = 0x200, .byte = raVectorByte },
    [REGION_CODE] = { .name = "boot and library code", .n64 = N64_CODE, .size = N64_DATA - N64_CODE, .byte = raCodeByte },
    [REGION_DATA] = { .name = "data and bss", .n64 = N64_DATA, .size = N64_PROPS - N64_DATA, .fields = sData,
                      .num_fields = COUNT(sData) },
    [REGION_PROPS] = { .name = "g_Props", .n64 = N64_PROPS, .size = N64_PROPS_END - N64_PROPS, .stride = N64_PROP_SIZE,
                       .host_stride = sizeof(PropRecord), .locate = raProps, .fields = sProp, .num_fields = COUNT(sProp) },
    [REGION_BSS] = { .name = "bss", .n64 = N64_PROPS_END, .size = N64_PLAYER_DATA - N64_PROPS_END, .fields = sBss,
                     .num_fields = COUNT(sBss) },
    [REGION_PLAYER_DATA] = { .name = "g_playerPlayerData", .n64 = N64_PLAYER_DATA, .size = N64_BSS_END - N64_PLAYER_DATA,
                             .stride = 0x70, .host_stride = sizeof(struct player_data), .locate = raPlayerData,
                             .fields = sPlayerData, .num_fields = COUNT(sPlayerData) },
    [REGION_BSS_END] = { .name = "bss", .n64 = N64_BSS_END, .size = 0x44, .fields = sBssEnd, .num_fields = COUNT(sBssEnd) },
    [REGION_LEVEL_PLAYER] = { .name = "the first player, where the level puts it", .n64 = N64_LEVEL_MEMORY,
                              .size = N64_ROOM_MEMORY_MOST + N64_PLAYER_SIZE, .stride = N64_PLAYER_SIZE,
                              .locate = raFirstPlayer, .fields = sPlayer, .num_fields = COUNT(sPlayer),
                              .places = sPlayerPlaces, .num_places = 1, .placed = raFirstPlayerPlace,
                              .absent = RA_OTHER_LEVEL },
    [REGION_STREETS_JEEP] = OBJECT_REGION("Streets, a jeep", N64_SETUP_STREETS, STREETS_JEEP, 0xB0, raStreetsJeep, sObject),
    [REGION_SILO_DOOR] = OBJECT_REGION("Silo, a door", N64_SETUP_SILO, SILO_DOOR, 0x100, raSiloDoor, sDoor),
    [REGION_CONTROL_GUN_1] = CONTROL_GUN(1),
    [REGION_CONTROL_GUN_2] = CONTROL_GUN(2),
    [REGION_CONTROL_GUN_3] = CONTROL_GUN(3),
    [REGION_CONTROL_GUN_4] = CONTROL_GUN(4),
    [REGION_CONTROL_GUN_5] = CONTROL_GUN(5),
    [REGION_CONTROL_GUN_6] = CONTROL_GUN(6),
    [REGION_CONTROL_GUN_7] = CONTROL_GUN(7),
    [REGION_BUNKER2_DOOR] = OBJECT_REGION("Bunker 2, a door", N64_SETUP_BUNKER2, BUNKER2_DOOR, 0x100, raBunker2Door, sDoor),
    [REGION_MAIN_STACK] = { .name = "the main thread's stack, one byte", .n64 = N64_MAIN_STACK_BYTE, .size = 1,
                            .byte = raMainStackByte },
    [REGION_PLAYER] = { .name = "the player (stand-in)", .n64 = N64_PLAYER, .size = N64_PLAYER_SIZE, .locate = raPlayer,
                        .fields = sPlayer, .num_fields = COUNT(sPlayer) },
    [REGION_CHRS] = { .name = "g_ChrSlots (stand-in)", .n64 = N64_CHRS, .size = N64_CHRS_MOST * N64_CHR_SIZE,
                      .stride = N64_CHR_SIZE, .host_stride = sizeof(ChrRecord), .locate = raChrs, .fields = sChr,
                      .num_fields = COUNT(sChr) },
    [REGION_TILE] = { .name = "the player's tile (stand-in)", .n64 = N64_TILE, .size = 8, .locate = raTile, .fields = sTile,
                      .num_fields = COUNT(sTile) },
};

static const PortRaMap sMap = { sRegions, COUNT(sRegions) };

const PortRaMap *portRaMemmap(void)
{
    static int sPlaced;

    if (!sPlaced) {
        sPlaced = 1;
        sNumPlayerPlaces = raRoomMemoryPlaces();
        sRegions[REGION_LEVEL_PLAYER].num_places = sNumPlayerPlaces;
        if (sNumPlayerPlaces == 0) { /* no table, or one too long: refused by the check */
            sRegions[REGION_LEVEL_PLAYER].places = NULL;
            sRegions[REGION_LEVEL_PLAYER].num_places = 1;
        }
    }
    return &sMap;
}
