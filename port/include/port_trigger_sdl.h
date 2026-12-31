/* DualSense adaptive triggers (FORK-127): the SDL side. input_pc.c calls
 * portTrigSdlFrame once a poll for each pad slot, asks portTrigSdlFireDown
 * whether a trigger axis counts as pulled, and releases a pad before it
 * closes. */
#ifndef PORT_TRIGGER_SDL_H
#define PORT_TRIGGER_SDL_H

#include <SDL3/SDL.h>
#include <stdint.h>

#include "port_trigger_feel.h"

#define PORT_TRIG_SDL_SLOTS 4

/* The three settings (Iron Sights > Combat Feedback). */
extern PortTrigSettings g_PortTrigSettings;
/* Reload Feel ([input] reload_feel): pulse the pad and tick the trigger on
 * the reload/draw click. */
extern int32_t g_PortReloadFeel;

/* The [input] keys adaptive_triggers, trigger_break and trigger_rattle:
 * 1 when `key` is one of them. Set clamps to the rows' values. */
int32_t portTrigSdlOptionGet(const char *key, int32_t *out);
int32_t portTrigSdlOptionSet(const char *key, int32_t value);

/* input_pc.c: the SDL controller axis (TRIGGERLEFT or TRIGGERRIGHT) and the
 * raw joystick axis that slot `slot`'s map binds to the N64 button `n64Mask`;
 * 0 when that button is not on a trigger. */
int32_t portInputTrigFireAxis(int32_t slot, uint16_t n64Mask,
                              SDL_GamepadAxis *ctrlAxis,
                              int32_t *joyAxis);

/* One poll for pad slot `slot`: decide the effect, send it when it changed,
 * and work out the fire point. `ctrl` may be NULL. `thudPct`: the pad's
 * Rumble Strength while its rumble is on and the game's own is not running,
 * so Reload Feel may thud; 0 when it may not. */
void portTrigSdlFrame(int32_t slot, SDL_Gamepad *ctrl,
                      int32_t threshold, int32_t thudPct);

/* 1, with `*down`, when `joyAxis` (a raw joystick axis) is slot `slot`'s
 * fire trigger and its fire point is the break; 0 to use the threshold. */
int32_t portTrigSdlJoyAxisDown(int32_t slot, int32_t joyAxis, int32_t *down);

/* The same for an SDL controller axis (the fixed map). */
int32_t portTrigSdlCtrlAxisDown(int32_t slot, SDL_GamepadAxis axis,
                                int32_t *down);

/* A pad opened in `slot`: send its effect again on the next poll. */
void portTrigSdlForget(int32_t slot);

/* The motors of the pad in `slot` were just set, for `ms` (0: stopped). A
 * trigger report sent until then carries them, since one without would stop
 * them on a DualSense. */
void portTrigSdlNoteMotors(int32_t slot, uint16_t low, uint16_t high,
                           uint32_t ms);

/* 1 while this feature's effect is on the pad in `slot`. */
int32_t portTrigSdlHolds(int32_t slot);

/* Upstream's trigger effects (input_padfx.c): send its 11 bytes for each
 * trigger to the DualSense in `slot`, with the motors. 0 when SDL refused. */
int32_t portTrigSdlSendFeel(int32_t slot, SDL_Gamepad *ctrl,
                            const uint8_t right[11], const uint8_t left[11]);

/* Clear every pad's effect now: the app is leaving the screen and its polls
 * stop (Apple TV's Home). Each is sent again on the next poll. */
void portTrigSdlAllOff(void);

/* Clear the effect on the pad in `slot` before it closes. */
void portTrigSdlRelease(int32_t slot, SDL_Gamepad *ctrl);

/* GE_TRIGGERTEST=<slot>: hold each effect for a few seconds on that pad,
 * printing the trigger's position, then clear it and exit. */
void portInputTriggerTestAndExit(const char *arg);

#endif
