/* Optional modern HUD. Events come from accepted damage and objective changes;
 * presentation state is per player and advances in simulation time. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ultra64.h>
#include <bondtypes.h>
#include <bondconstants.h>
#include <fr.h>
#include <str.h>
#include "game/bondview.h"
#include "game/bondinv.h"
#include "game/dyn.h"
#include "game/gun.h"
#include "game/front.h"
#include "game/file2.h"
#include "game/lv.h"
#include "game/language.h"
#include "game/math_atan2f.h"
#include "game/options.h"
#include "game/player.h"
#include "game/textrelated.h"
#include "port_ads.h"
#include "port_hud.h"
#include "port_hud_weapons.h"
#include "port_hud_strip.h"
#include "port_objective_progress.h"
#include "port_mission_mark.h"
#include "port_crosshair.h"
#include "port_mission_clock.h"
#include "port_weapon_images.h"
#include "port_icon_cache.h"
#include "port_icon_cache_format.h"
#include "port_wardrobe.h"
#include "port_noclip.h"
#include "port_sprint_feedback.h"
#include "port/fast3d/hud_text_offset.h"
#include "game/file.h"
#include "boss.h"

extern s32 portBondControlsLive(void);
/* The decomp's minimal string.h omits these CRT declarations. */
extern void *memset(void *dst, int value, size_t size);
extern void *memmove(void *dst, const void *src, size_t size);

#define HUD_TOASTS 8
#define HUD_TOAST_LIFETIME 210.0f /* 3.5 s at 60 timer units per second */
#define HUD_TOAST_FADE 18.0f /* 300 ms */
#define HUD_PI 3.14159265358979323846f
#define HUD_HIT_TIME 12.0f  /* 200 ms */
#define HUD_KILL_TIME 18.0f /* 300 ms: a kill's marker also holds longer, a cue that is not colour */
static const char *const phKeys[] = { "hit_markers", "damage_indicators", "objective_notifications", "weapon_hud", "weapon_hud_icons", "always_health", "kill_markers", "mission_status_mark" };
static s32 phOptions[] = { 1, 1, 1, 1, 1, 1, 1, 1 };
#define HUD_OPTIONS (sizeof(phOptions) / sizeof(phOptions[0]))
typedef struct { f32 time, bearing; s32 directional; } HudDamage;
typedef struct { s32 index, letter, status; char text[192]; } HudToast;
typedef struct {
    f32 hitTime, toastTime;
    f32 weaponIdle, healthIdle, health, armour;
    s32 observed, weapon;
    s32 headshot, kill, toastCount, mainObjectivesNotified;
    s32 markReady, markFailed; PortMissionMarkState mark; /* Mission Status Mark (FORK-147) */
    HudDamage damage[4];
    HudToast toasts[HUD_TOASTS];
} HudState;
static HudState phState[4];

s32 portHudOptionGet(const char *key, s32 *value)
{
    s32 i;
    if (strcmp(key, "always_crosshair_size") == 0) { *value = portCrosshairSize(); return 1; }
    if (strcmp(key, "ads_crosshair") == 0) { *value = portCrosshairAds(); return 1; }
    if (portReticleOptionGet(key, value)) return 1;
    for (i = 0; i < HUD_OPTIONS; i++) if (strcmp(key, phKeys[i]) == 0) { *value = phOptions[i]; return 1; }
    return 0;
}

s32 portHudOptionSet(const char *key, s32 value)
{
    s32 i, p;
    if (strcmp(key, "always_crosshair_size") == 0) { portCrosshairSizeSet(value); return 1; }
    if (strcmp(key, "ads_crosshair") == 0) { portCrosshairAdsSet(value); return 1; }
    if (portReticleOptionSet(key, value)) return 1;
    for (i = 0; i < HUD_OPTIONS; i++) if (strcmp(key, phKeys[i]) == 0) {
        phOptions[i] = value != 0;
        for (p = 0; p < 4; p++) {
            if (i == 3 || i == 4) phState[p].weaponIdle = 0;
            if (i == 5) phState[p].healthIdle = 0;
        }
        if (!value) for (p = 0; p < 4; p++) {
            if (i == 0) phState[p].hitTime = 0;
            if (i == 6) phState[p].kill = 0;
            if (i == 1) memset(phState[p].damage, 0, sizeof(phState[p].damage));
            if (i == 2) { phState[p].toastCount = 0; phState[p].mainObjectivesNotified = 0; }
        }
        return 1;
    }
    return 0;
}

void portHudReset(s32 player)
{
    /* Mission start (and respawn): icons prepared in the background since
     * launch take over from names from here on. */
    portIconCacheLatch();
    if (player >= 0 && player < 4) memset(&phState[player], 0, sizeof(phState[player]));
    portSprintFeedbackReset(player); /* FORK-006: no indicator or widening carried over */
}

void portHudHit(s32 attacker, s32 headshot, s32 kill)
{
    HudState *h;
    s32 sameBlast;
    if (!phOptions[0] || attacker < 0 || attacker >= 4) return;
    h = &phState[attacker];
    /* A later pellet must not overwrite a headshot or a kill from the same
     * blast: hits within two timer units of the last one share its marker. */
    sameBlast = h->hitTime > (h->kill ? HUD_KILL_TIME : HUD_HIT_TIME) - 2.0f;
    h->headshot = headshot || (sameBlast && h->headshot);
    h->kill = (kill && phOptions[6]) || (sameBlast && h->kill); /* Kill Markers (FORK-106) */
    h->hitTime = h->kill ? HUD_KILL_TIME : HUD_HIT_TIME;
}

void portHudDamage(s32 victim, f32 incomingX, f32 incomingZ)
{
    s32 i, slot = 0;
    HudState *h;
    if (victim < 0 || victim >= 4) return;
    h = &phState[victim];
    h->healthIdle = 0; /* Gauge emphasis is independent of damage indicators. */
    if (!phOptions[1]) return;
    for (i = 1; i < 4; i++) if (h->damage[i].time < h->damage[slot].time) slot = i;
    h->damage[slot].time = 60.0f;
    h->damage[slot].directional = incomingX * incomingX + incomingZ * incomingZ > 0.0001f;
    /* The incoming vector points away from the attacker. Store world bearing
     * so the indicator follows the source when the victim turns. */
    h->damage[slot].bearing = atan2f(-incomingX, -incomingZ);
}

static void phCopyLine(char *out, s32 size, const char *text)
{
    s32 n = 0;
    if (size <= 0) return;
    if (text) while (*text && n < size - 1) {
        char c = *text++;
        if (c == '\n' || c == '\r' || c == '\t') c = ' ';
        out[n++] = c;
    }
    while (n && out[n-1] == ' ') n--;
    out[n] = '\0';
}

/* Objective strings wrap for the briefing screen with a line break followed by
 * an indent; join them into one line with single spaces. */
static void phCopyObjective(char *out, s32 size, const char *text)
{
    s32 i, n = 0;
    phCopyLine(out, size, text);
    if (size <= 0) return;
    for (i = 0; out[i]; i++) if (out[i] != ' ' || (n && out[n-1] != ' ')) out[n++] = out[i];
    out[n] = '\0';
}

static void phCopySmallCaps(char *out, s32 size, const char *text)
{
    s32 i;
    phCopyLine(out, size, text);
    if (size <= 0) return;
    /* Bank Gothic's lowercase glyphs are small capitals. Normalize only this
     * display copy; preserve source spelling and native two-byte glyph codes. */
    for (i = 0; out[i]; i++) {
        if ((u8)out[i] >= 0x80) {
            if (out[i+1]) i++;
        } else if (out[i] >= 'A' && out[i] <= 'Z') out[i] += 'a' - 'A';
    }
}

s32 portHudObjective(s32 index, s32 letter, s32 status, const char *text)
{
    HudState *h = &phState[0];
    HudToast *t;
    s32 i;
    if (!phOptions[2] || getPlayerCount() != 1) return 0;
    for (i = 0; i < h->toastCount; i++) if (h->toasts[i].index == index && h->toasts[i].status == status) return 1;
    if (h->toastCount == HUD_TOASTS) {
        /* Preserve the visible notification; discard the oldest pending one. */
        memmove(&h->toasts[1], &h->toasts[2], sizeof(HudToast) * (HUD_TOASTS - 2));
        h->toastCount--;
    }
    if (!h->toastCount) h->toastTime = HUD_TOAST_LIFETIME;
    t = &h->toasts[h->toastCount++];
    t->index = index; t->letter = letter; t->status = status;
    phCopyObjective(t->text, sizeof(t->text), text);
    return 1;
}

s32 portHudObjectiveQueued(s32 index, s32 status)
{
    const HudState *h = &phState[0];
    s32 i;
    for (i = 0; i < h->toastCount; i++) if (h->toasts[i].index == index && h->toasts[i].status == status) return 1;
    return 0;
}

void portHudObjectiveProgress(s32 stage, s32 difficulty, s32 count,
    struct objective_entry *const *objectives, const OBJECTIVESTATUS *statuses)
{
    HudState *h = &phState[0];
    const s32 ready = portMainObjectivesComplete(stage, difficulty, count, objectives, statuses);
    s32 i;
    h->markReady = ready; h->markFailed = portMissionObjectiveFailed(difficulty, count, objectives, statuses);
    if (!ready) {
        for (i = 0; i < h->toastCount; i++) if (h->toasts[i].index == -1) {
            memmove(&h->toasts[i], &h->toasts[i+1], sizeof(HudToast) * (h->toastCount - i - 1));
            h->toastCount--;
            if (!i) h->toastTime = HUD_TOAST_LIFETIME;
            break;
        }
        h->mainObjectivesNotified = 0; return;
    }
    if (h->mainObjectivesNotified || !phOptions[2] || getPlayerCount() != 1) return;
    /* Queue after pending alerts, so the objective that completed the set is
     * announced before this summary. */
    if (portHudObjective(-1, 0, OBJECTIVESTATUS_COMPLETE, portMainObjectivesNextStep(stage, difficulty, count, objectives)))
        h->mainObjectivesNotified = 1;
}

static void phAdvance(HudState *h, f32 dt)
{
    s32 i;
    if (dt <= 0) return;
    h->weaponIdle = h->weaponIdle + dt < 240 ? h->weaponIdle + dt : 240;
    h->healthIdle = h->healthIdle + dt < 240 ? h->healthIdle + dt : 240;
    h->hitTime = h->hitTime > dt ? h->hitTime - dt : 0;
    for (i = 0; i < 4; i++) h->damage[i].time = h->damage[i].time > dt ? h->damage[i].time - dt : 0;
    while (h->toastCount && dt > 0) {
        if (dt < h->toastTime) { h->toastTime -= dt; break; }
        dt -= h->toastTime;
        memmove(&h->toasts[0], &h->toasts[1], sizeof(HudToast) * --h->toastCount);
        h->toastTime = HUD_TOAST_LIFETIME;
    }
}

static void phObserve(HudState *h, s32 weapon, f32 health, f32 armour)
{
    if (!h->observed || h->weapon != weapon) h->weaponIdle = 0;
    if (!h->observed || h->health != health || h->armour != armour) h->healthIdle = 0;
    h->weapon = weapon; h->health = health; h->armour = armour; h->observed = 1;
}

/* Hold full emphasis for three seconds, then ease to the idle style over one. */
static f32 phQuietScale(f32 idle, f32 quiet)
{
    f32 t = (idle-180.0f)/60.0f;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    t = t*t*(3.0f-2.0f*t);
    return 1.0f + (quiet-1.0f)*t;
}

static u32 phOpacity(u32 rgba, f32 opacity)
{
    return (rgba & 0xffffff00u) | (u32)((rgba & 255)*opacity+0.5f);
}

/* Fade over the last 300 ms of an alert's lifetime, so its timing is unchanged. */
static f32 phToastOpacity(f32 time)
{
    return time < HUD_TOAST_FADE ? time / HUD_TOAST_FADE : 1.0f;
}

#ifdef GE_VIDEO
#include "port_hud_audit.inl"
#endif

void portHudTick(void)
{
    const s32 p = get_cur_playernum();
    if (p < 0 || p >= 4 || !portBondControlsLive() || !g_CurrentPlayer) return;
    phAdvance(&phState[p], g_GlobalTimerDelta);
    /* A pair counts as its own selection, so the caption returns for X -> X x2. */
    phObserve(&phState[p], getCurrentPlayerWeaponId(GUNRIGHT) | getCurrentPlayerWeaponId(GUNLEFT) << 8,
        g_CurrentPlayer->bondhealth, g_CurrentPlayer->bondarmour);
#ifdef GE_VIDEO
    phVisualAudit(p);
#endif
}

/* Keep the strip independent of Ammo On Screen and its damage blink. */
s32 portHudWeaponStripShown(void)
{
    return phOptions[3] && portBondControlsLive() && g_CurrentPlayer
        && !g_CurrentPlayer->mpmenuon && !g_CurrentPlayer->hudmessoff;
}

s32 portHudWeaponStripTopInset(void)
{
    return portHudStripTopInset(phOptions[4] && portIconCacheReady());
}

s32 portHudAlwaysHealthShown(void)
{
    return phOptions[5] && portBondControlsLive() && g_CurrentPlayer
        && !g_CurrentPlayer->bonddead && !g_CurrentPlayer->mpmenuon && !g_CurrentPlayer->hudmessoff;
}

void portHudStyleGauge(struct damage_display_val *vertices, s32 count)
{
    const s32 p = get_cur_playernum();
    f32 thickness, opacity;
    s32 i;
    if (!portHudAlwaysHealthShown() || p < 0 || p >= 4) return;
    /* Slimmer even when emphasized; quiet gauges retain only a fine trace. */
    thickness = phQuietScale(phState[p].healthIdle, 0.2f / 0.75f) * 0.75f;
    opacity = phQuietScale(phState[p].healthIdle, 0.25f);
    for (i = 0; i+1 < count; i += 2) {
        struct damage_display_val *a = &vertices[i], *b = &vertices[i+1];
        const f32 cx = (a->pos.x+b->pos.x)*0.5f, cz = (a->pos.z+b->pos.z)*0.5f;
        a->pos.x = (s16)(cx+(a->pos.x-cx)*thickness);
        b->pos.x = (s16)(cx+(b->pos.x-cx)*thickness);
        a->pos.z = (s16)(cz+(a->pos.z-cz)*thickness);
        b->pos.z = (s16)(cz+(b->pos.z-cz)*thickness);
        a->colour.a = (u8)(a->colour.a*opacity+0.5f);
        b->colour.a = (u8)(b->colour.a*opacity+0.5f);
    }
}

static s32 phWeaponIcon(s32 item)
{
    if (item == ITEM_TANKSHELLS) return portIconAvailable(PORT_ICON_TANK) ? PORT_ICON_TANK : -1;
    if (item == ITEM_UNARMED || item == ITEM_FIST) {
        const s32 variant = 32 + portWardrobeVariant(g_CurrentPlayer->bondtype, fileGetBondForCurrentFolder());
        if (portHudRifleButt()) return portIconAvailable(PORT_ICON_RIFLE_BUTT) ? PORT_ICON_RIFLE_BUTT : -1;
        if (portIconAvailable(variant)) return variant;
    }
    return item >= 0 && item < 32 && portIconAvailable(item) ? item : -1;
}

static s32 phStripStart(s32 count, s32 selected, s32 slots)
{
    s32 start = selected < 0 ? 0 : selected - (slots - 1) / 2; /* two cards: the selected one, then the next */
    if (start > count - slots) start = count - slots;
    return start < 0 ? 0 : start;
}

static f32 phDamageAngle(const HudDamage *damage, f32 heading)
{
    /* Bond's screen-right basis is (-cos(theta), -sin(theta)). Reverse the
     * world bearing's handedness for screen space; cosine keeps front/back. */
    return -damage->bearing - heading * HUD_PI / 180.0f;
}

static Gfx *phVector(Gfx *g, s32 shape, f32 x, f32 y, f32 sx, f32 sy, f32 start, f32 end, u32 rgba)
{
    const f32 values[] = {x, y, sx, sy, start, end};
    s32 i;
    if (dynGetFreeGfx2(g) < 516) return g;
    g->words.w0 = ((u32)0x71 << 24) | shape; /* G_HUD_VECTOR_EXT */
    g->words.w1 = rgba;
    g++;
    for (i = 0; i < 6; i += 2) {
#if IS_64_BIT
        /* PORT (LP64-005): whole words, so a word's upper half is zero
         * rather than what the buffer held */
        u32 bits[2];
        memcpy(bits, &values[i], sizeof(bits));
        g->words.w0 = bits[0];
        g->words.w1 = bits[1];
#else
        memcpy(&g->words.w0, &values[i], sizeof(f32));
        memcpy(&g->words.w1, &values[i+1], sizeof(f32));
#endif
        g++;
    }
    return g;
}

#if IS_64_BIT
/* PORT (LP64-005): the hit marker's two commands at 64 bits, whole words as
 * phVector; the 32-bit build keeps its original lines in portHudDraw. */
static Gfx *phHitMarker(Gfx *g, f32 x, f32 y, u32 color)
{
    u32 bits[2];
    if (dynGetFreeGfx2(g) < 514) return g;
    g->words.w0 = (u32)0x70 << 24; /* G_HITMARKER_EXT */
    g->words.w1 = color;
    g++;
    memcpy(&bits[0], &x, sizeof(x));
    memcpy(&bits[1], &y, sizeof(y));
    g->words.w0 = bits[0];
    g->words.w1 = bits[1];
    g++;
    return g;
}
#endif

Gfx *portHudReticle(Gfx *g, f32 x, f32 y, f32 scaleX, f32 scaleY, u32 color, s32 ring)
{
    if (scaleX <= 0 || scaleY <= 0) return g;
    return phVector(g, ring ? 2 : 1, x, y, scaleX, scaleY, portReticleDrawCode(ring), /* arm ends, shading */
                    ring ? portReticleWeightUnits() : portCrosshairWeightUnits(), color);   /* and the weights */
}

/* The small cross with its arms in dashes marching outward by `phase`
 * (native units): the Arc Impact Crosshair on an impact out of sight
 * (FORK-069). */
Gfx *portHudReticleDashed(Gfx *g, f32 x, f32 y, f32 scaleX, f32 scaleY, u32 color, f32 phase)
{
    if (scaleX <= 0 || scaleY <= 0) return g;
    return phVector(g, 8, x, y, scaleX, scaleY, phase, 0, color);
}

/* Quarter-pixel fills permit translucent rectangles without textures. */
static Gfx *phRect(Gfx *g, f32 x, f32 y, f32 w, f32 h, u32 rgba)
{
    s32 x0 = (s32)(x * 4), y0 = (s32)(y * 4);
    s32 x1 = (s32)((x + w) * 4), y1 = (s32)((y + h) * 4);
    if (dynGetFreeGfx2(g) < 520) return g;
    gDPPipeSync(g++);
    gDPSetCycleType(g++, G_CYC_1CYCLE);
    gDPSetRenderMode(g++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(g++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(g++, 0, 0, rgba >> 24, rgba >> 16, rgba >> 8, rgba);
    g->words.w0 = ((u32)G_FILLRECT << 24) | ((x1 & 0xfff) << 12) | (y1 & 0xfff);
    g->words.w1 = ((x0 & 0xfff) << 12) | (y0 & 0xfff);
    return g + 1;
}

/* Centred on x and kept between left and right when right > left. */
static Gfx *phTextAligned(Gfx *g, const char *text, s32 x, s32 y, f32 scale, u32 color, s32 maxWidth, s32 left, s32 right)
{
    char line[196];
    s32 h, w;
    if (!ptrFontBankGothicChars || !ptrFontBankGothic || maxWidth <= 0) return g;
    phCopyLine(line, sizeof(line)-2, text);
    portTextScale(scale);
    for (;;) {
        textMeasure(&h, &w, line, ptrFontBankGothicChars, ptrFontBankGothic, 0);
        if (w <= maxWidth || !line[0]) break;
        line[strlen(line)-1] = '\0';
    }
    if (right > left) {
        x -= w/2;
        if (x+w > right) x = right-w;
        if (x < left) x = left;
    }
    strcat(line, "\n");
    if (dynGetFreeGfx2(g) < 540 + (s32)strlen(line)*12) { portTextScale(1); return g; }
    g = microcode_constructor(g);
    /* Only plain textRender shares portTextScale with textMeasure. */
    g = textRender(g, &x, &y, line, ptrFontBankGothicChars, ptrFontBankGothic,
        color, viGetX(), viGetY(), 0, 0);
    portTextScale(1.0f);
    return g;
}

static Gfx *phText(Gfx *g, const char *text, s32 x, s32 y, f32 scale, u32 color, s32 maxWidth)
{
    return phTextAligned(g, text, x, y, scale, color, maxWidth, 0, 0);
}

/* A pair card shows both guns: the left hand's behind and up-left, the right
 * hand's in front. Identical doubles add an "x2" badge in the free corner. */
static Gfx *phDrawCard(Gfx *g, const HudWeapon *cards, s32 n, const HudWeapon *card, f32 x, f32 y, s32 active, f32 opacity)
{
    const f32 scale = 0.7f;
    const s32 pair = card->left != ITEM_UNARMED, doubles = card->left == card->item;
    const s32 icon = phOptions[4] ? phWeaponIcon(card->item) : -1;
    const s32 back = pair && phOptions[4] ? phWeaponIcon(card->left) : -1;
    const u32 text = phOpacity(active ? 0xf2ffdcff : 0xc3ccd4ff, opacity);
    char name[64];
    g = phRect(g, x, y, 52*scale, 17*scale, phOpacity(active ? 0x53683cce : 0x10171cb0, opacity));
    if (active) g = phRect(g, x, y+15*scale, 52*scale, 2*scale, phOpacity(0xd7f3a9ff, opacity));
    if (icon >= 0 && (!pair || back >= 0)) {
        /* Native 512x160 RGBA model renders, with their original colours. */
        if (!pair) return phVector(g, 4, x+2*scale, y+scale, 48*scale, 14*scale, icon, 0, phOpacity(0xffffffff, opacity));
        g = phVector(g, 4, x+scale, y+0.5f*scale, 35*scale, 11*scale, back, 0, phOpacity(0xa8a8a8ff, opacity));
        g = phVector(g, 4, x+16*scale, y+4*scale, 35*scale, 11*scale, icon, 0, phOpacity(0xffffffff, opacity));
    } else if (pair && !doubles) {
        portHudWeaponItemName(cards, n, card->left, name, sizeof(name));
        g = phText(g, name, (s32)(x+3*scale+0.5f), (s32)(y+1.5f*scale+0.5f), 0.5f*scale, text, (s32)(46*scale));
        portHudWeaponItemName(cards, n, card->item, name, sizeof(name));
        return phText(g, name, (s32)(x+3*scale+0.5f), (s32)(y+8*scale+0.5f), 0.5f*scale, text, (s32)(46*scale));
    } else {
        portHudWeaponItemName(cards, n, card->item, name, sizeof(name));
        g = phText(g, name, (s32)(x+3*scale+0.5f), (s32)(y+4*scale+0.5f), 0.65f*scale, text, (s32)((doubles ? 34 : 46)*scale));
    }
    return doubles ? phText(g, "x2", (s32)(x+40*scale+0.5f), (s32)(y+scale+0.5f), 0.5f*scale, text, (s32)(11*scale)) : g;
}

static Gfx *phDrawStrip(Gfx *g)
{
    HudWeapon weapons[HUD_WEAPONS];
    s32 selected, n = portHudWeapons(weapons, HUD_WEAPONS, &selected);
    const f32 scale = PORT_HUD_STRIP_SCALE, pitch = PORT_HUD_STRIP_PITCH;
    const HudStripLayout layout = portHudStripLayout(n, phOptions[4] && portIconCacheReady());
    const s32 slots = layout.slots;
    const f32 x = layout.x, y = layout.y;
    s32 i, start;
    const f32 opacity = phQuietScale(phState[get_cur_playernum()].weaponIdle, 0.1f); /* idle: 10% */
    const f32 captionOpacity = phQuietScale(phState[get_cur_playernum()].weaponIdle, 0.0f);
    char label[64];
    if (!n || slots < 1) return g;
    start = phStripStart(n, selected, slots);
    for (i = 0; i < slots; i++)
        g = phDrawCard(g, weapons, n, &weapons[start+i], x + i*pitch, y, start + i == selected, opacity);
    if (start && layout.labels) {
        snprintf(label, sizeof(label), "+%d", start);
        g = phText(g, label, (s32)(x-17*scale+0.5f), (s32)(y+5*scale+0.5f), 0.6f*scale, phOpacity(0xc3ccd4ff, opacity), (s32)(17*scale));
    }
    if (start+slots < n && layout.labels) {
        snprintf(label, sizeof(label), "+%d", n-start-slots);
        g = phText(g, label, (s32)(x+slots*pitch+2*scale+0.5f), (s32)(y+5*scale+0.5f), 0.6f*scale, phOpacity(0xc3ccd4ff, opacity), (s32)(18*scale));
    }
    if (phOptions[4] && selected >= 0 && phWeaponIcon(weapons[selected].item) >= 0 && captionOpacity > 0) {
        const s32 center = (s32)(x+(selected-start)*pitch+26*scale+0.5f);
        const s32 top = (s32)layout.captionY, left = (s32)layout.left, right = (s32)layout.right;
        const s32 maxWidth = right - left < 96 ? right - left : 96;
        char name[132];
        portHudWeaponName(weapons, n, &weapons[selected], name, sizeof(name));
        /* Shift after viewport/HUD scaling: one physical framebuffer pixel. */
        gDPNoOpTag(g++, portHudTextOffsetTag(1, 1));
        g = phTextAligned(g, name, center, top, 0.5f,
            phOpacity(0x000000dd, captionOpacity), maxWidth, left, right);
        gDPNoOpTag(g++, portHudTextOffsetTag(0, 0));
        g = phTextAligned(g, name, center, top, 0.5f,
            phOpacity(0xf2ffdcff, captionOpacity), maxWidth, left, right);
    }
    return g;
}

Gfx *portHudPanel(Gfx *g, f32 x, f32 y, f32 w, f32 h, u32 color)
{
    return x < 0 ? phVector(g, 5, x, y, w, h, 0, 0, color) : phRect(g, x, y, w, h, color); /* a fill rectangle cannot start left of the 4:3 band */
}

Gfx *portHudLabel(Gfx *g, const char *text, s32 x, s32 y, f32 scale, u32 color, s32 maxWidth)
{
    return phText(g, text, x, y, scale, color, maxWidth);
}

Gfx *portHudEllipse(Gfx *g, f32 x, f32 y, f32 radiusX, f32 radiusY, f32 angle, f32 outline, u32 color)
{
    return phVector(g, 7, x, y, radiusX, radiusY, angle, outline, color);
}

Gfx *portHudChevrons(Gfx *g, f32 x, f32 y, f32 halfHeight, f32 stroke, u32 color)
{
    return phVector(g, 9, x, y, halfHeight, stroke, 0, 0, color);
}

#include "port_hud_mission_mark.inl"

Gfx *portHudDraw(Gfx *g)
{
    const s32 p = get_cur_playernum();
    HudState *h;
    s32 i;
    f32 cx, cy;
    if (p == 0 || getPlayerCount() == 1) portHudObjectiveCardBottom(0); /* until the card draws below */
    if (p < 0 || p >= 4 || !portBondControlsLive() || !g_CurrentPlayer
        || g_CurrentPlayer->hudmessoff || g_CurrentPlayer->mpmenuon
        || !ptrFontBankGothic || !ptrFontBankGothicChars) return g;
    h = &phState[p];
    cx = viGetViewLeft() + viGetViewWidth() * 0.5f;
    cy = viGetViewTop() + viGetViewHeight() * 0.5f;
#ifdef GE_VIDEO
    phAuditDraw(p, h, cx, cy, g);
#endif
    if (phOptions[3]) g = phDrawStrip(g);
    g = portNoclipDrawLabel(g); /* FORK-072 */
    g = portSprintIndicatorDraw(g); /* FORK-006 */
    if (phOptions[2] && h->toastCount && getPlayerCount() == 1) {
        const HudToast *t = &h->toasts[0];
        const s32 complete = t->status == OBJECTIVESTATUS_COMPLETE;
        const s32 failed = t->status == OBJECTIVESTATUS_FAILED;
        const f32 opacity = phToastOpacity(h->toastTime);
        const u32 color = phOpacity(complete ? 0xb9ed9fff : failed ? 0xff9d91ff : 0xf0d994ff, opacity);
        const s32 w = viGetViewWidth() - 16, x = viGetViewLeft()+8, y = portHudObjectiveTop(); /* FORK-147's grid */
        char title[64], description[sizeof(t->text)];
        phCopySmallCaps(description, sizeof(description), t->text);
        if (t->index < 0) snprintf(title, sizeof(title), "ALL MAIN OBJECTIVES COMPLETE");
        else snprintf(title, sizeof(title), "OBJECTIVE %c %s", 'A'+t->letter,
            complete ? "COMPLETED" : failed ? "FAILED" : "UPDATED");
        portHudObjectiveCardBottom(y + 30); /* the corner layout's reserved top (port_mission_clock.c) */
        g = phRect(g, x, y, w, 30, phOpacity(0x10171ae6, opacity));
        g = phRect(g, x, y, 2, 30, color);
        g = phText(g, title, x+7, y+4, 0.8f, color, w-26); /* the Mission Status Mark has the right end */
        g = phText(g, description, x+7, y+17, 0.75f, phOpacity(0xe1e5eaff, opacity), w-26);
    }
    g = phDrawMissionMark(g, h); /* FORK-147: over the card */
    for (i = 0; phOptions[1] && i < 4; i++) if (h->damage[i].time > 0) {
        const HudDamage *d = &h->damage[i];
        const f32 a = phDamageAngle(d, g_CurrentPlayer->vv_theta);
        const u32 color = 0xff514400 | (u32)((d->time < 20 ? d->time / 20 : 1) * 220);
        if (!d->directional) {
            g = phRect(g, viGetViewLeft()+7, cy-14, 2, 28, color);
            g = phRect(g, viGetViewLeft()+viGetViewWidth()-9, cy-14, 2, 28, color);
        } else {
            /* Shared curve renderer: preserve the direction and ellipse. */
            g = phVector(g, 3, cx, cy, 47, 34, a-HUD_PI*0.5f-0.26f, a-HUD_PI*0.5f+0.26f, color);
        }
    }
    if (phOptions[0] && h->hitTime > 0) {
        f32 x = g_CurrentPlayer->crosshair_angle.x, y = g_CurrentPlayer->crosshair_angle.y;
        /* White, gold for a headshot, red for a kill (which wins over gold). */
        const u32 color = (h->kill ? 0xf5222d00 : h->headshot ? 0xf6cf7900 : 0xf1f5f900) | (u32)((h->hitTime < 5 ? h->hitTime/5 : 1) * 255);
        if (portAdsActive()) { x = cx; y = cy; }
#if IS_64_BIT
        g = phHitMarker(g, x, y, color);
#else
        if (dynGetFreeGfx2(g) >= 514) {
            /* G_HITMARKER_EXT (gbiex_compat.h): the PC renderer draws continuous
             * feathered lines, preserving fractional aim positions at any scale. */
            g->words.w0 = (u32)0x70 << 24; /* G_HITMARKER_EXT */
            g->words.w1 = color;
            g++;
            memcpy(&g->words.w0, &x, sizeof(x));
            memcpy(&g->words.w1, &y, sizeof(y));
            g++;
        }
#endif
    }
    return combiner_bayer_lod_perspective(g);
}
