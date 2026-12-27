/* RetroAchievements in play (port_ra_play.h, FORK-136, RA-003): the set's
 * logic each tick, the fair-play pause, the pop-ups rcheevos' events ask
 * for, and a Suspend Point's copy of the set's progress.
 *
 * Rules this file keeps:
 * - While achievements are paused the client is in rcheevos' spectator mode,
 *   which sends nothing, and the set's logic is not run at all, so nothing
 *   can be earned, counted or used up during a pause. When the pause ends
 *   the set's progress is reset: every achievement must see its conditions
 *   false before it can be earned, as after a load.
 * - Nothing here turns hardcore on, and nothing here reads or logs the
 *   login. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_ra_levels.h"
#include "port_ra_play.h"
#include "port_ra_toast.h"

extern void portConLogf(const char *fmt, ...); /* port_console.h's; see port_ra_client.c */
extern void portConPrintf(int showmsg, const char *fmt, ...);

/* The most 60 Hz fields one tick runs the set's logic for. A tick that
 * covered more (a stall, a stage load) did not show the set those frames
 * either on a console; rcheevos is given a bounded catch-up. */
#define RA_MAX_FIELDS 12
/* A Suspend Point's progress file is a few kilobytes for a set of this
 * size; one far larger is not one of ours. */
#define RA_MAX_PROGRESS (1024u * 1024u)

static int sReason = -1;        /* the fair-play answer last acted on; -1 before the first look */
static const char *sSwitch;     /* the debug switch that pauses this run, or NULL */
static int sSwitchLooked;
static int sStage = -1;         /* the mission at the last look, to say again at a level's start */
static int sLevel = -1;         /* and as port_ra_levels.h numbers it, -1 for none */
static int sDifficulty = -1;    /* and its difficulty, -1 for none */
static int sPlayBegun;          /* the mission's load and opening shot are over (portRaGamePlaying) */
static unsigned long long sCostFrames, sCostMicros;
static unsigned sCostMost;      /* the most one tick's frames cost, a frame */
/* The challenges explained since the set loaded, and those said to be lost
 * since the mission began. A challenge is explained once a session and not
 * once a mission: a mission is often tried several times, and the same
 * explanation at each start would be noise.
 *
 * The real set has a challenge that is under way in every mission, since
 * its conditions for the level and the difficulty are in what earns it.
 * So a challenge is shown, explained and said lost only in a mission its
 * description names, at the difficulty it names
 * (port_ra_levels.h); one that names neither is shown everywhere. */
#define RA_EXPLAINED 32
static uint32_t sExplained[RA_EXPLAINED];
static int sExplainedCount;
static uint32_t sLostSaid[RA_EXPLAINED];
static int sLostSaidCount;
/* 1 while this file resets or replaces the set's progress: rcheevos then ends
 * every challenge under way, and none of them was lost by the player. */
static int sProgressReplaced;

/* 1 when this achievement's challenge is shown in the mission being played. */
static int raShownHere(const rc_client_achievement_t *achievement)
{
    return portRaWhereShows(portRaWhereNamed(achievement->description, achievement->title), sLevel, sDifficulty);
}

static int raListed(const uint32_t *list, int count, uint32_t id)
{
    int i;

    for (i = 0; i < count && list[i] != id; i++) {
    }
    return i < count;
}

static const char *raPlayGetenv(const char *name)
{
    return getenv(name);
}

static const char *raSwitch(void)
{
    if (!sSwitchLooked) {
        sSwitchLooked = 1;
        sSwitch = portRaFairDebugSwitch(raPlayGetenv);
    }
    return sSwitch;
}

/* ---- fair play ------------------------------------------------------------- */

static void raPausedNotice(int reason)
{
    char title[PORT_RA_TOAST_TITLE], text[PORT_RA_TOAST_TEXT];

    if (portRaFairNotice(reason, raSwitch(), title, sizeof(title), text, sizeof(text))) {
        portRaToastPush(PORT_RA_TOAST_PAUSED, title, text);
    }
}

/* The fair-play answer changed, or this is the first look since the set
 * loaded. */
static void raFairChanged(rc_client_t *client, int reason)
{
    const int was = sReason;

    sReason = reason;
    if (reason != PORT_RA_FAIR_ACTIVE) {
        if (was <= PORT_RA_FAIR_ACTIVE) {
            /* what was under way is not shown as under way while nothing runs */
            rc_client_set_spectator_mode_enabled(client, 1);
            portRaToastIndicatorsClear();
        }
        portConLogf("ge: ra: achievements paused: %s\n", portRaFairName(reason, raSwitch()));
        raPausedNotice(reason);
        return;
    }
    if (was <= PORT_RA_FAIR_ACTIVE) {
        return; /* the first look, and nothing to lift */
    }
    rc_client_set_spectator_mode_enabled(client, 0);
    sProgressReplaced = 1;
    rc_client_reset(client);
    sProgressReplaced = 0;
    portRaToastIndicatorsClear();
    portConLogf("ge: ra: achievements active again; the set's progress starts afresh\n");
    portRaToastPush(PORT_RA_TOAST_RESUMED, "Achievements are active again", NULL);
}

void portRaPlayBeforeLoad(rc_client_t *client, int no_unlocks)
{
    if (no_unlocks || raSwitch() != NULL) {
        rc_client_set_spectator_mode_enabled(client, 1);
    }
}

void portRaPlayGameLoaded(rc_client_t *client)
{
    const rc_client_game_t *game = rc_client_get_game_info(client);
    const rc_client_user_t *user = rc_client_get_user_info(client);
    rc_client_user_game_summary_t summary;
    char text[PORT_RA_TOAST_TEXT];

    memset(&summary, 0, sizeof(summary));
    rc_client_get_user_game_summary(client, &summary);
    if (summary.num_unsupported_achievements > 0) {
        snprintf(text, sizeof(text), "%s: %u of %u earned, %u not supported", user != NULL ? user->display_name : "?",
                 summary.num_unlocked_achievements, summary.num_core_achievements, summary.num_unsupported_achievements);
    } else {
        snprintf(text, sizeof(text), "%s: %u of %u earned", user != NULL ? user->display_name : "?",
                 summary.num_unlocked_achievements, summary.num_core_achievements);
    }
    portRaToastIndicatorsClear();
    portRaToastPush(PORT_RA_TOAST_LOGIN, game != NULL ? game->title : "RetroAchievements", text);
    portConLogf("ge: ra: rich presence: %s\n", rc_client_has_rich_presence(client) ? "the set has a script" : "none");
    sReason = -1;
    sStage = sLevel = sDifficulty = -1;
    sPlayBegun = 0;
    sExplainedCount = sLostSaidCount = 0;
    sCostFrames = sCostMicros = 0;
    sCostMost = 0;
}

void portRaPlayReset(void)
{
    portRaToastReset();
    sReason = -1;
    sStage = sLevel = sDifficulty = -1;
    sPlayBegun = 0;
    sExplainedCount = sLostSaidCount = 0;
}

/* ---- events ---------------------------------------------------------------- */

/* A challenge under way is a small mark with no text, and stays for as long
 * as the achievement can still be earned in this attempt: for a whole
 * mission, often. So the first time one is under way in a mission it is
 * shown in, a pop-up says what it is, with the achievement's own
 * description. One that begins outside such a mission, in the menus or in
 * another mission or at another difficulty, is explained as its mission
 * starts (raMissionBegan). */
static void raChallengeBegan(const rc_client_achievement_t *achievement)
{
    if (sStage < 0 || !raShownHere(achievement)) {
        return;
    }
    if (sExplainedCount == RA_EXPLAINED || raListed(sExplained, sExplainedCount, achievement->id)) {
        return;
    }
    sExplained[sExplainedCount++] = achievement->id;
    portRaToastPushFor(PORT_RA_TOAST_CHALLENGE, achievement->title, achievement->description, achievement->id);
}

/* A mission starts: every challenge under way that has not been explained
 * is, and what was said lost in the last mission is forgotten. */
static void raMissionBegan(rc_client_t *client)
{
    unsigned id;
    int i;

    sLostSaidCount = 0;
    for (i = 0; portRaToastChallengeAt(i, &id, NULL, NULL); i++) {
        const rc_client_achievement_t *achievement = rc_client_get_achievement_info(client, id);

        if (achievement != NULL) {
            raChallengeBegan(achievement);
        }
    }
}

/* A mark that goes says nothing of why, so a challenge lost in a mission is
 * said, once a mission: not one that was earned (its unlock says so), not
 * one that ends because this file reset or replaced the set's progress, not
 * one that ends as the mission does, and not one that had no mark here.
 *
 * Nor one that ends before the mission's play has begun. A challenge under
 * way in the menus can read as lost while its mission loads and plays its
 * opening shot, and be under way again as the player takes the view: the
 * real set's timed challenge does on Runway. The player lost nothing there,
 * so that end is logged and not said, and it does not use up the mission's
 * one notice: a loss in play is still said. */
static void raChallengeEnded(const rc_client_achievement_t *achievement)
{
    if (sProgressReplaced || sStage < 0 || achievement->state != RC_CLIENT_ACHIEVEMENT_STATE_ACTIVE) {
        return;
    }
    if (!raShownHere(achievement)) {
        return;
    }
    if (!sPlayBegun) {
        portConLogf("ge: ra: challenge lost: %s (not said: the mission's play had not begun)\n", achievement->title);
        return;
    }
    if (sLostSaidCount == RA_EXPLAINED || raListed(sLostSaid, sLostSaidCount, achievement->id)) {
        return;
    }
    sLostSaid[sLostSaidCount++] = achievement->id;
    portConLogf("ge: ra: challenge lost: %s\n", achievement->title);
    portRaToastPush(PORT_RA_TOAST_CHALLENGE_ENDED, achievement->title, "It cannot be earned in this attempt now.");
}

void portRaPlayEvent(const rc_client_event_t *event, rc_client_t *client)
{
    char text[PORT_RA_TOAST_TEXT];

    switch (event->type) {
    case RC_CLIENT_EVENT_ACHIEVEMENT_TRIGGERED:
        if (event->achievement->id >= PORT_RA_WARNING_ID) {
            /* the server's notice, not an achievement: no unlock, no sound */
            portRaToastPush(PORT_RA_TOAST_ERROR, event->achievement->title, event->achievement->description);
            break;
        }
        if (rc_client_get_spectator_mode_enabled(client)) {
            /* only a run that can send nothing gets here: a pause runs no logic */
            portRaToastPushFor(PORT_RA_TOAST_NOT_AWARDED, event->achievement->title, "Nothing is sent in this run.",
                               event->achievement->id);
            break;
        }
        snprintf(text, sizeof(text), "%u points - %s", event->achievement->points, event->achievement->description);
        if (portRaToastPushFor(PORT_RA_TOAST_UNLOCK, event->achievement->title, text, event->achievement->id)) {
            portConLogf("ge: ra: pop-up: unlock: %s\n", event->achievement->title);
        }
        break;
    case RC_CLIENT_EVENT_ACHIEVEMENT_CHALLENGE_INDICATOR_SHOW:
        portRaToastChallenge(event->achievement->id, event->achievement->title, event->achievement->description,
                             portRaWhereNamed(event->achievement->description, event->achievement->title), 1);
        portConLogf("ge: ra: challenge began: %s%s\n", event->achievement->title,
                    raShownHere(event->achievement) ? ""
                                                    : " (not shown: its description names another mission or difficulty)");
        raChallengeBegan(event->achievement);
        break;
    case RC_CLIENT_EVENT_ACHIEVEMENT_CHALLENGE_INDICATOR_HIDE:
        raChallengeEnded(event->achievement);
        portRaToastChallenge(event->achievement->id, event->achievement->title, NULL, portRaWhereNamed(NULL, NULL), 0);
        break;
    case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_SHOW:
    case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_UPDATE:
        portRaToastProgress(event->achievement->title, event->achievement->measured_progress);
        break;
    case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_HIDE:
        portRaToastProgressHide();
        break;
    case RC_CLIENT_EVENT_GAME_COMPLETED: {
        const rc_client_game_t *game = rc_client_get_game_info(client);

        portRaToastPush(PORT_RA_TOAST_COMPLETE, game != NULL ? game->title : "", "Every achievement is earned.");
        break;
    }
    case RC_CLIENT_EVENT_SERVER_ERROR:
        portRaToastPush(PORT_RA_TOAST_ERROR, "The server refused a request", event->server_error->error_message);
        break;
    case RC_CLIENT_EVENT_DISCONNECTED:
        portRaToastPush(PORT_RA_TOAST_ERROR, "No connection", "An unlock is waiting and will be sent again.");
        break;
    case RC_CLIENT_EVENT_RECONNECTED:
        portRaToastPush(PORT_RA_TOAST_LOGIN, "Connected again", "Every waiting unlock has been sent.");
        break;
    default:
        break; /* leaderboards: casual mode has none */
    }
}

/* What the draw hook shows now. A pop-up's sound rings as it comes up, not
 * as it is earned: achievements earned in one frame (a mission's end) would
 * otherwise ring at once, and the mixer squares what it adds. */
void portRaPlayView(unsigned now_ms, PortRaToastView *out)
{
    portRaToastView(now_ms, out);
    if (out != NULL && out->began && portRaToastRings(out->kind)) {
        portRaGameSound(out->kind);
    }
}

/* ---- the tick -------------------------------------------------------------- */

void portRaPlayFrames(rc_client_t *client, int fields, int study)
{
    PortRaFairInput input;
    unsigned long long began, took;
    int reason = PORT_RA_FAIR_ACTIVE, stage, i;

    if (!study) {
        memset(&input, 0, sizeof(input));
        portRaGameFairInput(&input);
        reason = portRaFairPlay(&input, raSwitch());
    }
    if (reason != sReason) {
        raFairChanged(client, reason);
    }
    stage = portRaGameStage();
    if (stage != sStage) {
        sStage = stage;
        sLevel = stage >= 0 ? portRaGameLevel() : -1;
        sDifficulty = stage >= 0 ? portRaGameDifficulty() : -1;
        sPlayBegun = 0;
        portRaToastMission(sLevel, sDifficulty);
        raMissionBegan(client);
        if (reason != PORT_RA_FAIR_ACTIVE && stage >= 0) {
            raPausedNotice(reason); /* said again as each mission starts */
        }
    }
    /* looked at before the tick's logic runs, so a loss in the frame play begins is the player's */
    if (stage >= 0 && !sPlayBegun && portRaGamePlaying()) {
        sPlayBegun = 1;
    }
    /* taken every tick, so a press outside a mission is not kept for one */
    if (portRaGameChallengesPressed() && stage >= 0) {
        portRaToastCardsToggle();
    }
    if (reason != PORT_RA_FAIR_ACTIVE || fields <= 0) {
        rc_client_idle(client);
        return;
    }
    if (fields > RA_MAX_FIELDS) {
        fields = RA_MAX_FIELDS;
    }
    began = portRaGameMicros();
    for (i = 0; i < fields; i++) {
        rc_client_do_frame(client);
    }
    took = portRaGameMicros() - began;
    sCostFrames += (unsigned long long) fields;
    sCostMicros += took;
    if (took / (unsigned long long) fields > sCostMost) {
        sCostMost = (unsigned) (took / (unsigned long long) fields);
    }
}

int portRaPlayCost(char *out, size_t size)
{
    if (out == NULL || size == 0) {
        return 0;
    }
    out[0] = '\0';
    if (sCostFrames == 0) {
        return 0;
    }
    snprintf(out, size, "%llu frames, mean %.1f us, most %u us in a tick's frame", sCostFrames,
             (double) sCostMicros / (double) sCostFrames, sCostMost);
    return 1;
}

const char *portRaPlayPaused(void)
{
    return sReason > PORT_RA_FAIR_ACTIVE ? portRaFairName(sReason, raSwitch()) : NULL;
}

void portRaPlayStatus(rc_client_t *client)
{
    char line[256];

    if (rc_client_get_spectator_mode_enabled(client) && sReason <= PORT_RA_FAIR_ACTIVE) {
        portConPrintf(0, "ra: nothing is sent in this run\n");
    } else if (sReason > PORT_RA_FAIR_ACTIVE) {
        portConPrintf(0, "ra: achievements are paused: %s\n", portRaFairName(sReason, raSwitch()));
    } else {
        portConPrintf(0, "ra: achievements are active\n");
    }
    if (portRaPlayCost(line, sizeof(line))) {
        portConPrintf(0, "ra: the set's logic: %s\n", line);
    }
    if (rc_client_has_rich_presence(client) && rc_client_get_rich_presence_message(client, line, sizeof(line)) > 0) {
        char plain[160];

        portRaToastAscii(plain, sizeof(plain), line);
        portConPrintf(0, "ra: presence: %s\n", plain);
    }
    {
        const char *title;
        int i, shown;

        for (i = 0; portRaToastChallengeAt(i, NULL, &title, &shown); i++) {
            portConPrintf(0, "ra: challenge under way: %s%s\n", title,
                          shown ? "" : " (for another mission or difficulty: not shown here)");
        }
    }
}

void portRaPlaySoundCommand(const char *maybe_arg)
{
    char *end = NULL;
    long number = -1;

    if (maybe_arg != NULL) {
        number = strtol(maybe_arg, &end, 10);
        if (end == maybe_arg || *end != '\0' || number < 0 || number >= portRaGameSoundCount()) {
            portConPrintf(0, "ra: usage: ra sound [0 to %d]; with no number, the unlock's sound\n",
                          portRaGameSoundCount() - 1);
            return;
        }
    }
    if (!portRaGameSoundPreview((int) number)) {
        portConPrintf(0, "ra: no sound is loaded yet\n");
    } else if (number < 0) {
        portConPrintf(0, "ra: the unlock's sound\n");
    } else {
        portConPrintf(0, "ra: sound %ld (ra sound stops it and plays the unlock's)\n", number);
    }
}

void portRaPlayMusicCommand(const char *maybe_arg)
{
    char *end = NULL;
    long number = 0;
    int how;

    if (maybe_arg != NULL) {
        number = strtol(maybe_arg, &end, 10);
        if (end == maybe_arg || *end != '\0' || number < 0 || number >= portRaGameMusicCount()) {
            portConPrintf(0, "ra: usage: ra music [1 to %d]; with no number, or 0, it stops\n", portRaGameMusicCount() - 1);
            return;
        }
    }
    how = portRaGameMusicPreview((int) number);
    if (number == 0) {
        portConPrintf(0, "ra: music preview stopped\n");
    } else if (how == PORT_RA_MUSIC_OVER) {
        portConPrintf(0, "ra: music %ld, over what is playing (ra music stops it)\n", number);
    } else if (how == PORT_RA_MUSIC_INSTEAD) {
        portConPrintf(0, "ra: music %ld is too long to play over a level's music: it replaced what was playing\n", number);
    } else {
        portConPrintf(0, "ra: music %ld cannot be played (no such track, or no sound is loaded)\n", number);
    }
}

/* ---- Suspend Points --------------------------------------------------------- */

/* The set's progress goes beside the Suspend Point, in "<its file>.ra": hit
 * counts and what each achievement has seen so far. It is rcheevos' own
 * format, which carries its own checksum, and holds no login. */
static int raProgressPath(char *out, size_t size, const char *state_path)
{
    const int n = snprintf(out, size, "%s.ra", state_path);

    return n > 0 && (size_t) n < size;
}

void portRaStateSaved(const char *state_path)
{
    rc_client_t *client = portRaClientWithGame();
    char path[2100];
    uint8_t *buffer;
    size_t size;
    FILE *f;
    int ok;

    if (state_path == NULL || !raProgressPath(path, sizeof(path), state_path)) {
        return;
    }
    /* a point saved without a set must not find an older point's progress on its load */
    remove(path);
    size = client != NULL ? rc_client_progress_size(client) : 0;
    if (size == 0 || size > RA_MAX_PROGRESS) {
        return;
    }
    buffer = malloc(size);
    if (buffer == NULL) {
        return;
    }
    ok = rc_client_serialize_progress_sized(client, buffer, size) == RC_OK;
    f = ok ? fopen(path, "wb") : NULL;
    if (f != NULL) {
        ok = fwrite(buffer, 1, size, f) == size;
        if (fclose(f) != 0) {
            ok = 0;
        }
        if (!ok) {
            remove(path);
        }
    }
    free(buffer);
}

void portRaStateLoaded(const char *state_path)
{
    rc_client_t *client = portRaClientWithGame();
    char path[2100];
    uint8_t *buffer = NULL;
    size_t size = 0;
    FILE *f;
    int restored = 0;

    if (client == NULL || state_path == NULL) {
        return;
    }
    f = raProgressPath(path, sizeof(path), state_path) ? fopen(path, "rb") : NULL;
    if (f != NULL) {
        buffer = malloc(RA_MAX_PROGRESS);
        if (buffer != NULL) {
            size = fread(buffer, 1, RA_MAX_PROGRESS, f);
            if (size == RA_MAX_PROGRESS) {
                size = 0; /* not one of ours */
            }
        }
        fclose(f);
    }
    /* rcheevos says afresh what is under way as it takes the progress in */
    portRaToastIndicatorsClear();
    sProgressReplaced = 1;
    if (size > 0) {
        restored = rc_client_deserialize_progress_sized(client, buffer, size) == RC_OK;
    }
    if (!restored) {
        /* no progress with this point, or not this set's: every achievement starts afresh */
        rc_client_deserialize_progress_sized(client, NULL, 0);
    }
    sProgressReplaced = 0;
    sPlayBegun = 0; /* a point can be in the opening shot: the next tick looks again */
    free(buffer);
    portConLogf("ge: ra: suspend point loaded: the set's progress was %s\n", restored ? "restored" : "reset");
}
