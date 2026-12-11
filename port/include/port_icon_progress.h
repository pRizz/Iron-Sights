/* What the weapon icon progress screen shows (FORK-019,
 * scripts/port/apple_tv_icon_overlay.md): the in-process icon stage
 * (port/fast3d/weapon_cache.cpp) feeds its events in, and the tvOS view
 * (port/src/port_tvos_progress.m) draws the result. Plain C, no SDL. */
#ifndef PORT_ICON_PROGRESS_H
#define PORT_ICON_PROGRESS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PortIconProgress
{
    int visible;
    int completed;
    int total;
} PortIconProgress;

/* The stage began: shown, 0 of TOTAL. */
void portIconProgressBegin(PortIconProgress *p, int total);
/* COMPLETED images are made, clamped to 0..total; ignored once hidden, so
 * a late update cannot show the screen again. */
void portIconProgressStep(PortIconProgress *p, int completed);
/* The stage ended, made, failed or timed out: hidden. */
void portIconProgressEnd(PortIconProgress *p);
/* Writes "Preparing weapon icons N/TOTAL" into OUT (always terminated) and
 * returns 1; writes "" and returns 0 when hidden. */
int portIconProgressLabel(const PortIconProgress *p, char *out, size_t size);
/* The bar's fill, 0..1; 0 when TOTAL is under 1. */
float portIconProgressFraction(const PortIconProgress *p);
/* Whether the screen shows now: STAGE_BUSY is the stage's state where the
 * view applies P (portIconStageBusy), so a step read while the stage ran
 * but applied after its end hides the screen rather than showing it again. */
int portIconProgressShows(const PortIconProgress *p, int stage_busy);

#ifdef __cplusplus
}
#endif

#endif
