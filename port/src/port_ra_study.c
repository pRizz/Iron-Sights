/* RetroAchievements study (FORK-136, RA-002): what the loaded set reads, for
 * `ra report`. Built only with -DGE_RA_STUDY=ON, which no release
 * configures.
 *
 * This is the one file that reads rcheevos' internal records (its src
 * folder's headers, not its include folder's): the list of memory
 * references a set's logic shares, each one's size, the chain behind a read
 * through a pointer, and which achievements use which. rc_client's public
 * interface has none of that, and the memory map cannot be written without
 * it. An rcheevos update that changes those records fails this file's
 * compile, which is the signal to look again; the game itself never depends
 * on them. It is compiled as rcheevos is (CMake's ge_ra_study), so that the
 * records have one layout.
 *
 * It writes addresses, sizes and chains: where the set looks, never what it
 * compares or counts. The file it writes to stays on the player's machine. */
#include <stdio.h>
#include <stdlib.h>

#include "rc_client_internal.h"
#include "rcheevos/rc_internal.h"

#include "port_ra_core.h"
#include "port_ra_memory.h"

void portRaStudyWrite(FILE *f, rc_client_t *client);
void portRaStudyPeek(void);
extern void portConLogf(const char *fmt, ...); /* port_console.h's; see port_ra_client.c */

static const char *studySize(uint8_t size)
{
    switch (size) {
    case RC_MEMSIZE_8_BITS: return "8";
    case RC_MEMSIZE_16_BITS: return "16";
    case RC_MEMSIZE_24_BITS: return "24";
    case RC_MEMSIZE_32_BITS: return "32";
    case RC_MEMSIZE_LOW: return "low4";
    case RC_MEMSIZE_HIGH: return "high4";
    case RC_MEMSIZE_BIT_0: return "bit0";
    case RC_MEMSIZE_BIT_1: return "bit1";
    case RC_MEMSIZE_BIT_2: return "bit2";
    case RC_MEMSIZE_BIT_3: return "bit3";
    case RC_MEMSIZE_BIT_4: return "bit4";
    case RC_MEMSIZE_BIT_5: return "bit5";
    case RC_MEMSIZE_BIT_6: return "bit6";
    case RC_MEMSIZE_BIT_7: return "bit7";
    case RC_MEMSIZE_BITCOUNT: return "bitcount";
    case RC_MEMSIZE_16_BITS_BE: return "16be";
    case RC_MEMSIZE_24_BITS_BE: return "24be";
    case RC_MEMSIZE_32_BITS_BE: return "32be";
    case RC_MEMSIZE_FLOAT: return "float";
    case RC_MEMSIZE_MBF32: return "mbf32";
    case RC_MEMSIZE_MBF32_LE: return "mbf32le";
    case RC_MEMSIZE_FLOAT_BE: return "floatbe";
    case RC_MEMSIZE_DOUBLE32: return "double32";
    case RC_MEMSIZE_DOUBLE32_BE: return "double32be";
    default: return "?";
    }
}

/* The bytes a read of size covers. */
static unsigned studyBytes(uint8_t size)
{
    switch (size) {
    case RC_MEMSIZE_16_BITS:
    case RC_MEMSIZE_16_BITS_BE:
        return 2;
    case RC_MEMSIZE_24_BITS:
    case RC_MEMSIZE_24_BITS_BE:
        return 3;
    case RC_MEMSIZE_32_BITS:
    case RC_MEMSIZE_32_BITS_BE:
    case RC_MEMSIZE_FLOAT:
    case RC_MEMSIZE_FLOAT_BE:
    case RC_MEMSIZE_MBF32:
    case RC_MEMSIZE_MBF32_LE:
    case RC_MEMSIZE_DOUBLE32:
    case RC_MEMSIZE_DOUBLE32_BE:
        return 4;
    default:
        return 1;
    }
}

static const char *studyOperator(uint8_t type)
{
    switch (type) {
    case RC_OPERATOR_INDIRECT_READ: return "read-at";
    case RC_OPERATOR_MULT: return "*";
    case RC_OPERATOR_DIV: return "/";
    case RC_OPERATOR_AND: return "&";
    case RC_OPERATOR_XOR: return "^";
    case RC_OPERATOR_MOD: return "%";
    case RC_OPERATOR_ADD: return "+";
    case RC_OPERATOR_SUB: return "-";
    case RC_OPERATOR_SUB_PARENT: return "minus-parent+";
    default: return "?";
    }
}

/* A reference's name in the report: D<n> for one read at a fixed address,
 * M<n> for one worked out from another. Returns 0 when memref is neither. */
static int studyName(const rc_memrefs_t *all, const rc_memref_t *memref, char *out, size_t size)
{
    const rc_memref_list_t *direct;
    const rc_modified_memref_list_t *modified;
    unsigned index = 0;

    for (direct = &all->memrefs; direct != NULL; direct = direct->next) {
        if (memref >= direct->items && memref < direct->items + direct->count) {
            snprintf(out, size, "D%u", index + (unsigned) (memref - direct->items));
            return 1;
        }
        index += direct->count;
    }
    index = 0;
    for (modified = &all->modified_memrefs; modified != NULL; modified = modified->next) {
        const rc_modified_memref_t *item = (const rc_modified_memref_t *) memref;

        if (item >= modified->items && item < modified->items + modified->count) {
            snprintf(out, size, "M%u", index + (unsigned) (item - modified->items));
            return 1;
        }
        index += modified->count;
    }
    snprintf(out, size, "?");
    return 0;
}

static void studyOperand(FILE *f, const rc_memrefs_t *all, const rc_operand_t *operand)
{
    char name[16];

    if (rc_operand_is_memref(operand)) {
        studyName(all, operand->value.memref, name, sizeof(name));
        fprintf(f, "%s:%s", name, studySize(operand->size));
        if (operand->type != RC_OPERAND_ADDRESS) {
            fprintf(f, "(as %u)", (unsigned) operand->type); /* delta, prior, BCD, inverted */
        }
    } else if (operand->type == RC_OPERAND_CONST) {
        fprintf(f, "0x%x", (unsigned) operand->value.num);
    } else if (operand->type == RC_OPERAND_FP) {
        fprintf(f, "%g", operand->value.dbl);
    } else {
        fprintf(f, "(operand %u)", (unsigned) operand->type);
    }
}

/* Whether trigger's logic names memref, or a reference worked out from it. */
static int studyUses(const rc_memrefs_t *all, const rc_trigger_t *trigger, const rc_memref_t *memref)
{
    const rc_modified_memref_list_t *modified;
    uint16_t i;

    if (rc_trigger_contains_memref(trigger, memref)) {
        return 1;
    }
    for (modified = &all->modified_memrefs; modified != NULL; modified = modified->next) {
        for (i = 0; i < modified->count; i++) {
            const rc_modified_memref_t *item = &modified->items[i];
            const int parent = rc_operand_is_memref(&item->parent) && item->parent.value.memref == memref;
            const int modifier = rc_operand_is_memref(&item->modifier) && item->modifier.value.memref == memref;

            /* a chain is finite: each link is worked out from earlier ones */
            if ((parent || modifier) && &item->memref != memref && studyUses(all, trigger, &item->memref)) {
                return 1;
            }
        }
    }
    return 0;
}

static void studyAchievement(FILE *f, const rc_memrefs_t *all, const rc_client_achievement_info_t *achievement)
{
    const rc_memref_list_t *direct;
    const rc_modified_memref_list_t *modified;
    char name[16];
    uint16_t i;

    fprintf(f, "%u:", (unsigned) achievement->public_.id);
    for (direct = &all->memrefs; direct != NULL; direct = direct->next) {
        for (i = 0; i < direct->count; i++) {
            if (studyUses(all, achievement->trigger, &direct->items[i])) {
                studyName(all, &direct->items[i], name, sizeof(name));
                fprintf(f, " %s", name);
            }
        }
    }
    for (modified = &all->modified_memrefs; modified != NULL; modified = modified->next) {
        for (i = 0; i < modified->count; i++) {
            if (studyUses(all, achievement->trigger, &modified->items[i].memref)) {
                studyName(all, &modified->items[i].memref, name, sizeof(name));
                fprintf(f, " %s", name);
            }
        }
    }
    fprintf(f, "\n");
}

void portRaStudyWrite(FILE *f, rc_client_t *client)
{
    const rc_client_game_info_t *game = client->game;
    const rc_memrefs_t *all = game != NULL ? game->runtime.memrefs : NULL;
    const rc_memref_list_t *direct;
    const rc_modified_memref_list_t *modified;
    const rc_client_subset_info_t *subset;
    unsigned index = 0;
    uint16_t i;
    uint32_t a;

    if (all == NULL) {
        return;
    }
    fprintf(f, "\n[references]  D<n> RetroAchievements' address, size, the N64 address read\n");
    for (direct = &all->memrefs; direct != NULL; direct = direct->next) {
        for (i = 0; i < direct->count; i++, index++) {
            const rc_memref_t *memref = &direct->items[i];

            fprintf(f, "D%u 0x%06x %s 0x%08x\n", index, (unsigned) memref->address, studySize(memref->value.size),
                    portRaN64Address(memref->address, studyBytes(memref->value.size)));
        }
    }
    fprintf(f, "\n[worked-out references]  M<n> = parent, how, modifier -> the size read\n");
    index = 0;
    for (modified = &all->modified_memrefs; modified != NULL; modified = modified->next) {
        for (i = 0; i < modified->count; i++, index++) {
            const rc_modified_memref_t *item = &modified->items[i];

            fprintf(f, "M%u = ", index);
            studyOperand(f, all, &item->parent);
            fprintf(f, " %s ", studyOperator(item->modifier_type));
            studyOperand(f, all, &item->modifier);
            fprintf(f, " -> %s\n", studySize(item->memref.value.size));
        }
    }
    fprintf(f, "\n[achievement references]  id: every reference its logic reads, through any chain\n");
    for (subset = game->subsets; subset != NULL; subset = subset->next) {
        for (a = 0; a < subset->public_.num_achievements; a++) {
            studyAchievement(f, all, &subset->achievements[a]);
        }
    }
    fprintf(f, "\n[descriptions]  id: what the player is told to do, which names the level a reference is for\n");
    for (subset = game->subsets; subset != NULL; subset = subset->next) {
        for (a = 0; a < subset->public_.num_achievements; a++) {
            const rc_client_achievement_t *item = &subset->achievements[a].public_;

            fprintf(f, "%u: %s\n", item->id, item->description != NULL ? item->description : "");
        }
    }
}

/* GE_RA_STUDY_PEEK="<address>:<bytes>,..." (RetroAchievements' addresses, in
 * hex) logs once a second what the memory map answers for each, in any run
 * of a study build: it needs no login and reaches nothing. It is how a row
 * of the map is checked against the game in a known state. */
void portRaStudyPeek(void)
{
    static int sFrame;
    const char *list = getenv("GE_RA_STUDY_PEEK");
    const PortRaMap *map = portRaMemmap();

    if (sFrame == 0) {
        /* GE_RA_STUDY_ABSENT=<0 to 255>: a record of another level, which reads as zeros, reads as
         * this byte instead for the run. Run a mission both ways: an achievement whose state differs
         * rests on that answer, and one whose state is the same does not. Looked at before the
         * first frame of the set's logic. */
        const char *absent = getenv("GE_RA_STUDY_ABSENT");

        if (absent != NULL && absent[0] != '\0') {
            const uint8_t value = (uint8_t) strtoul(absent, NULL, 0);

            portRaStudyAbsentByte(value);
            portConLogf("ge: ra: study: records of another level read as 0x%02x\n", (unsigned) value);
        }
    }
    if (list == NULL || list[0] == '\0' || ++sFrame % 60 != 0) {
        return;
    }
    while (*list != '\0') {
        char *end = NULL;
        const uint32_t address = (uint32_t) strtoul(list, &end, 16);
        const uint32_t bytes = *end == ':' ? (uint32_t) strtoul(end + 1, &end, 10) : 1;
        uint8_t buffer[4] = { 0, 0, 0, 0 };

        if (bytes >= 1 && bytes <= 4 && portRaMapCheck(map) == NULL && portRaRead(map, address, buffer, bytes) == bytes) {
            portConLogf("ge: ra: peek %d 0x%06x %u = 0x%02x%02x%02x%02x\n", sFrame, (unsigned) address, (unsigned) bytes,
                        buffer[3], buffer[2], buffer[1], buffer[0]);
        } else {
            portConLogf("ge: ra: peek %d 0x%06x %u = not answered\n", sFrame, (unsigned) address, (unsigned) bytes);
        }
        list = *end == ',' ? end + 1 : "";
    }
}
