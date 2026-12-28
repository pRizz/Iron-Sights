/**
 * ups_pending_gfx.cpp - the C++ half of port/src/ups_pending.c (FORK-148, UPS-002 decision 7): what
 * the fork's renderer files read or call in gfx_pc.cpp, which is upstream's until the fork's changes
 * are put back (Task 5), and in gfx_hdr_dxgi.cpp, which uses SDL2 and is left out of the build
 * (Task 9). Each is off or does nothing. UPS-002 is not done while this file exists.
 */
#include <stdint.h>
#include "gfx_hdr_dxgi.h"

/* gfx_pc.cpp (Task 5) */
bool gfx_ge_dec_window = false;        /* FORK-077: gfx_opengl.cpp's decal window */
int gfx_ge_xray = 0;                   /* FORK-110: gfx_xray.inl */
uint32_t gfx_shiny_weapons = 0;        /* FORK-058 Richer Reflections; the fork's default is 1 */
uint32_t gfx_gun_glint = 0;            /* FORK-058 Gun Glint; the fork's default is 1 */
uint32_t gfx_glass_reflections = 0;    /* FORK-066 Glass Reflections; the fork's default is 1 */

/* gfx_hdr_dxgi.cpp (Task 9): HDR Output's Windows swap chain is never made */
extern "C" {
bool gfx_hdr_dxgi_target(struct SDL_Window* window, uint32_t w, uint32_t h, unsigned gl_texture) { return false; }
bool gfx_hdr_dxgi_lock(void) { return false; }
bool gfx_hdr_dxgi_present(int vsync) { return false; }
void gfx_hdr_dxgi_shutdown(void) {}
bool gfx_hdr_dxgi_failed(void) { return true; }
bool gfx_hdr_dxgi_display(struct SDL_Window* window, float* peak_nits, float* white_nits) { return false; }
}
