#ifndef PORT_BUILD_ARCH_H
#define PORT_BUILD_ARCH_H

/* The architecture this build was compiled for, as the crash reports'
 * `architecture` tag, the 64-bit `ge: sys: build` log line and
 * build-info.json name it (LP64-007 Task 2): "x86_64", "i686", "aarch64",
 * "wasm32", else "unknown". It reads only the compiler's predefined macros,
 * so one source names each package. scripts/port/buildinfo.cmake gives
 * build-info.json the same names. */
static inline const char *portBuildArchitecture(void)
{
#if defined(__wasm32__) || defined(__EMSCRIPTEN__)
    return "wasm32";
#elif defined(__x86_64__)
    return "x86_64";
#elif defined(__i386__)
    return "i686";
#elif defined(__aarch64__)
    return "aarch64";
#else
    return "unknown";
#endif
}

/* The system this build was compiled for, as the About box names it
 * (MAC-003 Task 9): "Windows", "Linux", "macOS", "Web", else "unknown". Like
 * portBuildArchitecture it reads only the compiler's predefined macros, so
 * every harness and tool can use it. Emscripten is tested first: it defines
 * __unix__, and its older releases defined __linux__ too, so a test for Linux
 * ahead of it could name the browser build Linux. Windows is _WIN32, which
 * MinGW and MSVC define for both widths. __APPLE__ with __MACH__ is true on
 * tvOS as well as macOS, so the tvOS trees' GE_TVOS (CMakeLists.txt) is
 * tested first (TV-003 Task 9). */
static inline const char *portBuildPlatform(void)
{
#if defined(__EMSCRIPTEN__)
    return "Web";
#elif defined(_WIN32)
    return "Windows";
#elif defined(GE_TVOS)
    return "tvOS";
#elif defined(__APPLE__) && defined(__MACH__)
    return "macOS";
#elif defined(__linux__)
    return "Linux";
#else
    return "unknown";
#endif
}

#endif
