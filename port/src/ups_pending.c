/**
 * ups_pending.c - stand-ins that let the merge of upstream's Core commit link (FORK-148, UPS-002
 * decision 7, scripts/port/upstream_1_1_0_ups_002.md).
 *
 * Two kinds of function are stood in for here, each doing nothing and returning 0:
 *  - the fork's functions that lived in the files upstream broke up (front.c, gfx_pc.cpp,
 *    input_pc.c, video.c, gfx_sdl2.cpp and the rest of scripts/port/upstream_putback.tsv) and are
 *    called from the fork's other files; each goes when its ledger rows are put back (Tasks 5 to 8);
 *  - what the game calls in the fork's files that still use SDL2 and are left out of the build
 *    (CMakeLists.txt GE_UPS_SDL2_PENDING); each goes when its file is moved to SDL3 (Task 9).
 * UPS-002 is not done while this file exists. Nothing here is a feature: a stand-in only keeps the
 * link whole, so the feature behind it does nothing until its code is back.
 */
#ifdef GE_UPS_SDL2_PENDING
#include <ultra64.h>
#include <stdint.h>

/* The list below is written by the linker's own list of what is missing; see the stage's record. */

/* ---- start-up and crash reports: the fork's main.c (Task 7) ---- */
#ifdef _WIN32
/* FORK-132: the link line wraps exit(); the fork's wrapper joined the render thread first */
void __real_exit(int status) __attribute__((noreturn));
void __wrap_exit(int status) __attribute__((noreturn));
void __wrap_exit(int status) { __real_exit(status); }

struct _CONTEXT;
const char *portCrashThreadLabel(void) { return "thread"; }
int portCrashFrameText(const struct _CONTEXT *context, char (*text)[64], int max) { return 0; }
void portCrashAddressText(uintptr_t address, char *text) { if (text) text[0] = '\0'; }
int portCrashWalk(const struct _CONTEXT *context, uintptr_t *frames, int max) { return 0; }
#endif

/* ---- input: the fork's input_pc.c (Task 6) ---- */
int portInputLinkPointer(int over) { return 0; }
s32 portInputP1PromptDevice(void) { return 0; }
s32 portInputP1TypesAtOpen(void) { return 0; }
void portInputPadAiming(s32 slot, s32 aiming) {}

/* ---- window and renderer: the fork's video.c and gfx_pc.cpp (Task 5) ---- */
void portRenderStateBarrier(void) {}
void gfx_memstats(unsigned out[6]) { int i; for (i = 0; i < 6; i++) out[i] = 0; }
int ge_mip_active;   /* gfx_opengl.cpp reads it; nothing sets it until gfx_tri.inl does */

/* ---- the fork's SDL2 files left out of the build (Task 9) ---- */
/* about.cpp */
void portAboutOpen(void) {}
void portOpenFolder(const char *path) {}
/* port_whats_new_ui.c */
int portWhatsNewShowFullList(void) { return 0; }
/* port_baked_trace.c: no bake is made (the step reports done at once, the probe says unchanged);
 * the three sums are real, since port_baked_light.c has no others */
struct BakeLevel;
struct BakeParams;
void portBakeTraceStart(struct BakeLevel *lvl, const struct BakeParams *p) {}
int portBakeTraceStep(unsigned budget_us) { return 1; }
void portBakeTraceCancel(void) {}
float portBakeTraceProgress(void) { return 1.0f; }
unsigned portBakeTraceMillis(void) { return 0; }
void portBakeTraceProbe(const float pos[3], float out_rgb[3]) { out_rgb[0] = out_rgb[1] = out_rgb[2] = 1.0f; }
void portBakeLinTable(float lin[256]) { int i; for (i = 0; i < 256; i++) lin[i] = __builtin_powf(i / 255.0f, 2.2f); }
uint8_t portBakeEncode(float lin)
{
    const float g = __builtin_powf(lin < 0.0f ? 0.0f : lin, 1.0f / 2.2f) * 255.0f + 0.5f;
    return (uint8_t) (g > 255.0f ? 255.0f : g);
}
float portBakeSqrt(float v) { return __builtin_sqrtf(v); }

#endif /* GE_UPS_SDL2_PENDING */
