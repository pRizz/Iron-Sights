/* DualSense adaptive triggers (FORK-127): asks port_trigger_feel.c for each
 * pad's effect once a poll, sends it through SDL when it changed, and keeps
 * the fire point input_pc.c reads back. SDL lays the DualSense's output
 * report out as its DS5EffectsState_t: enable bits first, the right
 * trigger's block at byte 10 and the left's at 21, 47 bytes in all. */
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>

#include "port_console.h"
#include "port_trigger_sdl.h"
#ifdef GE_RUMBLE_LAB
#include "port_rumble_lab.h"
#endif
#ifdef GE_TVOS
#include "port_trigger_feel_apple.h"
#endif

extern s32 portPlayerControlsLive(s32 p);
extern s32 portInputWindowFocused(void);

#define DS5_ENABLE_RIGHT_TRIGGER 0x04
#define DS5_ENABLE_LEFT_TRIGGER 0x08
#define DS5_RIGHT_TRIGGER_OFFSET 10
#define DS5_LEFT_TRIGGER_OFFSET 21
/* At quit SDL's output thread writes what is queued within a few ms; wait
 * this long for the Off to reach the pad before the process ends. */
#define TRIG_QUIT_FLUSH_MS 50
#define TRIG_TEST_HOLD_MS 8000
#define TRIG_TEST_PRINT_MS 100

/* Adaptive Triggers starts Off (owner decision, 2026-12-19): the break sits
 * far down the pull, which slowed the owner's rapid fire. Trigger Break
 * Point stays Middle and Automatic Rattle On for a player who turns it on. */
PortTrigSettings g_PortTrigSettings = {0, 0, 1};
int32_t g_PortReloadFeel = 1;


typedef struct
{
    PortTrigPad pad;
    int32_t fireDown;
    SDL_GamepadAxis ctrlAxis; /* the fire trigger this poll */
    int32_t joyAxis;                 /* its raw joystick axis, or -1 */
    SDL_GamepadAxis sentAxis; /* holds an effect, or INVALID */
    SDL_Gamepad *sentCtrl;
    int32_t unsupported; /* SDL refused an effect: plain triggers */
    int32_t isPs5;       /* SDL types the pad in this slot as a DualSense */
    Uint32 tickAt;       /* Reload Feel: when the trigger's click came */
    int32_t ticking;     /* its pulses are still playing */
    Uint32 thudAt;       /* when the pad's click came */
    Uint32 motorsUntil;  /* when the last rumble set, the game's or a thud, ends */
    Uint16 motorLow, motorHigh; /* its motors */
    int32_t thudding;    /* its pulses are still playing */
    int32_t thudsSent;   /* pulses already sent as a thud */
#ifdef GE_RUMBLE_LAB
    int32_t labTickPulse; /* FORK-129: the tick's pulse this poll, 0 between */
    int32_t labTicked;    /* FORK-129: the trigger holds the tick */
#endif
} TrigSlot;

static TrigSlot sSlots[PORT_TRIG_SDL_SLOTS];

#ifdef GE_RUMBLE_LAB
/* FORK-129: mark the tick on the lab's strip when the trigger is sent it,
 * and end the mark when it is sent anything else. */
static void trigLabNoteTick(TrigSlot *t, const PortTrigInput *in, const PortTrigOutput *out)
{
    if (!out->send || !in->dualsense) return;
    const int32_t tick = t->labTickPulse > 0 && out->fx.mode == PORT_TRIG_FX_VIBRATION;
    if (tick)
        portRumbleLabNotePulse(1, t->labTickPulse,
                               portTrigClickPulseLength(portReloadFeelFigures(), t->labTickPulse));
    else if (t->labTicked)
        portRumbleLabNotePulseEnd(1);
    t->labTicked = tick;
}
#endif
static int32_t sAtExitSet;

static int32_t trigLogOn(void)
{
    static int32_t sLog = -1;
    if (sLog < 0) sLog = getenv("GE_TRIGGER_LOG") != NULL;
    return sLog;
}

static int32_t trigSlotValid(int32_t slot)
{
    return slot >= 0 && slot < PORT_TRIG_SDL_SLOTS;
}

static int32_t trigIsDualSense(SDL_Gamepad *ctrl)
{
#if defined(__EMSCRIPTEN__) || !SDL_VERSION_ATLEAST(2, 0, 16)
    (void) ctrl;
    return 0; /* no effects in a browser; SDL too old to send them */
#else
    return ctrl != NULL &&
           SDL_GetGamepadType(ctrl) == SDL_GAMEPAD_TYPE_PS5;
#endif
}

/* The pad's firmware for the rumble's form; an SDL too old to say gets
 * the current form (2.24, the firmware since 2021). */
static Uint16 trigFirmware(SDL_Gamepad *ctrl)
{
#if SDL_VERSION_ATLEAST(2, 24, 0)
    const Uint16 firmware = SDL_GetGamepadFirmwareVersion(ctrl);
    return firmware != 0 ? firmware : 0x0224;
#else
    (void) ctrl;
    return 0x0224;
#endif
}

/* Send a report with its trigger blocks filled in. `maybeMotors`, the slot
 * when its motors may be running, puts them in the report, which would
 * otherwise stop them; SDL's own timer still ends them. */
static int32_t trigSendReport(SDL_Gamepad *ctrl, Uint8 report[PORT_TRIG_DS5_EFFECTS_SIZE],
                              const TrigSlot *maybeMotors)
{
    if (maybeMotors != NULL &&
        portTrigThudLeftMs((Uint32) SDL_GetTicks(), maybeMotors->motorsUntil) > 0)
    {
        portTrigDs5AddRumble(report, maybeMotors->motorLow, maybeMotors->motorHigh,
                             trigFirmware(ctrl));
#ifdef GE_RUMBLE_LAB
        portRumbleLabLogThudCarried((int) portTrigThudLeftMs((Uint32) SDL_GetTicks(), maybeMotors->motorsUntil)); /* FORK-129 */
#endif
    }
    return SDL_SendGamepadEffect(ctrl, report, PORT_TRIG_DS5_EFFECTS_SIZE) ? 1 : 0; /* SDL3: true is sent */
}

static int32_t trigSend(SDL_Gamepad *ctrl, SDL_GamepadAxis axis,
                        const PortTrigFx *fx, const TrigSlot *maybeMotors)
{
#if SDL_VERSION_ATLEAST(2, 0, 16)
    Uint8 report[PORT_TRIG_DS5_EFFECTS_SIZE];
    const int32_t right = axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;

    SDL_zeroa(report);
    report[0] = right ? DS5_ENABLE_RIGHT_TRIGGER : DS5_ENABLE_LEFT_TRIGGER;
    portTrigEncodeDs5(fx, &report[right ? DS5_RIGHT_TRIGGER_OFFSET
                                        : DS5_LEFT_TRIGGER_OFFSET]);
    return trigSendReport(ctrl, report, maybeMotors);
#else
    (void) ctrl;
    (void) axis;
    (void) fx;
    (void) maybeMotors;
    return 0;
#endif
}

/* Apple TV: SDL's controller driver there refuses effects, so they go
 * through Apple's framework, for a lone DualSense only (two could not be told
 * apart from SDL's slots). */
static int32_t trigUseApple(int32_t slot)
{
#ifdef GE_TVOS
    if (!sSlots[slot].isPs5) return 0;
    for (int32_t other = 0; other < PORT_TRIG_SDL_SLOTS; other++)
    {
        if (other != slot && sSlots[other].isPs5) return 0;
    }
    return portTrigAppleAvailable();
#else
    (void) slot;
    return 0;
#endif
}

static int32_t trigSendSlot(int32_t slot, SDL_Gamepad *ctrl,
                            SDL_GamepadAxis axis, const PortTrigFx *fx)
{
#ifdef GE_TVOS
    if (trigUseApple(slot))
    {
        portTrigAppleSend(axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, fx);
        return 1;
    }
#endif
    return trigSend(ctrl, axis, fx, &sSlots[slot]);
}

static PortTrigAppleStatus trigAppleStatus(int32_t slot,
                                           SDL_GamepadAxis axis)
{
#ifdef GE_TVOS
    if (trigUseApple(slot))
    {
        return portTrigAppleStatus(axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    }
#endif
    (void) slot;
    (void) axis;
    return PORT_TRIG_APPLE_UNKNOWN;
}

/* Off to every pad holding an effect; 1 when one was sent. Each pad's state
 * is forgotten, so its effect is sent again on the next poll. */
static int32_t trigAllOff(void)
{
    const PortTrigFx off = {PORT_TRIG_FX_OFF, 0, 0, 0, 0};
    int32_t sent = 0;

    for (int32_t slot = 0; slot < PORT_TRIG_SDL_SLOTS; slot++)
    {
        TrigSlot *t = &sSlots[slot];
        if (t->sentAxis == SDL_GAMEPAD_AXIS_INVALID || t->sentCtrl == NULL)
            continue;
        sent |= trigSendSlot(slot, t->sentCtrl, t->sentAxis, &off);
        t->sentAxis = SDL_GAMEPAD_AXIS_INVALID;
        portTrigPadForget(&t->pad);
        t->fireDown = 0;
    }
    return sent;
}

void portTrigSdlNoteMotors(int32_t slot, uint16_t low, uint16_t high,
                           uint32_t ms)
{
    if (!trigSlotValid(slot)) return;
    TrigSlot *t = &sSlots[slot];
    t->motorLow = low;
    t->motorHigh = high;
    t->motorsUntil = (Uint32) SDL_GetTicks() + ms;
}

int32_t portTrigSdlHolds(int32_t slot)
{
    return trigSlotValid(slot) &&
           sSlots[slot].sentAxis != SDL_GAMEPAD_AXIS_INVALID &&
           sSlots[slot].sentCtrl != NULL;
}

int32_t portTrigSdlSendFeel(int32_t slot, SDL_Gamepad *ctrl,
                            const uint8_t right[11], const uint8_t left[11])
{
    Uint8 report[PORT_TRIG_DS5_EFFECTS_SIZE];

    if (!trigSlotValid(slot) || ctrl == NULL) return 0;
    SDL_zeroa(report);
    report[0] = DS5_ENABLE_RIGHT_TRIGGER | DS5_ENABLE_LEFT_TRIGGER;
    SDL_memcpy(&report[DS5_RIGHT_TRIGGER_OFFSET], right, 11);
    SDL_memcpy(&report[DS5_LEFT_TRIGGER_OFFSET], left, 11);
    /* Both triggers were just written over, so this feature, when it is on,
     * sends its own again in this poll. */
    portTrigPadForget(&sSlots[slot].pad);
    return trigSendReport(ctrl, report, &sSlots[slot]);
}

static void trigAtExit(void)
{
    if (trigAllOff()) SDL_Delay(TRIG_QUIT_FLUSH_MS);
}

void portTrigSdlAllOff(void)
{
    trigAllOff();
}

/* Send `fx` to the trigger `axis`, remembering which trigger holds one. */
static void trigDeliver(int32_t slot, TrigSlot *t, SDL_Gamepad *ctrl,
                        SDL_GamepadAxis axis, const PortTrigFx *fx)
{
    if (!trigSendSlot(slot, ctrl, axis, fx))
    {
        portConLogf("ge: trigger: slot %d refused an effect (%s); plain "
                    "triggers until it reconnects\n", slot, SDL_GetError());
        t->unsupported = 1;
        t->sentAxis = SDL_GAMEPAD_AXIS_INVALID;
        portTrigPadForget(&t->pad);
        return;
    }
    if (trigLogOn())
    {
        portConLogf("ge: trigger: slot %d fx %d start %d end %d str %d hz %d\n",
                    slot, (int) fx->mode, fx->start, fx->end, fx->strength,
                    fx->frequency);
    }
    t->sentAxis = fx->mode == PORT_TRIG_FX_OFF ? SDL_GAMEPAD_AXIS_INVALID
                                               : axis;
    t->sentCtrl = ctrl;
    if (!sAtExitSet && t->sentAxis != SDL_GAMEPAD_AXIS_INVALID)
    {
        sAtExitSet = atexit(trigAtExit) == 0;
    }
}

/* Reload Feel: a thud on the player's own pad (slot N is player N's) at
 * the start of each of the click's pulses, each checked again for play and
 * free motors when it comes. */
static void trigReloadThud(int32_t slot, TrigSlot *t, SDL_Gamepad *ctrl,
                           Uint32 now, int32_t thudPct)
{
    const PortReloadFeelFigures *f = portReloadFeelFigures();
    if (portTrigTakePadClick(slot) && g_PortReloadFeel && f->thudOn)
    {
        t->thudAt = now;
        t->thudding = 1;
        t->thudsSent = 0;
#ifdef GE_RUMBLE_LAB
        portRumbleLabNotePickup(); /* FORK-129 */
#endif
    }
    if (!t->thudding) return;
    const int32_t pulse = portTrigClickPulseAt(f, now - t->thudAt);
    if (pulse == PORT_TRIG_CLICK_OVER)
    {
        t->thudding = 0;
        return;
    }
    if (pulse <= t->thudsSent) return;
    t->thudsSent = pulse;
    const int32_t slotInPlay = portPlayerControlsLive(slot) &&
                               portInputWindowFocused();
    if (ctrl != NULL &&
        portTrigThudWanted(1, g_PortReloadFeel, thudPct > 0, slotInPlay))
    {
        const Uint16 low = portTrigThudMotor(f->thudLow, thudPct);
        const Uint16 high = portTrigThudMotor(f->thudHigh, thudPct);
        const Uint32 length = (Uint32) portTrigClickPulseLength(f, pulse);
        portTrigSdlNoteMotors(slot, low, high, length);
#ifdef GE_RUMBLE_LAB
        /* FORK-129: the lab logs SDL's answer beside the mark */
        /* SDL3 answers true when sent; the lab's log keeps SDL2's 0 for sent */
        const int sent = SDL_RumbleGamepad(ctrl, low, high, length) ? 0 : -1;
        portRumbleLabNotePulse(0, pulse, portTrigClickPulseLength(f, pulse));
        portRumbleLabLogThud(slot, pulse, 1, thudPct > 0, slotInPlay, sent);
        return;
#else
        SDL_RumbleGamepad(ctrl, low, high, length);
#endif
    }
#ifdef GE_RUMBLE_LAB
    portRumbleLabLogThud(slot, pulse, ctrl != NULL, thudPct > 0, slotInPlay, 1); /* FORK-129: not sent */
#endif
}

/* Reload Feel: the thud, and the tick on the trigger `player` fires from;
 * 1 while one of the tick's pulses plays. */
static int32_t trigReloadFeel(int32_t slot, TrigSlot *t, SDL_Gamepad *ctrl,
                              int32_t player, int32_t thudPct)
{
    const Uint32 now = (Uint32) SDL_GetTicks(); /* SDL3 counts in 64 bits; the thud's times wrap as before */
    trigReloadThud(slot, t, ctrl, now, thudPct);
    if (player >= 0 && portTrigTakeTriggerClick(player) && g_PortReloadFeel &&
        portReloadFeelFigures()->tickOn)
    {
        t->tickAt = now;
        t->ticking = 1;
#ifdef GE_RUMBLE_LAB
        portRumbleLabNotePickup(); /* FORK-129 */
#endif
    }
    if (!t->ticking) return 0;
    const int32_t pulse = portTrigClickPulse(now - t->tickAt);
    if (pulse == PORT_TRIG_CLICK_OVER) t->ticking = 0;
#ifdef GE_RUMBLE_LAB
    t->labTickPulse = pulse > 0 ? pulse : 0; /* FORK-129 */
#endif
    return pulse > 0;
}

void portTrigSdlFrame(int32_t slot, SDL_Gamepad *ctrl,
                      int32_t threshold, int32_t thudPct)
{
    if (!trigSlotValid(slot)) return;
    TrigSlot *t = &sSlots[slot];
    const PortTrigFx off = {PORT_TRIG_FX_OFF, 0, 0, 0, 0};
    uint16_t mask = 0;
    PortTrigGun gun = {0, 0, 0, 0, 0, 0};
    PortTrigInput in;

    const int32_t player = portTrigSlotFire(slot, &mask, &gun);
    t->ctrlAxis = SDL_GAMEPAD_AXIS_INVALID;
    t->joyAxis = -1;
    t->isPs5 = trigIsDualSense(ctrl);
    in.dualsense = t->isPs5 && !t->unsupported;
    in.inPlay = player >= 0 && portPlayerControlsLive(player) &&
                portInputWindowFocused();
    in.hasFireAxis = player >= 0 && ctrl != NULL &&
                     portInputTrigFireAxis(slot, mask, &t->ctrlAxis, &t->joyAxis);
    in.gun = gun;
    in.axis = in.hasFireAxis ? SDL_GetGamepadAxis(ctrl, t->ctrlAxis) : 0;
    in.threshold = threshold;
    in.apple = in.hasFireAxis ? trigAppleStatus(slot, t->ctrlAxis)
                              : PORT_TRIG_APPLE_UNKNOWN;
    in.tick = trigReloadFeel(slot, t, ctrl, player, thudPct);

    /* Fire moved to the other trigger (a style or binding change): free the
     * old one first, and send the new one its effect whatever it was. */
    if (t->sentAxis != SDL_GAMEPAD_AXIS_INVALID && in.hasFireAxis &&
        t->sentAxis != t->ctrlAxis && ctrl != NULL)
    {
        trigDeliver(slot, t, ctrl, t->sentAxis, &off);
        portTrigPadForget(&t->pad);
    }

    const PortTrigOutput out = portTrigPadUpdate(&t->pad, &in,
                                                 &g_PortTrigSettings);
    t->fireDown = out.fireDown;
#ifdef GE_RUMBLE_LAB
    trigLabNoteTick(t, &in, &out); /* FORK-129 */
#endif
    if (!out.send || !in.dualsense) return;

    const SDL_GamepadAxis target = in.hasFireAxis ? t->ctrlAxis
                                                         : t->sentAxis;
    if (target == SDL_GAMEPAD_AXIS_INVALID) return;
    trigDeliver(slot, t, ctrl, target, &out.fx);
}

int32_t portTrigSdlJoyAxisDown(int32_t slot, int32_t joyAxis, int32_t *down)
{
    if (!trigSlotValid(slot)) return 0;
    const TrigSlot *t = &sSlots[slot];
    if (!t->pad.latched || t->joyAxis < 0 || joyAxis != t->joyAxis) return 0;
    *down = t->fireDown;
    return 1;
}

int32_t portTrigSdlCtrlAxisDown(int32_t slot, SDL_GamepadAxis axis,
                                int32_t *down)
{
    if (!trigSlotValid(slot)) return 0;
    const TrigSlot *t = &sSlots[slot];
    if (!t->pad.latched || t->joyAxis >= 0 || axis != t->ctrlAxis) return 0;
    *down = t->fireDown;
    return 1;
}

void portTrigSdlForget(int32_t slot)
{
    if (!trigSlotValid(slot)) return;
    TrigSlot *t = &sSlots[slot];
    portTrigPadForget(&t->pad);
    t->fireDown = 0;
    t->sentAxis = SDL_GAMEPAD_AXIS_INVALID;
    t->sentCtrl = NULL;
    t->unsupported = 0;
    t->ticking = 0;
    t->thudding = 0;
    t->motorsUntil = (Uint32) SDL_GetTicks();
}

void portTrigSdlRelease(int32_t slot, SDL_Gamepad *ctrl)
{
    if (!trigSlotValid(slot)) return;
    TrigSlot *t = &sSlots[slot];
    const PortTrigFx off = {PORT_TRIG_FX_OFF, 0, 0, 0, 0};
    if (ctrl != NULL && t->sentAxis != SDL_GAMEPAD_AXIS_INVALID)
    {
        trigSendSlot(slot, ctrl, t->sentAxis, &off);
    }
    portTrigSdlForget(slot);
    t->isPs5 = 0;
}

/* ---- GE_TRIGGERTEST ---------------------------------------------------- */

static void trigTestHold(SDL_Gamepad *ctrl, const char *name,
                         const PortTrigFx *fx)
{
    const int32_t sent = trigSend(ctrl, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, fx, NULL);
    printf("ge: triggertest: %s (mode %d start %d end %d str %d hz %d)%s\n",
           name, (int) fx->mode, fx->start, fx->end, fx->strength,
           fx->frequency, sent ? "" : " - SDL refused it");
    fflush(stdout);
    for (Uint32 waited = 0; waited < TRIG_TEST_HOLD_MS;
         waited += TRIG_TEST_PRINT_MS)
    {
        SDL_UpdateGamepads();
        printf("ge: triggertest:   R2 %5d\n",
               SDL_GetGamepadAxis(ctrl, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
        fflush(stdout);
        SDL_Delay(TRIG_TEST_PRINT_MS);
    }
}

void portInputTriggerTestAndExit(const char *arg)
{
    const int32_t index = SDL_atoi(arg);
    const PortTrigSettings standard = {2, 0, 1};
    static const struct
    {
        const char *name;
        PortTrigClass c;
    } kClasses[] = {{"pistol", PORT_TRIG_PISTOL},
                    {"rifle", PORT_TRIG_RIFLE},
                    {"shotgun", PORT_TRIG_SHOTGUN},
                    {"launcher", PORT_TRIG_LAUNCHER}};
    const PortTrigFx off = {PORT_TRIG_FX_OFF, 0, 0, 0, 0};

    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
    {
        printf("ge: triggertest: SDL init failed: %s\n", SDL_GetError());
        exit(1);
    }
    /* SDL3 opens a pad by its id; the index counts the pads it lists (FORK-148) */
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    SDL_Gamepad *ctrl = ids != NULL && index >= 0 && index < count ? SDL_OpenGamepad(ids[index]) : NULL;
    SDL_free(ids);
    if (ctrl == NULL)
    {
        printf("ge: triggertest: no controller at index %d: %s\n", (int) index,
               SDL_GetError());
        exit(1);
    }
    printf("ge: triggertest: '%s' type %d; pull R2 through each effect\n",
           SDL_GetGamepadName(ctrl), (int) SDL_GetGamepadType(ctrl));
    for (size_t i = 0; i < sizeof kClasses / sizeof *kClasses; i++)
    {
        const PortTrigFx fx = portTrigWeaponFx(kClasses[i].c, &standard);
        trigTestHold(ctrl, kClasses[i].name, &fx);
    }
    {
        const PortTrigFx rattle = portTrigRattleFx(PORT_TRIG_RIFLE, &standard, 10);
        trigTestHold(ctrl, "rattle", &rattle);
    }
    trigTestHold(ctrl, "off", &off);
    SDL_Delay(TRIG_QUIT_FLUSH_MS);
    SDL_CloseGamepad(ctrl);
    printf("ge: triggertest: done\n");
    fflush(stdout);
    exit(0);
}

/* ---- settings ---------------------------------------------------------- */

static int32_t trigClampInt(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

int32_t portTrigSdlOptionGet(const char *key, int32_t *out)
{
    if (SDL_strcmp(key, "adaptive_triggers") == 0)
    {
        *out = g_PortTrigSettings.level;
        return 1;
    }
    if (SDL_strcmp(key, "trigger_break") == 0)
    {
        *out = g_PortTrigSettings.breakShift;
        return 1;
    }
    if (SDL_strcmp(key, "trigger_rattle") == 0)
    {
        *out = g_PortTrigSettings.rattle;
        return 1;
    }
    if (SDL_strcmp(key, "reload_feel") == 0)
    {
        *out = g_PortReloadFeel;
        return 1;
    }
    return 0;
}

int32_t portTrigSdlOptionSet(const char *key, int32_t value)
{
    if (SDL_strcmp(key, "adaptive_triggers") == 0)
    {
        g_PortTrigSettings.level = trigClampInt(value, 0, 3);
        return 1;
    }
    if (SDL_strcmp(key, "trigger_break") == 0)
    {
        g_PortTrigSettings.breakShift = trigClampInt(value, -1, 1);
        return 1;
    }
    if (SDL_strcmp(key, "trigger_rattle") == 0)
    {
        g_PortTrigSettings.rattle = value != 0;
        return 1;
    }
    if (SDL_strcmp(key, "reload_feel") == 0)
    {
        g_PortReloadFeel = value != 0;
        return 1;
    }
    return 0;
}
