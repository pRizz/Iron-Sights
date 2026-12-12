/* ---- FORK-130: GE_GPUPROF=<file>, GPU time by render pass -----------------
 *
 * Included by gfx_opengl.cpp. A measuring aid for the benchmark runs
 * (scripts/port/benchmarks.md, "GPU time by pass"); off, each mark is one
 * test of a flag.
 *
 * WHY: the benchmark's Render ms and the samplers see processor time only. A
 * frame the GPU bounds (multisampling, the post passes, a large window) shows
 * there as nothing in particular. This file times the GPU's own work, split
 * by the pass that asked for it.
 *
 * WHAT: between start_frame and end_frame exactly one GL_TIME_ELAPSED query
 * is open (they cannot nest). Each backend entry that draws names its
 * section with gl_gpuprof_mark; a mark for another section closes the open
 * query and opens the next, so a run of draws of one kind is one query. A
 * pass that draws through the ordinary entries (the reflection cube draws
 * rooms) holds its section with gl_gpuprof_hold until it releases it. State
 * set between two marks is charged to the section before it.
 *
 * Results are read kGpuLag frames late, when the GPU has long finished them,
 * so reading does not hold a frame back. Reading them is still a question
 * to the driver in a per-frame path, which AGENTS.md's Render performance
 * rule forbids in play: that is why this exists only under GE_GPUPROF, and a
 * run with it on gives GPU figures, not frame rates to compare.
 *
 * FILE: `# ge-gpuprof 1 ...`, a line of column names, then one row a frame:
 * the frame's number, the game tick and stage read when it started (the
 * render thread draws a tick behind the game, so a row's tick can be one
 * late), the queries it used, the marks dropped for want of a query, and
 * nanoseconds for each section. Rows are kept in memory and written once:
 * by the benchmark's end (portProfileAtEnd, port_profile.c) or at exit.
 *
 * NOT HERE: the browser build (EXT_disjoint_timer_query_webgl2 reads through
 * other calls and only after the page has yielded) and the buffer swap,
 * which is after end_frame.
 * ------------------------------------------------------------------------ */

#include <atomic>

enum GlGpuSection {
    GPS_SCENE,   /* draw_triangles: props, characters, guns, effects, HUD */
    GPS_ROOMS,   /* the retained room draws (room_cache = 2) */
    GPS_CLEAR,   /* clear_framebuffer */
    GPS_RESOLVE, /* the multisample resolve, plain or N64-style */
    GPS_COPY,    /* copy_framebuffer: the blit to the window among them */
    GPS_BLOOM,   /* bloom_begin's capture and bloom_end's blur and add */
    GPS_ENV,     /* screen reflections: the copy and the sphere map */
    GPS_ENVCUBE, /* the level's reflection cube, its room draws included */
    GPS_GLINT,   /* Gun Glint */
    GPS_GLASS,   /* Glass Reflections */
    GPS_GRADE,   /* Tone Mapping, with its exposure reading, and Glow */
    GPS_XRAY,    /* Enemy X-Ray's passes */
    GPS_COUNT
};

static const char* const kGlGpuSectionNames[GPS_COUNT] = { "scene", "rooms", "clear", "resolve", "copy",  "bloom",
                                                           "env",   "envcube", "glint", "glass", "grade", "xray" };

static const uint32_t kGpuLag = 4;       /* frames between a query's end and its reading */
static const uint32_t kGpuQueries = 512; /* section changes a frame can time */
static const uint32_t kGpuDefaultRows = 200000u;

struct GlGpuFrame {
    uint32_t frame;
    int tick, stage;
    uint32_t used, dropped;
    GLuint ids[kGpuQueries];
    uint8_t section[kGpuQueries];
};

struct GlGpuRow {
    uint32_t frame;
    int tick, stage;
    uint32_t queries, dropped;
    uint32_t ns[GPS_COUNT];
};

/* -1 = GE_GPUPROF not read yet, 0 = off, 1 = timing */
static int gl_gpuprof_state = -1;
static const char* gl_gpu_path;
static GlGpuFrame gl_gpu_frames[kGpuLag];
static GlGpuFrame* gl_gpu_open; /* the frame being drawn, between start_frame and end_frame */
static int gl_gpu_section = -1, gl_gpu_held = -1;
static uint32_t gl_gpu_frame_no;
static GlGpuRow* gl_gpu_rows;
static uint32_t gl_gpu_capacity;
static std::atomic<uint32_t> gl_gpu_count;
static std::atomic<bool> gl_gpu_written;

extern "C" {
extern int g_GlobalTickCount; /* s32, lv.c */
extern int g_StageNum;        /* s32 */
void portProfileAtEnd(void (*hook)(void));
}

/* Runs on the game thread at a benchmark's end, or from exit(): rows the
 * render thread has finished are below gl_gpu_count and are not written to
 * again, so they can be read without stopping it. */
static void gl_gpuprof_write(void) {
    if (gl_gpuprof_state != 1 || gl_gpu_written.exchange(true)) return;
    const uint32_t count = gl_gpu_count.load();
    FILE* maybe_file = fopen(gl_gpu_path, "w");
    if (maybe_file == NULL) {
        printf("ge: gpuprof: cannot create %s\n", gl_gpu_path);
        fflush(stdout);
        return;
    }
    fprintf(maybe_file, "# ge-gpuprof 1 lag=%u queries=%u unit=ns\nframe,tick,stage,queries,dropped", kGpuLag,
            kGpuQueries);
    for (int s = 0; s < GPS_COUNT; s++) fprintf(maybe_file, ",%s", kGlGpuSectionNames[s]);
    fputc('\n', maybe_file);
    for (uint32_t i = 0; i < count; i++) {
        const GlGpuRow& row = gl_gpu_rows[i];
        fprintf(maybe_file, "%u,%d,%d,%u,%u", row.frame, row.tick, row.stage, row.queries, row.dropped);
        for (int s = 0; s < GPS_COUNT; s++) fprintf(maybe_file, ",%u", row.ns[s]);
        fputc('\n', maybe_file);
    }
    fclose(maybe_file);
    printf("ge: gpuprof: wrote %u frames to %s\n", count, gl_gpu_path);
    fflush(stdout);
}

static void gl_gpuprof_init(void) {
    const char* maybe_path = getenv("GE_GPUPROF");
    const char* maybe_max = getenv("GE_GPUPROF_MAX");
    gl_gpuprof_state = 0;
    if (maybe_path == NULL || maybe_path[0] == '\0') return;
#ifdef __EMSCRIPTEN__
    printf("ge: gpuprof: not in the browser build\n");
#else
    if (!GLAD_GL_VERSION_3_3 || glGenQueries == NULL || glGetQueryObjectui64v == NULL) {
        printf("ge: gpuprof: this GL has no timer queries, off\n");
        fflush(stdout);
        return;
    }
    gl_gpu_capacity = (maybe_max != NULL && atoi(maybe_max) > 0) ? (uint32_t)atoi(maybe_max) : kGpuDefaultRows;
    gl_gpu_rows = (GlGpuRow*)malloc((size_t)gl_gpu_capacity * sizeof(GlGpuRow));
    if (gl_gpu_rows == NULL) {
        printf("ge: gpuprof: no memory for %u rows, off\n", gl_gpu_capacity);
        fflush(stdout);
        return;
    }
    for (uint32_t i = 0; i < kGpuLag; i++) {
        gl_gpu_frames[i].used = 0;
        glGenQueries((GLsizei)kGpuQueries, gl_gpu_frames[i].ids);
    }
    gl_gpu_path = maybe_path;
    gl_gpuprof_state = 1;
    portProfileAtEnd(gl_gpuprof_write);
    atexit(gl_gpuprof_write);
    printf("ge: gpuprof: timing the GPU by pass into %s (%u rows, read %u frames late)\n", gl_gpu_path,
           gl_gpu_capacity, kGpuLag);
#endif
    fflush(stdout);
}

/* The frame that used this slot kGpuLag frames ago becomes a row. */
static void gl_gpuprof_collect(GlGpuFrame* slot) {
    const uint32_t at = gl_gpu_count.load();
    if (at >= gl_gpu_capacity) return;
    GlGpuRow& row = gl_gpu_rows[at];
    row.frame = slot->frame;
    row.tick = slot->tick;
    row.stage = slot->stage;
    row.queries = slot->used;
    row.dropped = slot->dropped;
    for (int s = 0; s < GPS_COUNT; s++) row.ns[s] = 0;
    for (uint32_t i = 0; i < slot->used; i++) {
        GLuint64 ns = 0;
        glGetQueryObjectui64v(slot->ids[i], GL_QUERY_RESULT, &ns);
        const uint64_t sum = (uint64_t)row.ns[slot->section[i]] + ns;
        row.ns[slot->section[i]] = sum > 0xFFFFFFFFull ? 0xFFFFFFFFu : (uint32_t)sum;
    }
    gl_gpu_count.store(at + 1);
}

static void gl_gpuprof_switch(int section) {
    if (gl_gpu_open == NULL) return;
    if (gl_gpu_held >= 0) section = gl_gpu_held;
    if (section == gl_gpu_section) return;
    GlGpuFrame* f = gl_gpu_open;
    if (f->used == kGpuQueries) {
        f->dropped++; /* out of queries: the time stays with the open section */
        return;
    }
    if (gl_gpu_section >= 0) glEndQuery(GL_TIME_ELAPSED);
    glBeginQuery(GL_TIME_ELAPSED, f->ids[f->used]);
    f->section[f->used++] = (uint8_t)section;
    gl_gpu_section = section;
}

/* What follows is this section's work, until the next mark. */
static inline void gl_gpuprof_mark(int section) {
    if (gl_gpuprof_state <= 0) return;
    gl_gpuprof_switch(section);
}

/* As mark, and every mark until gl_gpuprof_release is charged here too. */
static inline void gl_gpuprof_hold(int section) {
    if (gl_gpuprof_state <= 0) return;
    gl_gpu_held = -1;
    gl_gpuprof_switch(section);
    gl_gpu_held = section;
}

static inline void gl_gpuprof_release(void) {
    gl_gpu_held = -1;
}

static void gl_gpuprof_start_frame(void) {
    if (gl_gpuprof_state < 0) gl_gpuprof_init();
    if (gl_gpuprof_state <= 0) return;
    GlGpuFrame* slot = &gl_gpu_frames[gl_gpu_frame_no % kGpuLag];
    if (slot->used != 0) gl_gpuprof_collect(slot);
    slot->frame = gl_gpu_frame_no;
    slot->tick = g_GlobalTickCount;
    slot->stage = g_StageNum;
    slot->used = slot->dropped = 0;
    gl_gpu_open = slot;
    gl_gpu_section = gl_gpu_held = -1;
    gl_gpuprof_switch(GPS_SCENE);
}

static void gl_gpuprof_end_frame(void) {
    if (gl_gpu_open == NULL) return;
    if (gl_gpu_section >= 0) glEndQuery(GL_TIME_ELAPSED);
    gl_gpu_open = NULL;
    gl_gpu_section = gl_gpu_held = -1;
    gl_gpu_frame_no++;
}
