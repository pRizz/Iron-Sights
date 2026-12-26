/* RetroAchievements badges: fetched once, kept as files, decoded at a load
 * (port_ra_badges.h, FORK-136, RA-004). Compiled as port_ra_client.c is,
 * beside rcheevos and without the game's headers. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "port_http_async.h"
#include "port_ra_badges.h"
#include "port_ra_client.h"
#include "port_ra_game.h"
#include "port_ra_levels.h"
#include "port_ra_play.h"
#include "port_ra_toast.h"

extern void portConLogf(const char *fmt, ...);
extern const char *portRootPath(const char *name);

#define BADGE_DIR "Data/RetroAchievements/Badges"
#define BADGE_NAME PORT_RA_BADGE_NAME
#define BADGE_TRIES 2

enum {
    BADGE_UNSEEN,   /* its file has not been looked for yet */
    BADGE_WANTED,   /* no file: to be fetched */
    BADGE_FETCHING,
    BADGE_FETCHED,  /* its bytes are held until a load writes and decodes them */
    BADGE_FILED,    /* its file is there, to be decoded */
    BADGE_READY,
    BADGE_FAILED    /* no picture: it is left out wherever it would be drawn */
};

typedef struct Badge {
    unsigned id;
    char name[BADGE_NAME];
    unsigned levels;      /* the missions its description names (portRaLevelsNamed) */
    unsigned char state;
    unsigned char tries;
    unsigned char *bytes; /* BADGE_FETCHED: the PNG as it came */
    size_t size;
} Badge;

static Badge sBadges[PORT_RA_BADGES];
static int sCount;
static int sSettled = 1; /* every badge is ready or failed: a tick has nothing to do */
static int sOut;         /* fetches out */
static unsigned sSet;    /* grows with each set loaded: an answer for an older one is dropped */
static char sUserAgent[256];

/* ---- files ------------------------------------------------------------------ */

static const char *raTestHost(void)
{
#ifdef GE_RA_TEST
    static const char local[] = "http://127.0.0.1:";
    const char *host = getenv("GE_RA_TEST_HOST");

    if (host != NULL && strlen(host) >= sizeof(local) - 1 && memcmp(host, local, sizeof(local) - 1) == 0) {
        return host;
    }
#endif
    return NULL;
}

static void badgePath(const Badge *badge, char *out, size_t size)
{
    char name[sizeof(BADGE_DIR) + BADGE_NAME + 8];

    snprintf(name, sizeof(name), BADGE_DIR "/%s.png", badge->name);
    snprintf(out, size, "%s", portRootPath(name));
}

static void badgeMakeDir(void)
{
#ifdef _WIN32
    _mkdir(portRootPath("Data"));
    _mkdir(portRootPath("Data/RetroAchievements"));
    _mkdir(portRootPath(BADGE_DIR));
#else
    mkdir(portRootPath("Data"), 0755);
    mkdir(portRootPath("Data/RetroAchievements"), 0700);
    mkdir(portRootPath(BADGE_DIR), 0755);
#endif
}

/* Reads a badge's file. Returns its bytes (the caller frees them), or NULL. */
static unsigned char *badgeRead(const Badge *badge, size_t *size)
{
    char path[512];
    unsigned char *bytes;
    FILE *f;
    long length;

    badgePath(badge, path, sizeof(path));
    f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    length = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (length <= 0 || length > PORT_RA_BADGE_BYTES) {
        fclose(f);
        return NULL;
    }
    bytes = malloc((size_t) length);
    if (bytes != NULL && fread(bytes, 1, (size_t) length, f) != (size_t) length) {
        free(bytes);
        bytes = NULL;
    }
    fclose(f);
    *size = (size_t) length;
    return bytes;
}

static int badgeExists(const Badge *badge)
{
    char path[512];
    FILE *f;

    badgePath(badge, path, sizeof(path));
    f = fopen(path, "rb");
    if (f != NULL) {
        fclose(f);
    }
    return f != NULL;
}

static void badgeWrite(const Badge *badge)
{
    char path[512];
    FILE *f;

    badgeMakeDir();
    badgePath(badge, path, sizeof(path));
    f = fopen(path, "wb");
    if (f == NULL) {
        return; /* the picture is still shown in this run */
    }
    if (fwrite(badge->bytes, 1, badge->size, f) != badge->size) {
        fclose(f);
        remove(path);
        return;
    }
    fclose(f);
}

/* ---- one badge's steps ------------------------------------------------------ */

static void badgeDrop(Badge *badge)
{
    free(badge->bytes);
    badge->bytes = NULL;
    badge->size = 0;
}

/* The bytes as texels, handed to the game. Returns 1 when the badge is ready. */
static int badgeDecode(Badge *badge, const unsigned char *bytes, size_t size)
{
    static unsigned short texels[PORT_RA_BADGE_SIDE * PORT_RA_BADGE_SIDE];

    return portRaBadgePng(bytes, size, texels) && portRaGameBadgeStore((int) (badge - sBadges), texels);
}

/* At a load: looks for the file, or writes and decodes what was fetched. */
static void badgeLoadStep(Badge *badge)
{
    unsigned char *bytes;
    size_t size = 0;

    switch (badge->state) {
    case BADGE_UNSEEN:
        badge->state = badgeExists(badge) ? BADGE_FILED : BADGE_WANTED;
        break;
    case BADGE_FETCHED:
        if (badgeDecode(badge, badge->bytes, badge->size)) {
            badgeWrite(badge); /* only a picture that decodes is kept */
            badge->state = BADGE_READY;
        } else {
            portConLogf("ge: ra: badge %s could not be decoded\n", badge->name);
            badge->state = BADGE_FAILED;
        }
        badgeDrop(badge);
        break;
    case BADGE_FILED:
        bytes = badgeRead(badge, &size);
        if (bytes != NULL && badgeDecode(badge, bytes, size)) {
            badge->state = BADGE_READY;
        } else {
            char path[512];

            /* a damaged file: fetch it again, once */
            badgePath(badge, path, sizeof(path));
            remove(path);
            badge->state = badge->tries < BADGE_TRIES ? BADGE_WANTED : BADGE_FAILED;
        }
        free(bytes);
        break;
    default:
        break;
    }
}

typedef struct Fetch {
    unsigned set;
    int slot;
} Fetch;

static void badgeFetched(const PortHttpAnswer *answer, void *user)
{
    Fetch *fetch = user;
    Badge *badge = &sBadges[fetch->slot];
    const int ours = fetch->set == sSet && fetch->slot < sCount && badge->state == BADGE_FETCHING;

    free(fetch);
    sOut--;
    if (!ours) {
        return;
    }
    if (answer->answered && answer->status == 200 && answer->body_size > 0 && answer->body_size <= PORT_RA_BADGE_BYTES) {
        badge->bytes = malloc(answer->body_size);
        if (badge->bytes != NULL) {
            memcpy(badge->bytes, answer->body, answer->body_size);
            badge->size = answer->body_size;
            badge->state = BADGE_FETCHED;
            return;
        }
    }
    /* no answer, or not a picture: once more at the next tick, then none */
    badge->state = badge->tries < BADGE_TRIES ? BADGE_WANTED : BADGE_FAILED;
}

static void badgeFetch(Badge *badge, rc_client_t *client)
{
    const rc_client_achievement_t *achievement = rc_client_get_achievement_info(client, badge->id);
    char url[512];
    Fetch *fetch;
    int i;

    for (i = 0; i < sCount; i++) {
        const Badge *other = &sBadges[i];

        if (other == badge || strcmp(other->name, badge->name) != 0) {
            continue; /* two achievements can share a picture: one fetch serves both */
        }
        if (other->state == BADGE_FETCHING || other->state == BADGE_FETCHED) {
            return; /* on its way: ask again next tick */
        }
        if ((other->state == BADGE_FILED || other->state == BADGE_READY) && badge->tries < BADGE_TRIES) {
            badge->tries++;
            badge->state = BADGE_UNSEEN; /* it has arrived: look for the file */
            return;
        }
    }
    url[0] = '\0';
    if (achievement == NULL ||
        rc_client_achievement_get_image_url(achievement, RC_CLIENT_ACHIEVEMENT_STATE_UNLOCKED, url, sizeof(url)) != RC_OK ||
        !portRaBadgeAddressAllowed(url, raTestHost())) {
        badge->state = BADGE_FAILED;
        return;
    }
    fetch = malloc(sizeof(*fetch));
    if (fetch == NULL) {
        badge->state = BADGE_FAILED;
        return;
    }
    fetch->set = sSet;
    fetch->slot = (int) (badge - sBadges);
    badge->state = BADGE_FETCHING;
    badge->tries++;
    sOut++;
    portHttpAsyncStart(url, NULL, NULL, sUserAgent, badgeFetched, fetch);
}

/* ---- the set ---------------------------------------------------------------- */

void portRaBadgesGameLoaded(rc_client_t *client, const char *user_agent)
{
    rc_client_achievement_list_t *list;
    unsigned b, a;
    int i;

    for (i = 0; i < sCount; i++) {
        badgeDrop(&sBadges[i]);
    }
    memset(sBadges, 0, sizeof(sBadges));
    sCount = 0;
    sSet++;
    snprintf(sUserAgent, sizeof(sUserAgent), "%s", user_agent);
    list = rc_client_create_achievement_list(client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE,
                                             RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    if (list == NULL) {
        return;
    }
    for (b = 0; b < list->num_buckets; b++) {
        for (a = 0; a < list->buckets[b].num_achievements && sCount < PORT_RA_BADGES; a++) {
            const rc_client_achievement_t *achievement = list->buckets[b].achievements[a];
            Badge *badge = &sBadges[sCount];

            if (achievement->id >= PORT_RA_WARNING_ID || !portRaBadgeNameValid(achievement->badge_name)) {
                continue; /* the server's own notices, and a name no file can have */
            }
            badge->id = achievement->id;
            snprintf(badge->name, sizeof(badge->name), "%s", achievement->badge_name);
            badge->levels = portRaLevelsNamed(achievement->description, achievement->title);
            badge->state = BADGE_UNSEEN;
            sCount++;
        }
    }
    rc_client_destroy_achievement_list(list);
    sSettled = sCount == 0;
    portConLogf("ge: ra: badges: %d to make ready\n", sCount);
}

void portRaBadgesFrame(void)
{
    const int load = portRaGameLoadTime();
    rc_client_t *client;
    int i, steps = 0, waiting = 0;

    client = portRaClientWithGame();
    if (sSettled || client == NULL) {
        return; /* logged out: what is waiting waits */
    }
    for (i = 0; i < sCount; i++) {
        Badge *badge = &sBadges[i];

        if (badge->state == BADGE_WANTED && sOut < PORT_RA_BADGE_FETCHES) {
            badgeFetch(badge, client);
        }
        if (load && (load > 1 || steps < PORT_RA_BADGE_A_TICK) &&
            (badge->state == BADGE_UNSEEN || badge->state == BADGE_FETCHED || badge->state == BADGE_FILED)) {
            badgeLoadStep(badge);
            steps++;
        }
        waiting += badge->state != BADGE_READY && badge->state != BADGE_FAILED;
    }
    if (waiting == 0) {
        int ready = 0, total = 0;

        sSettled = 1;
        portRaBadgesCounts(&ready, &total);
        portConLogf("ge: ra: badges: %d of %d ready\n", ready, total);
    }
}

void portRaBadgesCounts(int *ready, int *total)
{
    int i, n = 0;

    for (i = 0; i < sCount; i++) {
        n += sBadges[i].state == BADGE_READY;
    }
    *ready = n;
    *total = sCount;
}

int portRaBadgeSlot(unsigned achievement)
{
    int i;

    for (i = 0; i < sCount; i++) {
        if (sBadges[i].id == achievement) {
            return sBadges[i].state == BADGE_READY ? i : -1;
        }
    }
    return -1;
}

int portRaBadgeDue(int slot, int level)
{
    rc_client_t *client = portRaClientWithGame();
    const rc_client_achievement_t *achievement;

    if (slot < 0 || slot >= sCount || sBadges[slot].state != BADGE_READY || client == NULL) {
        return 0;
    }
    if (portRaToastHolds(sBadges[slot].id)) {
        return 1; /* earned a moment ago: its pop-up is still up, or waiting behind others */
    }
    achievement = rc_client_get_achievement_info(client, sBadges[slot].id);
    return achievement != NULL && achievement->state != RC_CLIENT_ACHIEVEMENT_STATE_UNLOCKED &&
           portRaLevelShows(sBadges[slot].levels, level);
}
