/* Rumble Lab (FORK-129): a development build (-DGE_RUMBLE_LAB=ON, macOS,
 * never shipped) for tuning Reload Feel (FORK-128) live. The core
 * (tools/rumble_lab/rumble_lab_core.c) holds the live figures, which
 * portReloadFeelFigures returns in a lab build, and a timeline of the mixed
 * sound, the click and the pulses as sent. The core takes no lock; the
 * glue (rumble_lab_glue.c) serialises every call. */
#ifndef PORT_RUMBLE_LAB_H
#define PORT_RUMBLE_LAB_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "port_trigger_feel.h"

/* One per PortReloadFeelFigures member, in its order. */
enum PortRumbleLabField
{
    PORT_RUMBLE_LAB_FIRST_MS,
    PORT_RUMBLE_LAB_FIRST_LEN,
    PORT_RUMBLE_LAB_SECOND_MS,
    PORT_RUMBLE_LAB_SECOND_LEN,
    PORT_RUMBLE_LAB_THUD_LOW,
    PORT_RUMBLE_LAB_THUD_HIGH,
    PORT_RUMBLE_LAB_TICK_STRENGTH,
    PORT_RUMBLE_LAB_TICK_HZ,
    PORT_RUMBLE_LAB_THUD_ON,
    PORT_RUMBLE_LAB_TICK_ON,
    PORT_RUMBLE_LAB_FIELDS
};

int32_t portRumbleLabGet(int field);
void portRumbleLabSet(int field, int32_t value); /* clamped to the range */
const char *portRumbleLabName(int field);         /* as in the format line */
int32_t portRumbleLabMin(int field);
int32_t portRumbleLabMax(int field);
/* "reload_feel first_ms=160 ...": every field, for the log and to copy. */
int portRumbleLabFormat(char *out, size_t size);
/* The shipped figures again and an empty timeline. */
void portRumbleLabReset(void);

/* The strip: ms -BEFORE to MS-BEFORE-1 around the click. */
#define PORT_RUMBLE_LAB_STRIP_BEFORE_MS 50
#define PORT_RUMBLE_LAB_STRIP_MS 750
#define PORT_RUMBLE_LAB_STRIP_PULSES 4
#define PORT_RUMBLE_LAB_NO_PICKUP (-100000)

typedef struct
{
    int32_t row;   /* 0 the thud, 1 the tick */
    int32_t pulse; /* 1 or 2 */
    int32_t startMs, lenMs;
} PortRumbleLabPulse;

typedef struct
{
    uint16_t peak[PORT_RUMBLE_LAB_STRIP_MS]; /* the mix's peak, 0-32767 */
    int32_t pickupMs;       /* when the pad code took the click */
    int32_t queueMsAtClick; /* sound still queued as the click's was mixed */
    int32_t pulseCount;
    PortRumbleLabPulse pulses[PORT_RUMBLE_LAB_STRIP_PULSES];
} PortRumbleLabStrip;

/* `frames` stereo frames mixed at `mixUs`, with `queuedFrames` still
 * waiting to play then. A chunk mixed within 2 ms of the last one (one
 * burst) follows it; any other starts at its own mix time. */
void portRumbleLabAudio(const int16_t *stereo, uint32_t frames, uint32_t rate,
                        uint64_t mixUs, uint32_t queuedFrames);
void portRumbleLabClick(uint64_t us);  /* the game started the click's sound */
void portRumbleLabPickup(uint64_t us); /* the pad code took the click; the first counts */
void portRumbleLabPulse(int row, int pulse, uint64_t startUs, int32_t lenMs);
/* `row`'s latest pulse stopped at `endUs`: its length becomes what played. */
void portRumbleLabPulseEnd(int row, uint64_t endUs);
/* 1 and the strip for the latest click, its sound moved later by the
 * queue at the click when `shiftByQueue`; 0 before any click. */
int portRumbleLabStrip(PortRumbleLabStrip *out, int shiftByQueue);

/* The glue (rumble_lab_glue.c): the game's hooks, each under the lock,
 * timed by SDL's performance counter. */
void portRumbleLabAudioFrame(const int16_t *stereo, uint32_t frames, uint32_t rate,
                             uint32_t queuedBytes);
void portRumbleLabNoteClick(void);
void portRumbleLabNotePickup(void);
/* Pulse `pulse` (1 or 2) of `row` (0 thud, 1 tick) as it starts; a row's
 * pulse already noted for this click is not noted again. */
void portRumbleLabNotePulse(int row, int pulse, int32_t lenMs);
void portRumbleLabNotePulseEnd(int row); /* the row's pulse stopped now */
/* The log line for each thud pulse due: what gated it and, when it was
 * sent, SDL_GameControllerRumble's answer (0 done, -1 refused). */
void portRumbleLabLogThud(int slot, int pulse, int haveCtrl, int rumbleFree, int inPlay, int sdlResult);
/* A trigger effect went out while a thud played, carrying its motors. */
void portRumbleLabLogThudCarried(int leftMs);
void portRumbleLabRequestReplay(void);
int portRumbleLabTakeReplay(void);
int portRumbleLabStripLocked(PortRumbleLabStrip *out, int shiftByQueue);
int32_t portRumbleLabGetLocked(int field);
void portRumbleLabSetLocked(int field, int32_t value);

/* The panel (rumble_lab_ui.cpp), on the thread that owns the GL context.
 * It is up only when the run sets GE_RUMBLE_LAB. UiEvent returns 1 when the
 * panel keeps the event from the game (typing in it, the pointer over it). */
int portRumbleLabUiEvent(const void *sdlEvent);
void portRumbleLabUiFrame(void *sdlWindow);
/* 1 while the panel holds the keyboard (a field being typed in) or the
 * pointer (over the panel): video.c then blanks the game's keys and mouse. */
int portRumbleLabWantsInput(void);

#ifdef __cplusplus
}
#endif

#endif
