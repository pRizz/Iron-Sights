/* Per-draw transparent-border uniforms (GE_SHADER_BORDER, sampler.h: the
 * browser and tvOS), and WebGL sampler capabilities (the browser alone). */
#include "../fast3d/glad/glad.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/html5.h>
#include <unordered_set>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sampler.h"

static GLfloat borderFlags[2][3];
#ifdef __EMSCRIPTEN__
static std::unordered_set<GLuint> uploadedTextures;
#endif

void portWebSamplerFind(uint32_t program, int locations[2], float pushed[2][3])
{
    locations[0] = glGetUniformLocation(program, "uWebBorder0");
    locations[1] = glGetUniformLocation(program, "uWebBorder1");
    for (int tile = 0; tile < 2; tile++) {
        for (int i = 0; i < 3; i++) pushed[tile][i] = -1.0f; /* no flag is ever -1: the first sync uploads */
    }
}

/* PERF(FORK-130): the border flags went to the program at every sampler
 * change and every change of program, both tiles, whether or not that
 * program already held them, each send a call out of the wasm runtime. A
 * program keeps its uniforms, so each program now remembers what it was
 * last given and an equal value is not sent again.
 * GE_WEB_BORDER=0 sends every time, as before; GE_WEB_BORDER=check reads the
 * program's value back wherever a send is skipped and counts the differences.
 * 0 = as before, 1 = skip equal values, 2 = that and counting */
static int samplerMode(void)
{
    static int mode = -1;
    if (mode < 0) {
        const char* e = getenv("GE_WEB_BORDER");
        mode = e == NULL ? 1 : e[0] == '0' ? 0 : strcmp(e, "check") == 0 ? 2 : 1;
    }
    return mode;
}

/* GE_WEB_BORDER=check: a skipped send against what the program holds. One
 * line every 200,000 skipped sends, and the first 20 that differ. */
static void samplerChecked(uint32_t program, int location, const float want[3])
{
    static unsigned long long checked, differ, elsewhere;
    GLint bound = 0;
    GLfloat held[3] = {-2.0f, -2.0f, -2.0f};
    glGetIntegerv(GL_CURRENT_PROGRAM, &bound);
    glGetUniformfv(program, location, held);
    checked++;
    if ((uint32_t) bound != program) elsewhere++;
    if ((held[0] != want[0] || held[1] != want[1] || held[2] != want[2] || (uint32_t) bound != program)
        && ++differ <= 20) {
        printf("ge: webborder: MISMATCH: program %u holds %g %g %g where %g %g %g was skipped (program %d bound)\n",
               program, held[0], held[1], held[2], want[0], want[1], want[2], (int) bound);
        fflush(stdout);
    }
    if ((checked % 200000ull) == 0) {
        printf("ge: webborder: %llu skipped sends read back, %llu mismatches, %llu with another program bound\n",
               checked, differ, elsewhere);
        fflush(stdout);
    }
}

void portWebSamplerSync(uint32_t program, const int locations[2], float pushed[2][3])
{
    const int mode = samplerMode();
    for (int tile = 0; tile < 2; tile++) {
        if (locations[tile] < 0) continue;
        const bool held = pushed[tile][0] == borderFlags[tile][0] && pushed[tile][1] == borderFlags[tile][1]
            && pushed[tile][2] == borderFlags[tile][2];
        if (held && mode != 0) {
            if (mode == 2) samplerChecked(program, locations[tile], borderFlags[tile]);
            continue;
        }
        glUniform3fv(locations[tile], 1, borderFlags[tile]);
        for (int i = 0; i < 3; i++) pushed[tile][i] = borderFlags[tile][i];
    }
}

bool portWebSamplerFlags(int tile, uint32_t cms, uint32_t cmt, bool linear)
{
    if (tile < 0 || tile >= 2) return false;
    const GLfloat flags[3] = {cms == 0x10 ? 1.0f : 0.0f,
                              cmt == 0x10 ? 1.0f : 0.0f, linear ? 1.0f : 0.0f};
    const bool changed = borderFlags[tile][0] != flags[0]
        || borderFlags[tile][1] != flags[1]
        || borderFlags[tile][2] != flags[2];
    for (int i = 0; i < 3; i++) borderFlags[tile][i] = flags[i];
    return changed;
}

#ifdef GE_BORDER_PROGRAMS
bool portWebBorderPrograms(void)
{
    static const bool on = [] {
        const char *maybe_off = getenv("GE_BORDER_PROGRAMS");
        return !(maybe_off && maybe_off[0] == '0');
    }();
    return on;
}
#endif

#ifdef __EMSCRIPTEN__
uint32_t portWebMirrorClamp(void)
{
    const auto context = emscripten_webgl_get_current_context();
    emscripten_webgl_enable_extension(context, "EXT_texture_filter_anisotropic");
    return emscripten_webgl_enable_extension(context, "EXT_texture_mirror_clamp_to_edge")
        ? GL_MIRROR_CLAMP_TO_EDGE : GL_MIRRORED_REPEAT;
}

void portWebTextureUploaded(uint32_t id) { if (id) uploadedTextures.insert(id); }
void portWebTextureDeleted(uint32_t id) { uploadedTextures.erase(id); }
bool portWebTextureHasPixels(uint32_t id) { return uploadedTextures.count(id) != 0; }
#endif
