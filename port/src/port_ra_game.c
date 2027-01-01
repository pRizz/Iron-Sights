/* RetroAchievements: the game's side of play (FORK-136, RA-003). What
 * port_ra_play.c asks of the game (port_ra_game.h: the fair-play settings,
 * the clock, the mission and the unlock's sound),
 * and the pop-ups' drawing (port_ra_toast.h says what is shown).
 *
 * The pop-ups are drawn where the Suspend Points notice is, the last thing
 * on every screen but the console (src/boss.c), with the HUD's panel and
 * label: a fixed, small number of quads through an existing path, and
 * nothing at all while nothing is shown. */
#include <stdio.h>
#include <string.h>
#include <ultra64.h>
#include <bondtypes.h>
#include <bondconstants.h>
#include "boss.h"
#include "game/lv.h"
#include "game/options.h"
#include "fr.h"
#include "music.h"
#include "snd.h"
#include "port_ads_aim_assist.h"
#include "port_hud.h"
#include "port_mission_clock.h"
#include "port_ra_game.h"
#include "port_ra_hold.h"
#include "port_ra_levels.h"
#include "port_ra_toast.h"
#include "port_reinforcements.h"

extern enum CAMERAMODE g_CameraMode;     /* bondview.c */
extern s32 portOptFind(const char *key); /* port_options.c */
extern s32 portOptGet(s32 i);
extern s32 portCoopActive(void);         /* front.c: the game set up or played is Co-Op */
extern s32 portUnlockAll(void);          /* video.c: the setting, or GE_UNLOCKALL over it */
extern s32 portJoyPortRaChallengesPressed(void); /* joy_port.c: the Achievement Challenges action */
extern s32 portInputP1PromptDevice(void);        /* input_pc.c: player 1's controller while it is the one in use */
extern s32 portInputDeviceBindText(s32 device, const char *name, char *buf, s32 size);
extern s32 portVideoIniGetKey(const char *key, char *buf, s32 size); /* video.c: a key's binding as text */

Gfx *portRaToastRender(Gfx *g); /* src/boss.c's hook */
/* port_ra_badge_draw.c: a badge's picture, and which may be drawn in play */
Gfx *portRaBadgeDraw(Gfx *g, s32 slot, f32 x, f32 y, f32 size, u32 alpha, s32 dim);
s32 portRaBadgeForPlay(unsigned achievement);
Gfx *portRaBadgesWarm(Gfx *g);

/* ---- the Achievements page's settings (RA-004) ------------------------------- */

static s32 sPopups = PORT_RA_POPUPS_ALL; /* achievement_popups */
static s32 sMarks = 1;                   /* achievement_marks */
static s32 sSound = 1;                   /* achievement_sound */

static s32 *raSetting(const char *key)
{
    return strcmp(key, "achievement_popups") == 0 ? &sPopups
         : strcmp(key, "achievement_marks") == 0 ? &sMarks
         : strcmp(key, "achievement_sound") == 0 ? &sSound : NULL;
}

s32 portRaOptionGet(const char *key, s32 *value)
{
    const s32 *setting = raSetting(key);

    if (setting == NULL) {
        return FALSE;
    }
    *value = *setting;
    return TRUE;
}

s32 portRaOptionSet(const char *key, s32 value)
{
    s32 *setting = raSetting(key);

    if (setting == NULL) {
        return FALSE;
    }
    if (setting == &sPopups) {
        *setting = value < PORT_RA_POPUPS_OFF ? PORT_RA_POPUPS_OFF : value > PORT_RA_POPUPS_ALL ? PORT_RA_POPUPS_ALL : value;
    } else {
        *setting = value != 0;
    }
    portRaToastSettings((int) sPopups, (int) sMarks);
    return TRUE;
}

/* ---- what port_ra_play.c asks ------------------------------------------------ */

/* A setting's value by its midas.ini key; its row is looked up once. */
static s32 raOption(const char *key, s32 *row)
{
    if (*row == -2) {
        *row = portOptFind(key);
    }
    return *row >= 0 ? portOptGet(*row) : 0;
}

void portRaGameFairInput(PortRaFairInput *out)
{
    static s32 rows[12] = { -2, -2, -2, -2, -2, -2, -2, -2, -2, -2, -2, -2 };

    out->coop = portRaGameStage() >= 0 && portCoopActive();
    out->allow_noclip = raOption("allow_noclip", &rows[0]);
    out->unlock_all = portUnlockAll();
    out->enemy_boxes = raOption("enemy_boxes", &rows[1]);
    out->enemy_xray = raOption("enemy_xray", &rows[2]);
    out->explosive_rounds = raOption("explosive_rounds", &rows[3]);
    out->ludicrous_sprint = raOption("ludicrous_sprint", &rows[4]);
    /* the setting changes from the next mission: a mission loaded above Original stays so */
    out->reinforcements = portReinforcementsSetting() != PORT_REINFORCEMENTS_ORIGINAL
                          || portReinforcementsStageLevelNow() != PORT_REINFORCEMENTS_ORIGINAL;
    out->aimbot = raOption("ads_aim_assist", &rows[5]) == PORT_AIM_ASSIST_AIMBOT;
    out->fast_reload = portRaFairRaised(raOption("reload_speed", &rows[6]), 1);    /* 0 is Instant */
    out->ammo_capacity = portRaFairRaised(raOption("ammo_capacity", &rows[7]), 1); /* 0 is Unlimited */
    out->ammo_pickups = portRaFairRaised(raOption("ammo_pickups", &rows[8]), 0);   /* 0 is None */
    out->damage_cooldown = portRaFairRaised(raOption("damage_cooldown", &rows[9]), 0); /* 0 is None */
    out->train_patch = raOption("fix_xenia_time", &rows[10]);
    out->cutscene_actions = raOption("cutscene_actions", &rows[11]);
    /* what these gave is kept once the setting is put back: the mission stays paused */
    portRaHoldMission(portRaGameStage(), &out->allow_noclip, &out->ammo_capacity, &out->ammo_pickups,
                      &out->damage_cooldown, &out->train_patch, &out->cutscene_actions);
}

unsigned long long portRaGameMicros(void)
{
    return (unsigned long long) osGetTime() * 8ull / 375ull; /* 46.875 counts a microsecond */
}

int portRaGameStage(void)
{
    const s32 stage = (s32) bossGetStageNum();

    return stage == LEVELID_TITLE ? -1 : (int) stage;
}

int portRaGameLevel(void)
{
    /* the solo missions, as the game numbers its levels */
    static const struct {
        s32 stage;
        int level;
    } missions[PORT_RA_LEVELS] = {
        { LEVELID_DAM, PORT_RA_LEVEL_DAM },           { LEVELID_FACILITY, PORT_RA_LEVEL_FACILITY },
        { LEVELID_RUNWAY, PORT_RA_LEVEL_RUNWAY },     { LEVELID_SURFACE, PORT_RA_LEVEL_SURFACE1 },
        { LEVELID_BUNKER1, PORT_RA_LEVEL_BUNKER1 },   { LEVELID_SILO, PORT_RA_LEVEL_SILO },
        { LEVELID_FRIGATE, PORT_RA_LEVEL_FRIGATE },   { LEVELID_SURFACE2, PORT_RA_LEVEL_SURFACE2 },
        { LEVELID_BUNKER2, PORT_RA_LEVEL_BUNKER2 },   { LEVELID_STATUE, PORT_RA_LEVEL_STATUE },
        { LEVELID_ARCHIVES, PORT_RA_LEVEL_ARCHIVES }, { LEVELID_STREETS, PORT_RA_LEVEL_STREETS },
        { LEVELID_DEPOT, PORT_RA_LEVEL_DEPOT },       { LEVELID_TRAIN, PORT_RA_LEVEL_TRAIN },
        { LEVELID_JUNGLE, PORT_RA_LEVEL_JUNGLE },     { LEVELID_CONTROL, PORT_RA_LEVEL_CONTROL },
        { LEVELID_CAVERNS, PORT_RA_LEVEL_CAVERNS },   { LEVELID_CRADLE, PORT_RA_LEVEL_CRADLE },
        { LEVELID_AZTEC, PORT_RA_LEVEL_AZTEC },       { LEVELID_EGYPT, PORT_RA_LEVEL_EGYPTIAN },
    };
    const s32 stage = (s32) bossGetStageNum();
    int i;

    for (i = 0; i < PORT_RA_LEVELS; i++) {
        if (missions[i].stage == stage) {
            return missions[i].level;
        }
    }
    return -1;
}

int portRaGameDifficulty(void)
{
    const s32 difficulty = (s32) lvlGetSelectedDifficulty();

    /* the game's own numbers are port_ra_levels.h's; a multiplayer game has none */
    return difficulty >= DIFFICULTY_AGENT && difficulty <= DIFFICULTY_007 ? (int) difficulty : -1;
}

/* A level's load leaves the camera at CAMERAMODE_INTRO (CAMERAMODE_MP in a
 * multiplayer game); the overview, the fade and the swirl follow, and the
 * swirl's end, or a press that skips them, gives the view to the player
 * (bondviewAdvanceCameraMode). Every mode after that is play or its end. */
int portRaGamePlaying(void)
{
    return bossGetStageNum() != LEVELID_TITLE && g_CameraMode >= CAMERAMODE_FP;
}

int portRaGameChallengesPressed(void)
{
    return (int) portJoyPortRaChallengesPressed();
}

/* The sound is one of the ROM's: the port has no path for any other. An
 * unlock and completion play the chime of a key being picked up, as their
 * pop-up comes up (portRaPlayView). The owner chose it over the lift's bell
 * (2026-12-21). */
#define RA_UNLOCK_SFX KEYCARD_SFX

void portRaGameSound(int toast_kind)
{
    if (g_musicSfxBufferPtr == NULL || !sSound) {
        return;
    }
    if (toast_kind == PORT_RA_TOAST_UNLOCK || toast_kind == PORT_RA_TOAST_COMPLETE) {
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, RA_UNLOCK_SFX, NULL);
    }
}

int portRaGameSoundCount(void)
{
    return (int) BIG_CLANK_SFX + 1;
}

/* `ra sound`: one of the ROM's sounds by its number, or the unlock's for a
 * number below 0, to choose one by ear. Some of them loop, so the one before
 * is stopped first. The sound system clears the handle when a sound ends; a
 * level load forgets its sounds without that, so the handle is dropped when
 * the level has changed. */
int portRaGameSoundPreview(int number)
{
    static struct ALSoundState_s *preview;
    static s32 stage = -1;

    if (g_musicSfxBufferPtr == NULL || number >= portRaGameSoundCount()) {
        return 0;
    }
    if (stage != (s32) bossGetStageNum()) {
        stage = (s32) bossGetStageNum();
        preview = NULL;
    }
    if (preview != NULL && sndGetPlayingState(preview) != AL_STOPPED) {
        sndDeactivate(preview);
    }
    preview = NULL;
    sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, (s16) (number < 0 ? RA_UNLOCK_SFX : number),
               (ALSoundState *) &preview);
    return 1;
}

int portRaGameMusicCount(void)
{
    return NUM_MUSIC_TRACKS;
}

/* `ra music`: see port_ra_game.h. The preview remembers which player it
 * took, so a stop stops only that one. */
int portRaGameMusicPreview(int number)
{
    static int took = PORT_RA_MUSIC_NONE;

    if (took == PORT_RA_MUSIC_OVER) {
        musicTrack2Stop();
    } else if (took == PORT_RA_MUSIC_INSTEAD) {
        musicTrack1Stop();
    }
    took = PORT_RA_MUSIC_NONE;
    if (number <= 0 || number >= NUM_MUSIC_TRACKS || g_musicSfxBufferPtr == NULL) {
        return PORT_RA_MUSIC_NONE;
    }
    if (portMusicTrackFits(2, number)) {
        took = PORT_RA_MUSIC_OVER;
        musicTrack2Play(number);
    } else if (portMusicTrackFits(1, number)) {
        took = PORT_RA_MUSIC_INSTEAD;
        musicTrack1Play(number);
    }
    return took;
}

/* ---- drawing ----------------------------------------------------------------- */

#define RA_PANEL 0x10171a00u
#define RA_TEXT 0xf2ffdc00u
#define RA_DIM 0xc3ccd400u
#define RA_CHALLENGE 0xff8a3d00u

/* The strip and heading colour of each kind of pop-up. */
static const u32 sAccent[PORT_RA_TOAST_KINDS] = {
    0xb8de8600u,  /* unlock: the same green; it was gold (f5c842), which the owner found too near the pause's amber */
    0x9aa3ab00u,  /* not awarded: grey */
    0xb8de8600u,  /* login: the Suspend Points notice's green */
    0xf5c84200u,  /* completed: gold */
    0xff6b5a00u,  /* error: red */
    0xffb34700u,  /* paused: amber */
    0xb8de8600u,  /* active again */
    RA_CHALLENGE, /* a challenge began: the challenges' orange */
    0x9aa3ab00u,  /* a challenge was lost: grey */
};

/* The sizes are near the objective card's (0.8 and 0.75 in port_hud.c): the
 * owner could not read the first ones (0.4, 0.56 and 0.42) in play. */
#define RA_WIDTH 210
#define RA_LABEL_SCALE 0.5f
#define RA_TITLE_SCALE 0.75f
#define RA_TITLE_SCALE_LEAST 0.56f
#define RA_TEXT_SCALE 0.6f
#define RA_TITLE_Y 11
#define RA_TEXT_Y 25
#define RA_TEXT_PITCH 10
#define RA_MEASURED 60 /* portHudLabelSize measures 62 characters at most */
#define RA_BADGE 20    /* a badge's side in a card: the heading's and the title's two lines */

/* A card laid out for the panel's room: its title's size and its
 * description's lines. Worked out when the text or the room changes, not
 * each frame, so a card that stays costs no text measuring. The pop-up has
 * one, and each challenge open as a card has one. */
typedef struct RaLaid {
    int valid;
    s32 room;
    char title[PORT_RA_TOAST_TITLE];
    char source[PORT_RA_TOAST_TEXT]; /* the description as it came */
    char text[PORT_RA_TOAST_TEXT];   /* and with each line's end made a terminator */
    f32 title_scale;
    int lines;
    const char *line[PORT_RA_TOAST_LINES];
} RaLaid;

static RaLaid sLaid, sCardLaid[PORT_RA_TOAST_CHALLENGES];

static int raMeasure(const char *text, size_t length, void *context)
{
    char piece[RA_MEASURED + 1];
    s32 w = 0, h = 0;

    (void) context;
    if (length > RA_MEASURED) {
        return 0x7fff; /* longer than any line here: it does not fit */
    }
    memcpy(piece, text, length);
    piece[length] = '\0';
    portHudLabelSize(piece, RA_TEXT_SCALE, &w, &h);
    return (int) w;
}

static void raLayOut(RaLaid *laid, const char *title, const char *text, s32 room)
{
    PortRaToastLine lines[PORT_RA_TOAST_LINES];
    s32 w = 0, h = 0;
    int i;

    if (laid->valid && laid->room == room && strcmp(laid->title, title) == 0 && strcmp(laid->source, text) == 0) {
        return;
    }
    snprintf(laid->title, sizeof(laid->title), "%s", title);
    snprintf(laid->source, sizeof(laid->source), "%s", text);
    snprintf(laid->text, sizeof(laid->text), "%s", text);
    laid->room = room;
    laid->title_scale = RA_TITLE_SCALE;
    portHudLabelSize("A", RA_TEXT_SCALE, &w, &h);
    laid->valid = w > 0; /* before the fonts load nothing can be measured: lay it out again next frame */
    portHudLabelSize(laid->title, RA_TITLE_SCALE, &w, &h);
    if (strlen(laid->title) <= RA_MEASURED && w > room) {
        /* a long title is drawn smaller, down to the first size, before it is cut */
        laid->title_scale = RA_TITLE_SCALE * (f32) room / (f32) w;
        if (laid->title_scale < RA_TITLE_SCALE_LEAST) {
            laid->title_scale = RA_TITLE_SCALE_LEAST;
        }
    } else if (strlen(laid->title) > RA_MEASURED) {
        laid->title_scale = RA_TITLE_SCALE_LEAST;
    }
    laid->lines = portRaToastWrap(laid->text, room, raMeasure, NULL, lines, PORT_RA_TOAST_LINES);
    for (i = 0; i < laid->lines; i++) {
        laid->line[i] = lines[i].start;
        laid->text[(lines[i].start - laid->text) + (ptrdiff_t) lines[i].length] = '\0';
    }
}

/* One card: the heading, the title and the description on its lines.
 * Returns its height through height. */
static Gfx *raCard(Gfx *g, RaLaid *laid, const char *label, const char *title, const char *text, s32 x, s32 y,
                   s32 width, u32 accent, u32 alpha, s32 *height, unsigned achievement)
{
    /* the achievement's badge, when it is ready, at the card's left: the text starts beside it */
    const s32 badge = portRaBadgeForPlay(achievement);
    const s32 left = x + 7 + (badge >= 0 ? RA_BADGE + 5 : 0);
    const s32 room = x + width - 5 - left;
    s32 i;

    raLayOut(laid, title, text, room);
    *height = laid->lines > 0 ? RA_TEXT_Y + RA_TEXT_PITCH * laid->lines + 2 : RA_TEXT_Y;
    g = portHudPanel(g, x, y, width, *height, RA_PANEL | alpha * 230 / 255);
    g = portHudPanel(g, x, y, 2, *height, accent | alpha);
    if (badge >= 0) {
        g = portRaBadgeDraw(g, badge, (f32) (x + 6), (f32) (y + 3), (f32) RA_BADGE, alpha, 0);
    }
    g = portHudLabel(g, label, left, y + 3, RA_LABEL_SCALE, accent | alpha, room);
    g = portHudLabel(g, title, left, y + RA_TITLE_Y, laid->title_scale, RA_TEXT | alpha, room);
    for (i = 0; i < laid->lines; i++) {
        g = portHudLabel(g, laid->line[i], left, y + RA_TEXT_Y + RA_TEXT_PITCH * i, RA_TEXT_SCALE, RA_DIM | alpha, room);
    }
    return g;
}

/* The control that opens the challenges into cards, as the device in use
 * names it ("H", "LB"), or "" when nothing is bound to it there. Asked
 * twice a second and not each frame: the marks can stay for a mission. */
#define RA_CONTROL_NAME 24
static const char *raChallengesControl(void)
{
    static char name[RA_CONTROL_NAME];
    static s32 wait;
    char text[96];
    const s32 device = portInputP1PromptDevice();
    s32 found, i;

    if (wait-- > 0) {
        return name;
    }
    wait = 30;
    text[0] = '\0';
    if (device > 0) {
        found = portInputDeviceBindText(device, "achievement_challenges", text, sizeof(text));
    } else {
        found = portVideoIniGetKey("achievement_challenges", text, sizeof(text));
        for (i = 0; text[i] != '\0'; i++) {
            if (text[i] == ',') {
                text[i] = '\0'; /* the first of a key's alternatives */
                break;
            }
        }
    }
    if (!found || strcmp(text, "(unbound)") == 0 || strcmp(text, "unbound") == 0) {
        text[0] = '\0';
    }
    snprintf(name, sizeof(name), "%s", text);
    return name;
}

/* The challenges under way. Closed, they are a small mark each and the
 * name of the control that opens them, so they can stay for a mission
 * without covering the view; left alone they dim, as the health and armour
 * gauges do (view->marks_alpha). Open, each is a card with its title and
 * description, until the control is pressed again or their time is up.
 * Returns the y under them.
 *
 * The control's name and the marks share a centre line. A capital of the
 * HUD's font starts 3.2 units under the label's y and is 6.4 tall at scale
 * 1 (measured from a picture), so at RA_MARK_SCALE its middle is
 * RA_MARK_TEXT_MIDDLE under the label's y.
 *
 * The name has the same room on each side. Its first letter starts about a
 * unit inside the label's box and its last ends at the box's edge (measured
 * too), so the box is RA_MARK_LEAD from the panel's edge and RA_MARK_GAP,
 * a unit more, from the first mark: 4 units of panel show either side of
 * the letters, near what shows above and under them. */
#define RA_MARK_SCALE 0.7f
#define RA_MARK_LEAD 3
#define RA_MARK_GAP 4
#define RA_MARK_SQUARE 7
#define RA_MARK_PITCH 9
#define RA_MARK_HEIGHT 11
#define RA_MARK_TEXT_MIDDLE 4.5f /* (3.2 + 6.4 / 2) * RA_MARK_SCALE, to the half unit */
#define RA_MARK_BESIDE 4 /* between the marks' panel and the Mission Status Mark */
/* The marks are in the row of the Mission Status Mark's corner (FORK-147),
 * on its centre line: their panel ends at the view's right margin, and
 * RA_MARK_BESIDE left of the mark by `mark_share`, how far that is in its
 * corner. They take no room in the column, so the pop-ups start on their
 * own top line. `mark_state` is portHudTakeMissionMark's: at 2 the row and
 * the column are at the window's edge, where the caller anchors them; at 0
 * no gameplay HUD drew and the marks head the column, as they did. Open as
 * cards, the challenges are in the column. The marks are not drawn while the
 * game has its HUD messages off (portHudCornerRowShown): the health display
 * after a hit hides them with the mark and the ammo. */
static Gfx *raChallenges(Gfx *g, const PortRaToastView *view, s32 x, s32 *y, s32 width, const PortHudBox *mark,
                         f32 mark_share, s32 mark_state)
{
    const char *control = raChallengesControl();
    s32 i;

    if (view->cards) {
        char label[RA_CONTROL_NAME + 32];

        for (i = 0; i < view->challenges; i++) {
            s32 height;

            if (i == 0 && control[0] != '\0') {
                snprintf(label, sizeof(label), "CHALLENGE (%s to close)", control);
            } else {
                snprintf(label, sizeof(label), "CHALLENGE");
            }
            g = raCard(g, &sCardLaid[i], label, view->challenge[i], view->challenge_text[i], x, *y, width, RA_CHALLENGE,
                       0xff, &height, view->challenge_id[i]);
            *y += height + 3;
        }
        return g;
    }
    if (mark_state != 0 && !portHudCornerRowShown()) {
        return g; /* the row hides with the game's HUD messages, as the Mission Status Mark does */
    }
    {
        /* the panel: RA_MARK_LEAD, the name, RA_MARK_GAP, the marks RA_MARK_PITCH apart, 3 */
        const s32 marks = RA_MARK_PITCH * view->challenges - (RA_MARK_PITCH - RA_MARK_SQUARE) + 3;
        const u32 alpha = view->marks_alpha;
        s32 right = x + width, w = 0, h = 0, left;
        f32 top = (f32) *y, middle;

        /* the corner's row (FORK-147): at the view's right margin, and left of the Mission Status Mark while
         * that is in its corner; never in the pop-ups' column, which starts under the row */
        if (mark_state != 0) {
            portHudMissionMarkRow(mark, mark_share, RA_MARK_HEIGHT, RA_MARK_BESIDE, &right, &top);
        }
        middle = top + (f32) RA_MARK_HEIGHT * 0.5f;

        if (control[0] != '\0') {
            portHudLabelSize(control, RA_MARK_SCALE, &w, &h);
        }
        if (w > width - marks - RA_MARK_LEAD - RA_MARK_GAP) {
            w = width - marks - RA_MARK_LEAD - RA_MARK_GAP;
        }
        left = right - marks - w - (w > 0 ? RA_MARK_LEAD + RA_MARK_GAP : 3);
        g = portHudPanel(g, left, top, right - left, RA_MARK_HEIGHT, RA_PANEL | (0xc8 * alpha / 255));
        if (w > 0) {
            g = portHudLabel(g, control, left + RA_MARK_LEAD, (s32) (middle - RA_MARK_TEXT_MIDDLE + 0.5f), RA_MARK_SCALE,
                             RA_CHALLENGE | alpha, w);
        }
        for (i = 0; i < view->challenges; i++) {
            g = portHudPanel(g, right - marks + RA_MARK_PITCH * i, middle - (f32) RA_MARK_SQUARE * 0.5f, RA_MARK_SQUARE,
                             RA_MARK_SQUARE, RA_CHALLENGE | alpha);
        }
        if (mark_state == 0) {
            *y += RA_MARK_HEIGHT + 3;
        } else if ((s32) top + RA_MARK_HEIGHT + 4 > *y) {
            *y = (s32) top + RA_MARK_HEIGHT + 4; /* a row the NOCLIP label or the subtitle bar pushed down */
        }
    }
    return g;
}

Gfx *portRaToastRender(Gfx *g)
{
    PortRaToastView view;
    PortHudBox mark;
    f32 mark_share;
    s32 available, width, x, y;
    /* taken every frame, so a menu frame (no HUD) never reuses a mission's */
    const s32 reserved = portHudTakeTopWideReserved();
    const s32 mark_state = portHudTakeMissionMark(&mark, &mark_share);

    g = portRaBadgesWarm(g);
    if (!portRaToastAny()) {
        return g;
    }
    portRaPlayView(portRaToastDrawnMs((unsigned) (portRaGameMicros() / 1000ull)), &view);
    available = viGetViewWidth() - 16;
    width = available < RA_WIDTH ? available : RA_WIDTH;
    if (width <= 32) {
        return g;
    }
    x = viGetViewLeft() + viGetViewWidth() - width - 8;
    y = portRaToastTop(viGetViewTop(), reserved); /* under the notice's row, and under what spans the top */
    /* With HUD Layout Wide the column is at the window's right edge with the corner's row (FORK-147), as
     * the ammo is. */
    if (mark_state == 2) {
        PORT_HUD_ANCHOR(g, PORT_HUD_ANCHOR_RIGHT);
    }
    if (view.challenges > 0) {
        g = raChallenges(g, &view, x, &y, width, &mark, mark_share, mark_state);
    }
    if (view.popup && view.alpha > 0) {
        s32 height;

        g = raCard(g, &sLaid, view.label, view.title, view.text, x, y, width, sAccent[view.kind], view.alpha, &height,
                   view.achievement);
        y += height + 3;
    }
    if (view.progress) {
        char line[PORT_RA_TOAST_TITLE + PORT_RA_TOAST_TEXT + 4];

        snprintf(line, sizeof(line), "%s  %s", view.progress_text, view.progress_title);
        g = portHudPanel(g, x, y, width, 15, RA_PANEL | 0xc8);
        g = portHudPanel(g, x, y, 2, 15, 0x8ec7ffffu);
        g = portHudLabel(g, line, x + 7, y + 3, RA_TEXT_SCALE, RA_TEXT | 0xff, width - 12);
    }
    if (mark_state == 2) {
        PORT_HUD_ANCHOR_OFF(g);
    }
    return g;
}
