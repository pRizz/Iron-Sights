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
#include <ultra64.h>
#include <bondtypes.h>
#include <bondconstants.h>
#include "boss.h"
#include "fr.h"
#include "music.h"
#include "snd.h"
#include "port_hud.h"
#include "port_ra_game.h"
#include "port_ra_toast.h"

extern s32 portOptFind(const char *key); /* port_options.c */
extern s32 portOptGet(s32 i);
extern s32 portUnlockAll(void);          /* video.c: the setting, or GE_UNLOCKALL over it */

Gfx *portRaToastRender(Gfx *g); /* src/boss.c's hook */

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
    static s32 rows[5] = { -2, -2, -2, -2, -2 };

    out->allow_noclip = raOption("allow_noclip", &rows[0]);
    out->unlock_all = portUnlockAll();
    out->enemy_boxes = raOption("enemy_boxes", &rows[1]);
    out->enemy_xray = raOption("enemy_xray", &rows[2]);
    out->explosive_rounds = raOption("explosive_rounds", &rows[3]);
    out->ludicrous_sprint = raOption("ludicrous_sprint", &rows[4]);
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

/* The sound is one of the ROM's: the port has no path for any other. An
 * unlock and completion ring the lift's bell, as their pop-up comes up
 * (portRaPlayView). */
void portRaGameSound(int toast_kind)
{
    if (g_musicSfxBufferPtr == NULL) {
        return;
    }
    if (toast_kind == PORT_RA_TOAST_UNLOCK || toast_kind == PORT_RA_TOAST_COMPLETE) {
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, TRAIN_SLIDE_DOOR_SLIDE_SFX, NULL);
    }
}

/* ---- drawing ----------------------------------------------------------------- */

#define RA_PANEL 0x10171a00u
#define RA_TEXT 0xf2ffdc00u
#define RA_DIM 0xc3ccd400u

/* The strip and heading colour of each kind of pop-up. */
static const u32 sAccent[PORT_RA_TOAST_KINDS] = {
    0xf5c84200u, /* unlock: gold */
    0x9aa3ab00u, /* not awarded: grey */
    0xb8de8600u, /* login: the Suspend Points notice's green */
    0xf5c84200u, /* completed */
    0xff6b5a00u, /* error: red */
    0xffb34700u, /* paused: amber */
    0xb8de8600u, /* active again */
};

Gfx *portRaToastRender(Gfx *g)
{
    PortRaToastView view;
    s32 available, width, x, y, i;

    if (!portRaToastAny()) {
        return g;
    }
    portRaPlayView((unsigned) (portRaGameMicros() / 1000ull), &view);
    available = viGetViewWidth() - 16;
    width = available < 190 ? available : 190;
    if (width <= 32) {
        return g;
    }
    x = viGetViewLeft() + viGetViewWidth() - width - 8;
    y = viGetViewTop() + 24; /* under the Suspend Points notice's row */
    if (view.popup && view.alpha > 0) {
        const u32 alpha = view.alpha, accent = sAccent[view.kind];
        const s32 height = view.text[0] != '\0' ? 33 : 23;

        g = portHudPanel(g, x, y, width, height, RA_PANEL | alpha * 230 / 255);
        g = portHudPanel(g, x, y, 2, height, accent | alpha);
        g = portHudLabel(g, view.label, x + 7, y + 3, 0.4f, accent | alpha, width - 12);
        g = portHudLabel(g, view.title, x + 7, y + 10, 0.56f, RA_TEXT | alpha, width - 12);
        if (view.text[0] != '\0') {
            g = portHudLabel(g, view.text, x + 7, y + 22, 0.42f, RA_DIM | alpha, width - 12);
        }
        y += height + 3;
    }
    if (view.progress) {
        char line[PORT_RA_TOAST_TITLE + PORT_RA_TOAST_TEXT + 4];

        snprintf(line, sizeof(line), "%s  %s", view.progress_text, view.progress_title);
        g = portHudPanel(g, x, y, width, 13, RA_PANEL | 0xc8);
        g = portHudPanel(g, x, y, 2, 13, 0x8ec7ffffu);
        g = portHudLabel(g, line, x + 7, y + 3, 0.42f, RA_TEXT | 0xff, width - 12);
        y += 16;
    }
    if (view.challenges > 0) {
        const s32 height = 11 + 9 * view.challenges;

        g = portHudPanel(g, x, y, width, height, RA_PANEL | 0xc8);
        g = portHudPanel(g, x, y, 2, height, 0xff8a3dffu);
        g = portHudLabel(g, "CHALLENGE", x + 7, y + 3, 0.4f, 0xff8a3dffu, width - 12);
        for (i = 0; i < view.challenges; i++) {
            g = portHudLabel(g, view.challenge[i], x + 7, y + 10 + 9 * i, 0.42f, RA_TEXT | 0xff, width - 12);
        }
    }
    return g;
}
