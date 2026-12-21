/* RetroAchievements: what the loaded set read that this build could not
 * answer, and `ra report`'s file (FORK-136, RA-002; port_ra_report.h).
 * Compiled as port_ra_client.c is, beside rcheevos. */
#include <stdio.h>
#include <string.h>

#include "port_ra.h"
#include "port_ra_core.h"
#include "port_ra_report.h"

#include "rc_client.h"

extern void portConPrintf(int showmsg, const char *fmt, ...); /* port_console.h's; see port_ra_client.c */

/* Each address the loaded set read that this build could not
 * answer, with the sizes asked for. rcheevos reads every address once as it
 * loads a set and never again once a read fails, so this costs play nothing.
 * `ra report` writes the list to a file on the player's machine; it names
 * what RetroAchievements' set reads, so it is never logged or sent. */
#define RA_MAX_UNANSWERED 4096

typedef struct RaUnanswered {
    uint32_t address; /* RetroAchievements' address: the console's RAM from 0 */
    uint8_t sizes;    /* bit n-1 set: a read of n bytes (1 to 8) */
} RaUnanswered;

static RaUnanswered sUnanswered[RA_MAX_UNANSWERED];
static int sUnansweredCount;
static int sUnansweredLost; /* reads the table had no room for */

void portRaReportNote(uint32_t address, uint32_t num_bytes)
{
    const uint8_t bit = (uint8_t) (1u << ((num_bytes >= 1 && num_bytes <= 8 ? num_bytes : 8) - 1));
    int low = 0, high = sUnansweredCount;

    while (low < high) { /* the first entry not below address */
        const int mid = (low + high) / 2;

        if (sUnanswered[mid].address < address) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    if (low < sUnansweredCount && sUnanswered[low].address == address) {
        sUnanswered[low].sizes |= bit;
        return;
    }
    if (sUnansweredCount == RA_MAX_UNANSWERED) {
        sUnansweredLost++;
        return;
    }
    memmove(&sUnanswered[low + 1], &sUnanswered[low], (size_t) (sUnansweredCount - low) * sizeof(sUnanswered[0]));
    sUnanswered[low].address = address;
    sUnanswered[low].sizes = bit;
    sUnansweredCount++;
}

void portRaReportReset(void)
{
    sUnansweredCount = 0;
    sUnansweredLost = 0;
}

/* The loaded set's achievements, each with whether this build can evaluate
 * it, and every address read without an answer. */
void portRaReportWrite(rc_client_t *client, const char *user_agent, const char *rom_hash)
{
    const rc_client_game_t *game = rc_client_get_game_info(client);
    rc_client_achievement_list_t *list;
    rc_client_user_game_summary_t summary;
    const char *path;
    FILE *f;
    uint32_t b, a;
    int i, n;

    if (game == NULL) {
        portConPrintf(0, "ra: no game loaded, so nothing to report\n");
        return;
    }
    path = portRaReportPath();
    f = fopen(path, "wb");
    if (f == NULL) {
        portConPrintf(0, "ra: the report could not be written\n");
        return;
    }
    memset(&summary, 0, sizeof(summary));
    rc_client_get_user_game_summary(client, &summary);
    fprintf(f, "# RetroAchievements coverage of this build. Local only: it lists what\n");
    fprintf(f, "# RetroAchievements' set reads, so do not commit, post or share it.\n");
    fprintf(f, "client: %s\n", user_agent);
    fprintf(f, "game: %u \"%s\" hash %s\n", game->id, game->title, rom_hash);
    fprintf(f, "achievements: %u, unsupported: %u\n", summary.num_core_achievements, summary.num_unsupported_achievements);
    fprintf(f, "\n[achievements]  id, points, supported or unsupported, title\n");
    list = rc_client_create_achievement_list(client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE,
                                             RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    for (b = 0; list != NULL && b < list->num_buckets; b++) {
        for (a = 0; a < list->buckets[b].num_achievements; a++) {
            const rc_client_achievement_t *item = list->buckets[b].achievements[a];

            fprintf(f, "%u, %u, %s, %s\n", item->id, item->points,
                    item->state == RC_CLIENT_ACHIEVEMENT_STATE_DISABLED ? "unsupported" : "supported", item->title);
        }
    }
    if (list != NULL) {
        rc_client_destroy_achievement_list(list);
    }
    fprintf(f, "\n[unanswered reads]  %d addresses%s\n", sUnansweredCount, sUnansweredLost > 0 ? " (more were not kept)" : "");
    fprintf(f, "# RetroAchievements' address, then for each size read: bytes -> the N64 address read\n");
    for (i = 0; i < sUnansweredCount; i++) {
        fprintf(f, "0x%06x", (unsigned) sUnanswered[i].address);
        for (n = 1; n <= 8; n++) {
            if (sUnanswered[i].sizes & (1u << (n - 1))) {
                fprintf(f, "  %d -> 0x%08x", n, portRaN64Address(sUnanswered[i].address, (unsigned) n));
            }
        }
        fprintf(f, "\n");
    }
#ifdef GE_RA_STUDY
    {   /* a study build adds every reference, its size and chain, and each achievement's (port_ra_study.c) */
        extern void portRaStudyWrite(FILE *file, rc_client_t *client);
        portRaStudyWrite(f, client);
    }
#endif
    if (fclose(f) != 0) {
        portConPrintf(0, "ra: the report could not be written\n");
        return;
    }
    portConPrintf(0, "ra: %u achievements, %u unsupported, %d addresses read without an answer\n",
                  summary.num_core_achievements, summary.num_unsupported_achievements, sUnansweredCount);
    portConPrintf(0, "ra: written to %s (keep it on this machine)\n", path);
}
