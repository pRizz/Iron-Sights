#ifndef MIDAS_WEB_SHADER_PARALLEL_H
#define MIDAS_WEB_SHADER_PARALLEL_H
/* Startup shader batch for KHR_parallel_shader_compile (shader_parallel.inl). */
#include <stddef.h>
#include <stdint.h>
struct ShaderProgram;
bool portWebShaderBatchSupported(void);
size_t portWebShaderBatchIssue(uint64_t shader_id0, uint32_t shader_id1);
bool portWebShaderBatchReady(size_t index);
struct ShaderProgram* portWebShaderBatchFinish(size_t index);
void portWebShaderBatchClear(void);
/* PERF(FORK-130): the retained twin of a finished program (the level
 * reflection's rooms are drawn with it), issued and finished the same way.
 * Wanted: the rooms are being captured and GE_WEB_TWINS is not 0. Issue
 * returns the twin's index, or SIZE_MAX when the program has none. */
bool portWebTwinWanted(void);
size_t portWebTwinIssue(struct ShaderProgram* program);
bool portWebTwinReady(size_t index);
void portWebTwinFinish(size_t index);
#endif
