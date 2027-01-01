/* DualSense adaptive triggers (FORK-127): the pull each gun puts on the fire
 * trigger, and the bytes that ask the controller for it. Pure: no SDL and no
 * game headers, so the tests and the Apple path can use it as it is. */
#ifndef PORT_TRIGGER_FEEL_H
#define PORT_TRIGGER_FEEL_H

#include <stdint.h>

/* How a gun's trigger feels. FREE guns (fists, knives, thrown weapons and
 * anything unknown) leave the trigger without an effect. */
typedef enum
{
    PORT_TRIG_FREE,
    PORT_TRIG_PISTOL,
    PORT_TRIG_RIFLE,
    PORT_TRIG_SHOTGUN,
    PORT_TRIG_LAUNCHER
} PortTrigClass;

typedef enum
{
    PORT_TRIG_FX_OFF,
    PORT_TRIG_FX_WEAPON,
    PORT_TRIG_FX_VIBRATION
} PortTrigFxMode;

/* One trigger effect. Zones run 0-9 along the trigger's travel; strength
 * runs 1-8; frequency is in Hz and only Vibration uses it. */
typedef struct
{
    PortTrigFxMode mode;
    uint8_t start;
    uint8_t end;
    uint8_t strength;
    uint8_t frequency;
} PortTrigFx;

/* The three settings on Iron Sights > Combat Feedback. */
typedef struct
{
    int32_t level;      /* Trigger Break: 0 Off, 1 Light, 2 Standard, 3 Heavy */
    int32_t breakShift; /* -1 Early, 0 Middle, 1 Late */
    int32_t rattle;     /* automatic fire rattles the trigger */
} PortTrigSettings;

/* The trigger class of a game item id (ITEM_IDS). */
PortTrigClass portTrigClassForItem(int32_t item);

/* The pull of a class's trigger: a Weapon effect that breaks at `end`, or Off
 * for a FREE class or with the feature off. */
PortTrigFx portTrigWeaponFx(PortTrigClass c, const PortTrigSettings *s);

/* The trigger while a class fires automatically: a Vibration from the break
 * at the gun's rate (clamped to 1-40 Hz), or the Weapon effect when the
 * rattle is switched off. */
PortTrigFx portTrigRattleFx(PortTrigClass c, const PortTrigSettings *s,
                            int32_t shotsPerSecond);

/* 1 when the two effects would feel the same on the pad. */
int32_t portTrigFxEqual(const PortTrigFx *a, const PortTrigFx *b);

/* The 11-byte DualSense trigger effect block for `fx` (modes 0x05 Off,
 * 0x25 Weapon, 0x26 Vibration). */
void portTrigEncodeDs5(const PortTrigFx *fx, uint8_t out[11]);

/* The SDL trigger axis value (0-32767) at the start of a zone (0-9). */
uint16_t portTrigZoneAxis(int32_t zone);

/* Reload Feel's tick: a sharp vibration across the whole pull, felt on
 * its own because a reloading trigger is slack. Off when the feature is. */
PortTrigFx portTrigTickFx(const PortTrigSettings *s);

/* The axis value at which a Weapon pull's shot is taken: a zone past its
 * end, just after the click (measured, FORK-127). */
uint16_t portTrigFireAxis(const PortTrigFx *pull);

/* The gun that fires next for one player. canFire is whether a pull now
 * would fire; autoFiring is an automatic gun's held fire, or a dual-wield
 * hold firing both guns, and covers the waits between its shots. */
typedef struct
{
    int32_t item;
    int32_t canFire;
    int32_t autoFiring;
    int32_t shotsPerSecond;
    int32_t loadout; /* changes when the guns in the player's hands change */
    int32_t automatic; /* the gun keeps firing while its trigger is held */
} PortTrigGun;

/* A dual-wield hold (`held`: the trigger held past the game's swap time):
 * the two guns fire in turn, so the trigger rattles while either can fire or
 * is firing (`anyFiring`). Guns with no automatic rate rattle at a fixed
 * rate. */
void portTrigApplyDualHold(PortTrigGun *gun, int32_t held, int32_t anyFiring);

/* What Apple's trigger status says about the Weapon effect's break. */
typedef enum
{
    PORT_TRIG_APPLE_UNKNOWN = -1,
    PORT_TRIG_APPLE_NONE = 0,
    PORT_TRIG_APPLE_FIRED = 1
} PortTrigAppleStatus;

/* One pad's frame: the trigger bound to fire and the gun it fires. */
typedef struct
{
    int32_t dualsense;   /* a DualSense whose effects can be set */
    int32_t inPlay;      /* the player is in control, the window has focus */
    int32_t hasFireAxis; /* fire is on this trigger axis */
    PortTrigGun gun;
    int32_t axis;      /* 0-32767 */
    int32_t threshold; /* [input] trigger_threshold */
    PortTrigAppleStatus apple;
    int32_t tick; /* Reload Feel: the reload/draw tick is playing */
} PortTrigInput;

typedef struct
{
    PortTrigFx fx;    /* the effect wanted now */
    int32_t send;     /* 1 when fx must be sent to the pad */
    int32_t fireDown; /* the fire trigger counts as pulled */
} PortTrigOutput;

/* Per pad. Zero it with portTrigPadForget. */
typedef struct
{
    PortTrigFx lastSent;
    PortTrigFx lastPull; /* the effect under Reload Feel's tick, last update */
    int32_t haveSent;
    int32_t latched; /* the fire point is the break, not the threshold */
    int32_t armed;   /* released below the start zone since the last shot */
    int32_t down;
    int32_t downInSlack; /* pulled past the break with no break to feel */
    int32_t loadout;     /* PortTrigGun.loadout at the last update */
    int32_t ready;       /* PortTrigGun.canFire at the last update */
} PortTrigPad;

/* Forget what the pad was sent, so the next update sends again (a pad that
 * opens, reconnects or was cleared). */
void portTrigPadForget(PortTrigPad *pad);

/* The effect wanted for this frame, whether to send it, and whether the
 * fire trigger counts as pulled. */
PortTrigOutput portTrigPadUpdate(PortTrigPad *pad, const PortTrigInput *in,
                                 const PortTrigSettings *s);

/* Per-player notes from the game, read by the input code (players 0-3). */
#define PORT_TRIG_PLAYERS 4

/* Forget every player's notes. */
void portTrigNotesReset(void);

/* The gun that fires next for `player`, written once a gun tick. */
void portTrigNoteGun(int32_t player, const PortTrigGun *gun);

/* Reload Feel: `player`'s gun clicked (a reload or a draw). The input code
 * takes it once for the trigger the player fires with and once for the
 * player's own pad; each take returns 1 once a click, then 0. */
void portTrigNoteClick(int32_t player);
int32_t portTrigTakeTriggerClick(int32_t player);
int32_t portTrigTakePadClick(int32_t player);

/* Reload Feel's figures (FORK-128): two pulses after each click, for the
 * two snaps in the game's reload sound (GUN_RIFLECOCK_SFX), placed by feel
 * with the owner (2026-12-11), and what each pulse sends. Times are ms
 * after the input poll that takes the click. An ordinary build reads the
 * shipped table; a Rumble Lab build (GE_RUMBLE_LAB) its live one. */
typedef struct
{
    int32_t firstMs, firstLen;   /* pulse 1's start and length */
    int32_t secondMs, secondLen; /* pulse 2's */
    int32_t thudLow, thudHigh;   /* the thud's motors, 0-65535 */
    int32_t tickStrength;        /* 1-8, before the Trigger Break level */
    int32_t tickHz;
    int32_t thudOn, tickOn;
} PortReloadFeelFigures;

extern const PortReloadFeelFigures g_PortReloadFeelShipped;
const PortReloadFeelFigures *portReloadFeelFigures(void);

#define PORT_TRIG_CLICK_OVER (-1)

/* Which pulse plays `sinceMs` after the click: 1 or 2, 0 before or
 * between them, PORT_TRIG_CLICK_OVER once both have played. Pulses are
 * numbered in time order (a pulse 2 set before pulse 1 plays first), and a
 * second that starts inside the first takes over from its start. */
int32_t portTrigClickPulseAt(const PortReloadFeelFigures *f, uint32_t sinceMs);
int32_t portTrigClickPulse(uint32_t sinceMs);

/* A DualSense report without the rumble bits stops the rumble, so a
 * trigger effect sent while a thud plays (the tick goes out in the poll
 * of its thud) stopped every thud (felt on the owner's Mac, 2026-12-11).
 * What is left of the thud, `untilMs - nowMs` on SDL's wrapping clock, 0
 * once over; while it lasts the trigger's own report carries it. */
uint32_t portTrigThudLeftMs(uint32_t nowMs, uint32_t untilMs);

/* Upstream 1.1.0's own trigger effects ([input] padN_adaptive_triggers,
 * input_padfx.c) drive the same triggers. One of the two holds a pad at a
 * time (FORK-148): this feature while its level is above Off, upstream's
 * otherwise. */
typedef struct
{
    int32_t level;     /* PortTrigSettings.level */
    int32_t forkHolds; /* this feature's effect is still on the pad */
    int32_t on;        /* padN_adaptive_triggers */
    int32_t focused;   /* the window has the focus */
    int32_t feel;      /* upstream's feel for the gun, 0 out of live play */
} PortTrigPadFeel;

/* The feel upstream's side wants on the pad now, 0 for a free trigger. */
int32_t portTrigPadFeelWanted(const PortTrigPadFeel *p);

/* Whether upstream's side writes that to the pad: `sent` is what it last
 * decided (-1 for nothing yet), `held` whether its effect is on the pad.
 * It clears a pad it holds, and one it has just taken over; a pad that is
 * the other side's, or no side's, is left alone. */
int32_t portTrigPadFeelSends(const PortTrigPadFeel *p, int32_t sent,
                             int32_t held);

/* Reload Feel's thud at a pad's Rumble Strength (padN_rumble_strength):
 * the figure as placed at 75, the row's default. */
#define PORT_TRIG_RUMBLE_PCT_DEFAULT 75
uint16_t portTrigThudMotor(int32_t figure, int32_t rumblePct);

/* The DualSense effects block SDL_SendGamepadEffect takes. */
#define PORT_TRIG_DS5_EFFECTS_SIZE 47
/* Adds the motors to `report` as SDL 2.32's own rumble writes them
 * (SDL_hidapi_ps5.c, HIDAPI_DriverPS5_UpdateEffects): firmware 2.24 and
 * later at full strength, older firmware at half. `low` is the left
 * motor, `high` the right. */
void portTrigDs5AddRumble(uint8_t report[PORT_TRIG_DS5_EFFECTS_SIZE],
                          uint16_t low, uint16_t high, uint16_t firmware);

/* The length in ms of the first (1) or second (2) pulse to play. */
int32_t portTrigClickPulseLength(const PortReloadFeelFigures *f, int32_t pulse);

/* Reload Feel's thud on a pad: a click was taken for it, the setting is
 * on, its motors are free (Rumble on, the game's own burst not running) and
 * its player is in play (not a demo, a pause, the watch or an unfocused
 * window, as for the triggers). */
int32_t portTrigThudWanted(int32_t clicked, int32_t feelOn, int32_t rumbleFree,
                           int32_t inPlay);

/* Which pad slot and N64 button fire for `player` in its control style
 * (CONTROLLER_CONFIG_*): the player's own pad's Z, or A in 1.3 and 1.4
 * (no trigger, so no effect); in 2.3 and 2.4 the second pad's Z, or, when
 * the player's own right stick stands in for the second pad (`twinFed`),
 * that pad's R. `secondSlot` is the second pad's slot, or -1. */
void portTrigNoteFireStyle(int32_t player, int32_t controlType,
                           int32_t twinFed, int32_t secondSlot);

/* The player firing from pad `padSlot` with a trigger-capable button, with
 * that button's N64 mask and the player's gun; -1 when none does. */
int32_t portTrigSlotFire(int32_t padSlot, uint16_t *n64Mask, PortTrigGun *gun);

#endif
