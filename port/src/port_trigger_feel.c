/* DualSense adaptive triggers (FORK-127): weapon classes, how the settings
 * change each class's pull, and the controller's effect bytes. The byte
 * layouts follow the community's published DualSense trigger effect notes
 * (modes 0x05, 0x25 and 0x26); Task 7 of the plan confirms them on a pad. */
#include <ultra64.h>
#include <bondconstants.h>

#include "port_trigger_feel.h"

#define TRIG_ZONES 10
#define TRIG_STRENGTH_MAX 8
#define TRIG_RATTLE_STRENGTH 4
#define TRIG_RATTLE_HZ_MIN 1
#define TRIG_RATTLE_HZ_MAX 40
/* A break's zones stay inside this range, so a shifted pull keeps some
 * travel before the resistance and some after the break. */
#define TRIG_ZONE_FIRST 2
#define TRIG_ZONE_LAST 8

#define DS5_MODE_OFF 0x05
#define DS5_MODE_WEAPON 0x25
#define DS5_MODE_VIBRATION 0x26

typedef struct
{
    uint8_t start;
    uint8_t end;
    uint8_t strength;
} TrigPull;

/* Standard strength, Middle break. Indexed by PortTrigClass; FREE unused. */
static const TrigPull kPulls[] = {
    {0, 0, 0}, /* FREE */
    {4, 6, 5}, /* PISTOL */
    {4, 6, 6}, /* RIFLE */
    {3, 6, 8}, /* SHOTGUN */
    {3, 7, 8}, /* LAUNCHER */
};

PortTrigClass portTrigClassForItem(int32_t item)
{
    switch (item)
    {
        case ITEM_WPPK:
        case ITEM_WPPKSIL:
        case ITEM_TT33:
        case ITEM_RUGER:
        case ITEM_GOLDENGUN:
        case ITEM_SILVERWPPK:
        case ITEM_GOLDWPPK:
        case ITEM_FLAREPISTOL:
        case ITEM_TASER:
        case ITEM_PITONGUN:
            return PORT_TRIG_PISTOL;
        case ITEM_SKORPION:
        case ITEM_AK47:
        case ITEM_UZI:
        case ITEM_MP5K:
        case ITEM_MP5KSIL:
        case ITEM_SPECTRE:
        case ITEM_M16:
        case ITEM_FNP90:
        case ITEM_SNIPERRIFLE:
        case ITEM_LASER:
        case ITEM_WATCHLASER:
            return PORT_TRIG_RIFLE;
        case ITEM_SHOTGUN:
        case ITEM_AUTOSHOT:
            return PORT_TRIG_SHOTGUN;
        case ITEM_GRENADELAUNCH:
        case ITEM_ROCKETLAUNCH:
        case ITEM_TANKSHELLS:
            return PORT_TRIG_LAUNCHER;
        default:
            return PORT_TRIG_FREE;
    }
}

/* Light halves a Standard strength and Heavy adds half again, rounding up. */
static uint8_t trigScaleStrength(int32_t strength, int32_t level)
{
    int32_t scaled = strength;
    if (level == 1) scaled = (strength + 1) / 2;
    if (level >= 3) scaled = (3 * strength + 1) / 2;
    if (scaled > TRIG_STRENGTH_MAX) scaled = TRIG_STRENGTH_MAX;
    if (scaled < 1) scaled = 1;
    return (uint8_t) scaled;
}

static int32_t trigClampZone(int32_t zone, int32_t lo, int32_t hi)
{
    if (zone < lo) return lo;
    if (zone > hi) return hi;
    return zone;
}

static PortTrigFx trigOff(void)
{
    const PortTrigFx off = {PORT_TRIG_FX_OFF, 0, 0, 0, 0};
    return off;
}

PortTrigFx portTrigWeaponFx(PortTrigClass c, const PortTrigSettings *s)
{
    if (c <= PORT_TRIG_FREE || c > PORT_TRIG_LAUNCHER || s->level <= 0)
        return trigOff();

    const TrigPull *pull = &kPulls[c];
    const int32_t start = trigClampZone(pull->start + s->breakShift,
                                        TRIG_ZONE_FIRST, TRIG_ZONE_LAST - 1);
    const int32_t end = trigClampZone(pull->end + s->breakShift, start + 1,
                                      TRIG_ZONE_LAST);
    PortTrigFx fx = {PORT_TRIG_FX_WEAPON, (uint8_t) start, (uint8_t) end,
                     trigScaleStrength(pull->strength, s->level), 0};
    return fx;
}

PortTrigFx portTrigTickFx(const PortTrigSettings *s)
{
    if (s->level <= 0) return trigOff();
    PortTrigFx fx = {PORT_TRIG_FX_VIBRATION, 0, TRIG_ZONES - 1,
                     trigScaleStrength(portReloadFeelFigures()->tickStrength,
                                       s->level),
                     (uint8_t) portReloadFeelFigures()->tickHz};
    return fx;
}

PortTrigFx portTrigRattleFx(PortTrigClass c, const PortTrigSettings *s,
                            int32_t shotsPerSecond)
{
    const PortTrigFx weapon = portTrigWeaponFx(c, s);
    if (weapon.mode == PORT_TRIG_FX_OFF || !s->rattle) return weapon;

    int32_t hz = shotsPerSecond;
    if (hz < TRIG_RATTLE_HZ_MIN) hz = TRIG_RATTLE_HZ_MIN;
    if (hz > TRIG_RATTLE_HZ_MAX) hz = TRIG_RATTLE_HZ_MAX;
    PortTrigFx fx = {PORT_TRIG_FX_VIBRATION, weapon.end, TRIG_ZONES - 1,
                     trigScaleStrength(TRIG_RATTLE_STRENGTH, s->level),
                     (uint8_t) hz};
    return fx;
}

int32_t portTrigFxEqual(const PortTrigFx *a, const PortTrigFx *b)
{
    if (a->mode != b->mode) return 0;
    if (a->mode == PORT_TRIG_FX_OFF) return 1;
    if (a->start != b->start || a->strength != b->strength) return 0;
    if (a->mode == PORT_TRIG_FX_WEAPON) return a->end == b->end;
    return a->frequency == b->frequency;
}

void portTrigEncodeDs5(const PortTrigFx *fx, uint8_t out[11])
{
    for (int i = 0; i < 11; i++) out[i] = 0;

    if (fx->mode == PORT_TRIG_FX_WEAPON)
    {
        const uint16_t mask = (uint16_t) ((1u << fx->start) | (1u << fx->end));
        out[0] = DS5_MODE_WEAPON;
        out[1] = (uint8_t) mask;
        out[2] = (uint8_t) (mask >> 8);
        out[3] = (uint8_t) (fx->strength - 1);
        return;
    }
    if (fx->mode == PORT_TRIG_FX_VIBRATION)
    {
        uint16_t mask = 0;
        uint32_t amplitudes = 0;
        for (uint32_t z = fx->start; z < TRIG_ZONES; z++)
        {
            mask |= (uint16_t) (1u << z);
            amplitudes |= (uint32_t) ((fx->strength - 1) & 7) << (3 * z);
        }
        out[0] = DS5_MODE_VIBRATION;
        out[1] = (uint8_t) mask;
        out[2] = (uint8_t) (mask >> 8);
        out[3] = (uint8_t) amplitudes;
        out[4] = (uint8_t) (amplitudes >> 8);
        out[5] = (uint8_t) (amplitudes >> 16);
        out[6] = (uint8_t) (amplitudes >> 24);
        out[9] = fx->frequency;
        return;
    }
    out[0] = DS5_MODE_OFF;
}

uint16_t portTrigZoneAxis(int32_t zone)
{
    const int32_t z = trigClampZone(zone, 0, TRIG_ZONES - 1);
    return (uint16_t) (z * 32767 / (TRIG_ZONES - 1));
}

/* Measured on the owner's DualSense (2026-12-11, USB and Bluetooth): the
 * click comes up to about two thirds of a zone past the end zone's axis
 * value, and the trigger then falls freely, so the shot is taken a zone
 * past the end and never before the click. */
uint16_t portTrigFireAxis(const PortTrigFx *pull)
{
    return portTrigZoneAxis(pull->end + 1);
}

void portTrigPadForget(PortTrigPad *pad)
{
    const PortTrigPad cleared = {{PORT_TRIG_FX_OFF, 0, 0, 0, 0},
                                 {PORT_TRIG_FX_OFF, 0, 0, 0, 0}, 0, 0, 0, 0, 0, 0, 0};
    *pad = cleared;
}

/* A held dual-wield fire with guns that are not automatic: the game fires
 * each as its recoil ends, about this often (tuned on the pad, FORK-127). */
#define TRIG_DUAL_HOLD_HZ 8

void portTrigApplyDualHold(PortTrigGun *gun, int32_t held, int32_t anyFiring)
{
    if (!held || !(gun->canFire || anyFiring)) return;
    gun->autoFiring = 1;
    if (gun->shotsPerSecond <= 0) gun->shotsPerSecond = TRIG_DUAL_HOLD_HZ;
}

static PortTrigFx trigWantedFx(const PortTrigInput *in, PortTrigClass c,
                               const PortTrigSettings *s)
{
    if (!in->dualsense || !in->inPlay || !in->hasFireAxis) return trigOff();
    /* Automatic fire rattles through the waits between its shots. */
    if (in->gun.autoFiring)
        return portTrigRattleFx(c, s, in->gun.shotsPerSecond);
    if (!in->gun.canFire) return trigOff();
    return portTrigWeaponFx(c, s);
}

/* A finger already past the break must not fire a gun whose break it never
 * felt: one pulled while the trigger was slack (a reload, a draw), one whose
 * pull just changed, or another gun in hand (a switch, even through slack).
 * A hold that broke a felt break and waits through the same gun's slack
 * between shots, or its reload, stays down. `fx` is the trigger's own
 * effect: Reload Feel's tick plays over it and changes none of this. */
static int32_t trigPullChanged(const PortTrigPad *pad, const PortTrigInput *in,
                               const PortTrigFx *fx)
{
    if (pad->haveSent && in->gun.loadout != pad->loadout) return 1;
    if (fx->mode != PORT_TRIG_FX_WEAPON || !pad->haveSent) return 0;
    if (pad->lastPull.mode == PORT_TRIG_FX_OFF) return pad->downInSlack;
    if (pad->lastPull.mode == PORT_TRIG_FX_VIBRATION) return 0;
    return !portTrigFxEqual(&pad->lastPull, fx);
}

/* Apple's status, where the pad reports it, says exactly when the break
 * gave; the position table is the fallback. A full pull always fires, so a
 * status that never arrives cannot lock the gun. */
static int32_t trigPastBreak(const PortTrigInput *in, const PortTrigFx *pull)
{
    if (in->apple == PORT_TRIG_APPLE_FIRED) return 1;
    if (in->axis >= portTrigZoneAxis(TRIG_ZONES - 1)) return 1;
    if (in->apple == PORT_TRIG_APPLE_NONE) return 0;
    return in->axis >= portTrigFireAxis(pull);
}

/* Let back below the pull's start. Where Apple's status still says Fired,
 * the pad has not reset its break yet and the next pull would have no
 * resistance, so the trigger must come back nearly to rest (zone 1); any
 * trigger at rest counts, so a status that never resets cannot lock the
 * gun. */
static int32_t trigReleased(const PortTrigInput *in, const PortTrigFx *pull)
{
    if (in->axis < portTrigZoneAxis(1)) return 1;
    if (in->apple == PORT_TRIG_APPLE_FIRED) return 0;
    return in->axis < portTrigZoneAxis(pull->start);
}

static int32_t trigLatchUpdate(PortTrigPad *pad, const PortTrigInput *in,
                               const PortTrigFx *pull, const PortTrigFx *fx)
{
    if (trigReleased(in, pull))
    {
        pad->down = 0;
        pad->armed = 1;
        pad->downInSlack = 0;
    }
    else if (pad->armed && trigPastBreak(in, pull))
    {
        pad->down = 1;
        pad->armed = 0;
        pad->downInSlack = fx->mode == PORT_TRIG_FX_OFF;
    }
    return pad->down;
}

PortTrigOutput portTrigPadUpdate(PortTrigPad *pad, const PortTrigInput *in,
                                 const PortTrigSettings *s)
{
    const PortTrigClass c = portTrigClassForItem(in->gun.item);
    /* The break's zones hold even while the trigger is slack or rattling,
     * so the shot lands at the same place. */
    const PortTrigFx pull = portTrigWeaponFx(c, s);
    PortTrigOutput out;

    /* The trigger's own effect; Reload Feel's tick replaces it on the pad
     * for a moment but the latch below goes by it alone. */
    const PortTrigFx own = trigWantedFx(in, c, s);
    const int32_t ticking = in->tick && in->dualsense && in->inPlay &&
                            in->hasFireAxis;
    out.fx = ticking ? portTrigTickFx(s) : own;
    /* A first Off clears what an earlier run may have left on the pad, but
     * with the feature off nothing is written: over Bluetooth SDL's first
     * effect switches the pad into its enhanced reports. */
    out.send = pad->haveSent ? !portTrigFxEqual(&pad->lastSent, &out.fx)
                             : (s->level > 0 || out.fx.mode != PORT_TRIG_FX_OFF);

    const int32_t latched = in->dualsense && in->inPlay && in->hasFireAxis &&
                            pull.mode == PORT_TRIG_FX_WEAPON;
    if (latched && (!pad->latched || trigPullChanged(pad, in, &own)))
    {
        pad->down = 0;
        pad->armed = 0;
        pad->downInSlack = 0;
    }
    /* A gun that is not automatic took its shot: the game would fire it
     * again as soon as it is ready if the trigger stayed down, with no click
     * to feel, so the pull counts as released until the trigger comes back
     * below the start and through the break again. A pull on an empty gun
     * (never ready) still reaches the game, which reloads on it. */
    if (latched && pad->latched && pad->down && pad->ready &&
        !in->gun.canFire && !in->gun.automatic && !in->gun.autoFiring)
    {
        pad->down = 0;
    }
    pad->latched = latched;
    out.fireDown = latched ? trigLatchUpdate(pad, in, &pull, &own)
                           : in->axis > in->threshold;

    pad->lastSent = out.fx;
    pad->lastPull = own;
    pad->haveSent = 1;
    pad->loadout = in->gun.loadout;
    pad->ready = in->gun.canFire;
    return out;
}

typedef struct
{
    PortTrigGun gun;
    int32_t slot; /* -1 when fire is not on a trigger-capable button */
    uint16_t mask;
    int32_t triggerClick; /* Reload Feel: gun ticks left to take a click */
    int32_t padClick;
} TrigPlayerNote;

static TrigPlayerNote sNotes[PORT_TRIG_PLAYERS];

static int32_t trigPlayerValid(int32_t player)
{
    return player >= 0 && player < PORT_TRIG_PLAYERS;
}

void portTrigNotesReset(void)
{
    for (int32_t p = 0; p < PORT_TRIG_PLAYERS; p++)
    {
        const TrigPlayerNote cleared = {{ITEM_UNARMED, 0, 0, 0, 0, 0}, -1, 0, 0, 0};
        sNotes[p] = cleared;
    }
}

/* Gun ticks a click waits to be taken, counting the one that noted it: a
 * click no pad takes (a keyboard player) is dropped, not felt later. */
#define TRIG_CLICK_TICKS 3

static void trigAgeClick(int32_t *flag)
{
    if (*flag > 0) (*flag)--;
}

void portTrigNoteGun(int32_t player, const PortTrigGun *gun)
{
    if (!trigPlayerValid(player)) return;
    sNotes[player].gun = *gun;
    trigAgeClick(&sNotes[player].triggerClick);
    trigAgeClick(&sNotes[player].padClick);
}

void portTrigNoteClick(int32_t player)
{
    if (!trigPlayerValid(player)) return;
    sNotes[player].triggerClick = TRIG_CLICK_TICKS;
    sNotes[player].padClick = TRIG_CLICK_TICKS;
}

static int32_t trigTake(int32_t *flag)
{
    const int32_t was = *flag > 0;
    *flag = 0;
    return was;
}

int32_t portTrigTakeTriggerClick(int32_t player)
{
    return trigPlayerValid(player) && trigTake(&sNotes[player].triggerClick);
}

int32_t portTrigTakePadClick(int32_t player)
{
    return trigPlayerValid(player) && trigTake(&sNotes[player].padClick);
}

const PortReloadFeelFigures g_PortReloadFeelShipped = {
    102, 80, 458, 80, 0x9000, 0x3000, 8, 30, 1, 1,
};

#ifndef GE_RUMBLE_LAB
const PortReloadFeelFigures *portReloadFeelFigures(void)
{
    return &g_PortReloadFeelShipped;
}
#endif

/* The two pulses in time order: a pulse 2 set to start before pulse 1
 * plays first. */
static void trigClickOrder(const PortReloadFeelFigures *f, int32_t start[2], int32_t len[2])
{
    const int32_t swap = f->secondMs < f->firstMs;
    start[0] = swap ? f->secondMs : f->firstMs;
    len[0] = swap ? f->secondLen : f->firstLen;
    start[1] = swap ? f->firstMs : f->secondMs;
    len[1] = swap ? f->firstLen : f->secondLen;
}

int32_t portTrigClickPulseAt(const PortReloadFeelFigures *f, uint32_t sinceMs)
{
    int32_t start[2], len[2];
    const int64_t t = sinceMs;
    trigClickOrder(f, start, len);
    if (t >= start[1])
        return t < (int64_t) start[1] + len[1] ? 2 : PORT_TRIG_CLICK_OVER;
    if (t >= start[0] && t < (int64_t) start[0] + len[0]) return 1;
    return 0;
}

int32_t portTrigClickPulse(uint32_t sinceMs)
{
    return portTrigClickPulseAt(portReloadFeelFigures(), sinceMs);
}

int32_t portTrigClickPulseLength(const PortReloadFeelFigures *f, int32_t pulse)
{
    int32_t start[2], len[2];
    trigClickOrder(f, start, len);
    return pulse == 2 ? len[1] : len[0];
}

int32_t portTrigPadFeelWanted(const PortTrigPadFeel *p)
{
    if (p->level > 0 || p->forkHolds || !p->on || !p->focused) return 0;
    return p->feel;
}

int32_t portTrigPadFeelSends(const PortTrigPadFeel *p, int32_t sent,
                             int32_t held)
{
    const int32_t want = portTrigPadFeelWanted(p);
    if (want == sent) return 0;
    if (want != 0 || held) return 1;
    /* A first Off clears what an earlier run may have left on the pad. */
    return p->on && p->level <= 0 && !p->forkHolds;
}

uint16_t portTrigThudMotor(int32_t figure, int32_t rumblePct)
{
    const int32_t level = figure * rumblePct / PORT_TRIG_RUMBLE_PCT_DEFAULT;
    if (level < 0) return 0;
    return (uint16_t) (level > 0xFFFF ? 0xFFFF : level);
}

uint32_t portTrigThudLeftMs(uint32_t nowMs, uint32_t untilMs)
{
    const int32_t left = (int32_t) (untilMs - nowMs);
    return left > 0 ? (uint32_t) left : 0;
}

#define DS5_BITS1_COMPAT_RUMBLE 0x01 /* before firmware 2.24 */
#define DS5_BITS1_HAPTICS_OFF 0x02
#define DS5_BITS3_IMPROVED_RUMBLE 0x04 /* firmware 2.24 and later */
#define DS5_RUMBLE_RIGHT 2
#define DS5_RUMBLE_LEFT 3
#define DS5_ENABLE_BITS3 38
#define DS5_FIRMWARE_IMPROVED_RUMBLE 0x0224

void portTrigDs5AddRumble(uint8_t report[PORT_TRIG_DS5_EFFECTS_SIZE],
                          uint16_t low, uint16_t high, uint16_t firmware)
{
    uint8_t left = (uint8_t) (low >> 8);
    uint8_t right = (uint8_t) (high >> 8);

    if (firmware < DS5_FIRMWARE_IMPROVED_RUMBLE)
    {
        report[0] |= DS5_BITS1_COMPAT_RUMBLE;
        left >>= 1;
        right >>= 1;
    }
    else
    {
        report[DS5_ENABLE_BITS3] |= DS5_BITS3_IMPROVED_RUMBLE;
    }
    report[0] |= DS5_BITS1_HAPTICS_OFF;
    report[DS5_RUMBLE_LEFT] = left;
    report[DS5_RUMBLE_RIGHT] = right;
}

int32_t portTrigThudWanted(int32_t clicked, int32_t feelOn, int32_t rumbleFree,
                           int32_t inPlay)
{
    return clicked && feelOn && rumbleFree && inPlay;
}

void portTrigNoteFireStyle(int32_t player, int32_t controlType,
                           int32_t twinFed, int32_t secondSlot)
{
    if (!trigPlayerValid(player)) return;
    TrigPlayerNote *note = &sNotes[player];
    note->slot = player;
    note->mask = Z_TRIG;

    switch (controlType)
    {
        case CONTROLLER_CONFIG_KISSY:
        case CONTROLLER_CONFIG_GOODNIGHT:
            note->slot = -1;
            note->mask = 0;
            break;
        case CONTROLLER_CONFIG_DOMINO:
        case CONTROLLER_CONFIG_GOODHEAD:
            if (twinFed)
            {
                note->mask = R_TRIG;
            }
            else if (secondSlot >= 0 && secondSlot < PORT_TRIG_PLAYERS)
            {
                note->slot = secondSlot;
            }
            else
            {
                note->slot = -1;
                note->mask = 0;
            }
            break;
        default:
            break;
    }
}

int32_t portTrigSlotFire(int32_t padSlot, uint16_t *n64Mask, PortTrigGun *gun)
{
    for (int32_t p = 0; p < PORT_TRIG_PLAYERS; p++)
    {
        if (sNotes[p].slot != padSlot || sNotes[p].mask == 0) continue;
        *n64Mask = sNotes[p].mask;
        *gun = sNotes[p].gun;
        return p;
    }
    return -1;
}
