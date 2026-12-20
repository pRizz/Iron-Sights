/* Startup shader batch for KHR_parallel_shader_compile. Included from
 * gfx_opengl.cpp so it reuses that file's build steps unchanged: every program
 * is issued without a status query, and finished only once the browser reports
 * its link complete, because any earlier query blocks the page's main thread. */
#include <emscripten/html5.h>
#include "../web/shader_parallel.h"

#ifndef GL_COMPLETION_STATUS_KHR
#define GL_COMPLETION_STATUS_KHR 0x91B1
#endif

static std::vector<struct GlShaderBuild> web_shader_batch;
static std::vector<struct GlRetBuild> web_twin_batch; /* PERF(FORK-130): the retained twins in flight */

bool portWebShaderBatchSupported(void) {
    return emscripten_webgl_enable_extension(emscripten_webgl_get_current_context(), "KHR_parallel_shader_compile");
}

size_t portWebShaderBatchIssue(uint64_t shader_id0, uint32_t shader_id1) {
    web_shader_batch.emplace_back();
    gfx_opengl_shader_build_begin(&web_shader_batch.back(), shader_id0, shader_id1);
    return web_shader_batch.size() - 1;
}

/* never blocks; a lost context reports every program complete */
bool portWebShaderBatchReady(size_t index) {
    GLint done = GL_FALSE;
    glGetProgramiv(web_shader_batch[index].program, GL_COMPLETION_STATUS_KHR, &done);
    return done != GL_FALSE;
}

struct ShaderProgram* portWebShaderBatchFinish(size_t index) {
    return gfx_opengl_shader_build_finish(&web_shader_batch[index]);
}

void portWebShaderBatchClear(void) {
    std::vector<struct GlShaderBuild>().swap(web_shader_batch);
    std::vector<struct GlRetBuild>().swap(web_twin_batch);
}

bool portWebTwinWanted(void) {
    static int wanted = -1;
    if (wanted < 0) {
        const char* e = getenv("GE_WEB_TWINS");
        wanted = !(e != NULL && e[0] == '0');
    }
    return wanted && gfx_room_cache == 2 && portLoadAheadPart(2);
}

size_t portWebTwinIssue(struct ShaderProgram* program) {
    if (program == nullptr || gl_ret_programs.count(program)) {
        return SIZE_MAX;
    }
    /* No twin for a sky or water program: its fragment shader reads vGeSkyQ,
     * which only the interpreter's vertex shader writes, and WebGL refuses
     * the link (MAC-002's note in gl_ret_program_issue). None is ever drawn
     * retained, so none was ever built. */
    struct CCFeatures cc = { 0 };
    gfx_cc_get_features(program->shader_id0, program->shader_id1, &cc);
    if (cc.opt_ge_sky_pixdiv) {
        return SIZE_MAX;
    }
    web_twin_batch.emplace_back();
    if (!gl_ret_program_issue(program, &web_twin_batch.back(), false)) {
        web_twin_batch.pop_back();
        return SIZE_MAX;
    }
    return web_twin_batch.size() - 1;
}

bool portWebTwinReady(size_t index) {
    GLint done = GL_FALSE;
    glGetProgramiv(web_twin_batch[index].program, GL_COMPLETION_STATUS_KHR, &done);
    return done != GL_FALSE;
}

void portWebTwinFinish(size_t index) {
    gl_ret_program_finish(&web_twin_batch[index]);
}
