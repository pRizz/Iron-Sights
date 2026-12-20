#ifndef MIDAS_WEB_SAMPLER_H
#define MIDAS_WEB_SAMPLER_H
#include <stdint.h>
/* GE_SHADER_BORDER: this build's GL has no GL_CLAMP_TO_BORDER (the browser's
 * WebGL 2, and tvOS's OpenGL ES 3.0, FORK-123), so a grown glyph's wrap is
 * GL_CLAMP_TO_EDGE and the fragment shader fades the sample out past the
 * texture (sampler.glsl) from these per-draw flags. A build that clamps to
 * the edge without it repeats a glyph's outer row of texels past the glyph.
 * The names say Web because the browser had it first. */
#ifdef __APPLE__
#include <TargetConditionals.h>
#endif
#if defined(__EMSCRIPTEN__) || (defined(__APPLE__) && TARGET_OS_TV)
#define GE_SHADER_BORDER 1
#endif
/* GE_BORDER_PROGRAMS: only a program that draws a grown glyph carries the
 * border's code (SHADER_OPT_TEX_BORDER, set where the program is looked up);
 * every other program is the one a build without the border makes. tvOS has
 * it: there the border in every program cost up to 7 % of a frame (FORK-123).
 * The browser still gives the border to every program. */
#if defined(__APPLE__) && TARGET_OS_TV
#define GE_BORDER_PROGRAMS 1
/* False under GE_BORDER_PROGRAMS=0, the harness switch that gives the border
 * to every program again. */
bool portWebBorderPrograms(void);
#endif
void portWebSamplerFind(uint32_t program, int locations[2], float pushed[2][3]);
void portWebSamplerSync(uint32_t program, const int locations[2], float pushed[2][3]);
bool portWebSamplerFlags(int tile, uint32_t cms, uint32_t cmt, bool linear);
uint32_t portWebMirrorClamp(void);
void portWebTextureUploaded(uint32_t id);
void portWebTextureDeleted(uint32_t id);
bool portWebTextureHasPixels(uint32_t id);
#endif
