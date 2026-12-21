/* The RetroAchievements memory view (FORK-136, RA-002) over a made-up map:
 * port_ra_memory.c with no game and no rcheevos. Run by test_ra_memory.sh
 * at each pointer width. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "port_ra_memory.h"

static int sFailures;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            sFailures++; \
        } \
    } while (0)

typedef struct Thing { /* a record the host lays out its own way */
    void *owner;
    uint16_t number;
    float weight;
    struct Thing *next;
    uint32_t packed; /* low 24 bits an id, top 8 a room, as the host packs a tile */
} Thing;

enum { REGION_CODE, REGION_FIXED, REGION_THINGS, REGION_ONE, REGION_MOVER, REGION_LEVEL, REGION_COUNT };

static uint32_t sWord = 0x11223344u;
static uint16_t sHalf = 0xA1B2u;
static uint8_t sBytes[4] = { 1, 2, 3, 4 };
static float sFloat = 1.0f; /* 0x3F800000 */
static Thing *sThingPointer;
static Thing sThings[3];
static uint32_t sThingCount = 3;
static Thing *sOne;
static struct Pair { uint32_t value; uint32_t other; } sPairs[3] = { { 10, 0 }, { 20, 0 }, { 30, 0 } };

static const void *locateThings(uint32_t *count)
{
    *count = sThingCount;
    return sThingCount != 0 ? sThings : NULL;
}

static const void *locateOne(uint32_t *count)
{
    *count = 1;
    return sOne;
}

static uint32_t thingWord(const void *record)
{
    const Thing *thing = (const Thing *) record;

    return (thing->packed << 8) | (thing->packed >> 24);
}

/* A host pointer with no N64 form: a word that says only whether it is set. */
static const void *sSwitch;

static uint32_t switchWord(const void *record)
{
    return *(const void *const *) record != NULL ? 0x802F0000u : 0;
}

static int codeByte(uint32_t offset, uint8_t *out)
{
    if (offset >= 8) {
        return 0;
    }
    *out = (uint8_t) (0xC0 + offset);
    return 1;
}

#define FIXED 0x80001000u
static const PortRaField sFixed[] = {
    { 0x00, 1, 0, 4, PORT_RA_VALUE, 0, &sWord, 0, 0, NULL },
    { 0x06, 1, 0, 2, PORT_RA_VALUE, 0, &sHalf, 0, 0, NULL },
    { 0x08, 4, 0, 1, PORT_RA_VALUE, 0, sBytes, 0, 0, NULL },
    { 0x0C, 1, 0, 4, PORT_RA_VALUE, 0, &sFloat, 0, 0, NULL },
    { 0x10, 1, 0, 4, PORT_RA_POINTER, REGION_THINGS, &sThingPointer, 0, sizeof(void *), NULL },
    { 0x14, 1, 0, 4, PORT_RA_POINTER, REGION_ONE, &sOne, 0, sizeof(void *), NULL },
    { 0x18, 1, 0, 4, PORT_RA_WORD, 0, &sSwitch, 0, 0, switchWord },
    { 0x20, 3, 0x10, 4, PORT_RA_VALUE, 0, &sPairs[0].value, 0, sizeof(sPairs[0]), NULL }, /* a column */
};
static const PortRaField sThing[] = {
    { 0x02, 1, 0, 2, PORT_RA_VALUE, 0, NULL, offsetof(Thing, number), 0, NULL },
    { 0x04, 1, 0, 4, PORT_RA_VALUE, 0, NULL, offsetof(Thing, weight), 0, NULL },
    { 0x08, 1, 0, 4, PORT_RA_POINTER, REGION_THINGS, NULL, offsetof(Thing, next), sizeof(void *), NULL },
    { 0x0C, 1, 0, 4, PORT_RA_WORD, 0, NULL, 0, 0, thingWord },
};
/* A record that is at a different place from one level to the next, and
 * one that is there in one level only. */
typedef struct Mover {
    uint16_t ammo;
    uint32_t health;
} Mover;
static Mover sMover = { 0x0A0B, 0x01020304u };
static const Mover *sMoverNow = &sMover;
static int sMoverPlace = 1;
static const Mover *sLevelNow;

static const void *locateMover(uint32_t *count)
{
    *count = 1;
    return sMoverNow;
}

static int moverPlaced(void)
{
    return sMoverPlace;
}

static const void *locateLevel(uint32_t *count)
{
    *count = 1;
    return sLevelNow;
}

#define MOVER 0x80600000u
#define LEVEL 0x80700000u
static const uint32_t sMoverPlaces[] = { 0x000, 0x030, 0x100 }; /* the first two overlap */
static const PortRaField sMoverFields[] = {
    { 0x10, 1, 0, 4, PORT_RA_VALUE, 0, NULL, offsetof(Mover, health), 0, NULL },
    { 0x24, 1, 0, 2, PORT_RA_VALUE, 0, NULL, offsetof(Mover, ammo), 0, NULL },
};

static const PortRaRegion sRegions[] = {
    [REGION_CODE] = { .name = "code", .n64 = 0x80000400u, .size = 0x100, .byte = codeByte },
    [REGION_FIXED] = { .name = "fixed", .n64 = FIXED, .size = 0x100, .fields = sFixed, .num_fields = 8 },
    [REGION_THINGS] = { .name = "things", .n64 = 0x80400000u, .size = 4 * 0x10, .stride = 0x10,
                        .host_stride = sizeof(Thing), .locate = locateThings, .fields = sThing, .num_fields = 4 },
    [REGION_ONE] = { .name = "one", .n64 = 0x80500000u, .size = 0x10, .locate = locateOne, .fields = sThing,
                     .num_fields = 4 },
    [REGION_MOVER] = { .name = "mover", .n64 = MOVER, .size = 0x200, .stride = 0x40, .locate = locateMover,
                       .fields = sMoverFields, .num_fields = 2, .places = sMoverPlaces, .num_places = 3,
                       .placed = moverPlaced, .absent = PORT_RA_ABSENT_ZERO },
    [REGION_LEVEL] = { .name = "level", .n64 = LEVEL, .size = 0x40, .locate = locateLevel, .fields = sMoverFields,
                       .num_fields = 2, .absent = PORT_RA_ABSENT_ZERO },
};
static const PortRaMap sMap = { sRegions, REGION_COUNT };

/* A read of bytes at RetroAchievements' address, as rcheevos puts the bytes together; -1 when not answered. */
static long long read(uint32_t address, uint32_t bytes)
{
    uint8_t buffer[4] = { 0xEE, 0xEE, 0xEE, 0xEE };
    long long value = 0;
    uint32_t i;

    if (portRaRead(&sMap, address, buffer, bytes) != bytes) {
        return -1;
    }
    for (i = 0; i < bytes; i++) {
        value |= (long long) buffer[i] << (8 * i);
    }
    return value;
}

static void values(void)
{
    uint8_t byte = 0;

    /* the console's bytes, most significant first */
    CHECK(portRaN64Byte(&sMap, FIXED, &byte) && byte == 0x11);
    CHECK(portRaN64Byte(&sMap, FIXED + 3, &byte) && byte == 0x44);
    /* RetroAchievements' addresses: a word as it is, a half at the other half's address, a byte turned over */
    CHECK(read(0x001000, 4) == 0x11223344);
    CHECK(read(0x001000, 2) == 0x3344 && read(0x001002, 2) == 0x1122);
    CHECK(read(0x001000, 1) == 0x44 && read(0x001003, 1) == 0x11);
    CHECK(read(0x001004, 2) == 0xA1B2 && read(0x001004, 1) == 0xB2); /* the half at console offset 6 */
    CHECK(read(0x00100B, 1) == 1 && read(0x001008, 1) == 4);         /* bytes keep the console's order */
    CHECK(read(0x00100C, 4) == 0x3F800000 && read(0x00100E, 2) == 0x3F80);
    CHECK(read(0x001020, 4) == 10 && read(0x001030, 4) == 20 && read(0x001040, 4) == 30);
    sWord = 0xCAFE0001u; /* live, not copied */
    CHECK(read(0x001000, 4) == 0xCAFE0001u);
    sWord = 0x11223344u;
    /* a word worked out from fixed storage: given the object its field names */
    CHECK(read(0x001018, 4) == 0);
    sSwitch = &sWord;
    CHECK(read(0x001018, 4) == 0x802F0000u && read(0x00101A, 1) == 0x2F && read(0x00101A, 2) == 0x802F);
    sSwitch = NULL;
    /* a region answered by bytes */
    CHECK(portRaN64Byte(&sMap, 0x80000402u, &byte) && byte == 0xC2);
    CHECK(read(0x000400, 4) == 0xC0C1C2C3 && read(0x000408, 1) == -1);
}

static void unanswered(void)
{
    CHECK(read(0x001004, 1) == 0xB2 && read(0x001006, 1) == -1); /* console offset 4 and 5 are not in the map */
    CHECK(read(0x001004, 4) == -1);                              /* never in part */
    CHECK(read(0x001024, 4) == -1 && read(0x001050, 4) == -1);   /* beside a column, and past its last element */
    CHECK(read(0x000000, 1) == -1 && read(0x002000, 4) == -1 && read(0x7FFFFC, 4) == -1);
}

static void pointers(void)
{
    sThings[1].number = 0x0102;
    sThings[1].weight = 1.0f;
    sThings[1].next = &sThings[2];
    sThings[1].packed = 0x21ABCDEFu; /* id 0xABCDEF, room 0x21 */
    sThings[2].number = 7;
    sThings[2].next = NULL;

    sThingPointer = NULL; /* null is address 0, as on the console */
    CHECK(read(0x001010, 4) == 0 && read(0x001010, 3) == 0);
    sThingPointer = &sThings[1];
    CHECK(read(0x001010, 4) == 0x80400010u && read(0x001010, 3) == 0x400010);
    /* the record there, by its members, wherever the host put them */
    CHECK(read(0x400010, 2) == 0x0102 && read(0x400014, 4) == 0x3F800000);
    CHECK(read(0x400018, 4) == 0x80400020u && read(0x400020, 2) == 7 && read(0x400028, 4) == 0);
    CHECK(read(0x40001C, 4) == 0xABCDEF21u && read(0x40001C, 1) == 0x21);
    CHECK(read(0x400012, 2) == -1); /* a member the map does not have */
    /* a pointer at nothing the map knows is not answered */
    sThingPointer = (Thing *) ((uint8_t *) &sThings[1] + 1);
    CHECK(read(0x001010, 4) == -1);
    sThingPointer = (Thing *) &sWord;
    CHECK(read(0x001010, 4) == -1);
    /* fewer records now: the record and a pointer to it are gone */
    sThingPointer = &sThings[2];
    sThingCount = 2;
    CHECK(read(0x001010, 4) == -1 && read(0x400020, 2) == -1 && read(0x400010, 2) == 0x0102);
    sThingCount = 0;
    CHECK(read(0x400010, 2) == -1);
    sThingCount = 3;
    /* a region that is one record, wherever it is */
    sOne = NULL;
    CHECK(read(0x001014, 4) == 0 && read(0x500000, 2) == -1);
    sOne = &sThings[1];
    CHECK(read(0x001014, 4) == 0x80500000u && read(0x500000, 2) == 0x0102 && read(0x50000C, 1) == 0x21);
}

/* A record that is not there now. rcheevos gives up on an achievement the
 * first time one of its fixed addresses is not answered, so a map may have
 * such a record's fields read 0; what no field covers is never answered. */
static void absent(void)
{
    static const uint32_t clashing[] = { 0x000, 0x014, 0x100 };
    PortRaRegion regions[REGION_COUNT];
    PortRaMap map = { regions, REGION_COUNT };
    uint8_t byte = 0xEE;

    /* the record at its second place: its members there, by RetroAchievements' addresses */
    sMoverPlace = 1;
    CHECK(read(0x600040, 4) == 0x01020304 && read(0x600056, 2) == 0x0A0B && read(0x600043, 1) == 0x01);
    /* the same members where the record is in another level read 0, whole or by the byte */
    CHECK(read(0x600010, 4) == 0 && read(0x600026, 2) == 0 && read(0x600110, 4) == 0 && read(0x600111, 1) == 0);
    /* what is a member under no place is not answered, in the record or out of it */
    CHECK(read(0x600014, 4) == -1 && read(0x600044, 4) == -1 && read(0x600180, 4) == -1);
    sMoverPlace = 0;
    CHECK(read(0x600010, 4) == 0x01020304 && read(0x600040, 4) == 0 && read(0x600026, 2) == 0x0A0B);
    sMoverPlace = 2;
    CHECK(read(0x600110, 4) == 0x01020304 && read(0x600010, 4) == 0 && read(0x600126, 2) == 0x0A0B);
    /* at no place, at one past the list, or not in memory: every member reads 0 */
    sMoverPlace = -1;
    CHECK(read(0x600010, 4) == 0 && read(0x600040, 4) == 0 && read(0x600110, 4) == 0 && read(0x600014, 4) == -1);
    sMoverPlace = 3;
    CHECK(read(0x600040, 4) == 0 && read(0x600110, 4) == 0);
    sMoverPlace = 1;
    sMoverNow = NULL;
    CHECK(read(0x600040, 4) == 0 && read(0x600056, 2) == 0 && read(0x600044, 4) == -1);
    sMoverNow = &sMover;
    /* a record that one level has and the others do not */
    sLevelNow = NULL;
    CHECK(read(0x700010, 4) == 0 && read(0x700026, 2) == 0 && read(0x700000, 4) == -1);
    sLevelNow = &sMover;
    CHECK(read(0x700010, 4) == 0x01020304 && read(0x700026, 2) == 0x0A0B && read(0x700000, 4) == -1);
    sLevelNow = NULL;
    /* without the map's say, an absent record is not answered: one of an array, a moved one, a missing one */
    memcpy(regions, sRegions, sizeof(regions));
    regions[REGION_MOVER].absent = PORT_RA_ABSENT_FAILS;
    regions[REGION_LEVEL].absent = PORT_RA_ABSENT_FAILS;
    CHECK(portRaMapCheck(&map) == NULL);
    CHECK(portRaN64Byte(&map, MOVER + 0x40, &byte) == 1 && byte == 0x01);
    CHECK(portRaN64Byte(&map, MOVER + 0x10, &byte) == 0 && portRaN64Byte(&map, LEVEL + 0x10, &byte) == 0);
    /* where two places overlap, a member's address at one is a byte of the record at the other: answered as
     * that record's member if the map has it there, and not at all if it has not, since the console holds a
     * real value there. At 0x14 apart, health at the second place lies over the first's ammo and two bytes
     * the map has nothing for. */
    regions[REGION_MOVER].absent = PORT_RA_ABSENT_ZERO;
    regions[REGION_MOVER].places = clashing;
    CHECK(portRaMapCheck(&map) == NULL);
    sMoverPlace = 0;
    CHECK(portRaN64Byte(&map, MOVER + 0x24, &byte) == 1 && byte == 0x0A && portRaN64Byte(&map, MOVER + 0x25, &byte) == 1 &&
          byte == 0x0B);
    CHECK(portRaN64Byte(&map, MOVER + 0x26, &byte) == 0 && portRaN64Byte(&map, MOVER + 0x27, &byte) == 0);
    sMoverPlace = 1;
    CHECK(portRaN64Byte(&map, MOVER + 0x24, &byte) == 1 && byte == 0x01 && portRaN64Byte(&map, MOVER + 0x27, &byte) == 1 &&
          byte == 0x04);
    CHECK(portRaN64Byte(&map, MOVER + 0x10, &byte) == 1 && byte == 0); /* the first place's health: before the record */
    regions[REGION_MOVER].places = sMoverPlaces;
    /* and with it, a record past an array's count reads 0 where it has members */
    regions[REGION_THINGS].absent = PORT_RA_ABSENT_ZERO;
    sThingCount = 1;
    byte = 0xEE;
    CHECK(portRaN64Byte(&map, 0x80400012u, &byte) == 1 && byte == 0);
    CHECK(portRaN64Byte(&map, 0x80400010u, &byte) == 0); /* no member there */
    sThingCount = 3;
}

static void malformed(void)
{
    static const uint32_t unordered[] = { 0x030, 0x000, 0x100 };
    static const uint32_t past[] = { 0x000, 0x030, 0x1D0 };
    PortRaRegion regions[REGION_COUNT];
    PortRaField fields[8];
    PortRaMap map = { regions, REGION_COUNT };

    CHECK(portRaMapCheck(&sMap) == NULL);
    memcpy(regions, sRegions, sizeof(regions));
    regions[REGION_THINGS].n64 = FIXED + 0x80; /* inside the one before */
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_THINGS].n64 = 0x80000000u; /* before it */
    CHECK(portRaMapCheck(&map) != NULL);
    memcpy(regions, sRegions, sizeof(regions));
    memcpy(fields, sFixed, sizeof(fields));
    regions[REGION_FIXED].fields = fields;
    fields[1].width = 3;
    CHECK(portRaMapCheck(&map) != NULL);
    fields[1].width = 2;
    fields[1].offset = 0x02; /* inside the word at 0 */
    CHECK(portRaMapCheck(&map) != NULL);
    fields[1].offset = 0xFF; /* runs past the region */
    CHECK(portRaMapCheck(&map) != NULL);
    fields[1].offset = 0x06;
    fields[4].target = 9;
    CHECK(portRaMapCheck(&map) != NULL);
    fields[4].target = REGION_THINGS;
    fields[0].host = NULL;
    CHECK(portRaMapCheck(&map) != NULL);
    fields[0].host = &sWord;
    fields[6].word = NULL; /* a worked-out word with nothing to work it out */
    CHECK(portRaMapCheck(&map) != NULL);
    fields[6].word = switchWord;
    CHECK(portRaMapCheck(&map) == NULL);
    /* a record with places: in order, inside the region, with a size and a way to say which place */
    regions[REGION_MOVER].places = unordered;
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_MOVER].places = past;
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_MOVER].places = sMoverPlaces;
    regions[REGION_MOVER].stride = 0;
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_MOVER].stride = 0x40;
    regions[REGION_MOVER].placed = NULL;
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_MOVER].placed = moverPlaced;
    CHECK(portRaMapCheck(&map) == NULL);
    /* a pointer may not point into a record with places; an absent answer needs a record that can be absent */
    fields[4].target = REGION_MOVER;
    CHECK(portRaMapCheck(&map) != NULL);
    fields[4].target = REGION_THINGS;
    regions[REGION_FIXED].absent = PORT_RA_ABSENT_ZERO;
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_FIXED].absent = 2;
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_FIXED].absent = PORT_RA_ABSENT_FAILS;
    CHECK(portRaMapCheck(&map) == NULL);
}

int main(void)
{
    values();
    unanswered();
    pointers();
    absent();
    malformed();
    if (sFailures != 0) {
        fprintf(stderr, "test_ra_memory: %d checks failed\n", sFailures);
        return 1;
    }
    return 0;
}
