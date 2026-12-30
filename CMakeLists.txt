cmake_minimum_required(VERSION 3.16)
# macOS (MAC-004 decision 4; MAC-006 decision 1, scripts/port/macos_mac_006.md):
# every tree is built for one macOS, 11.0, the oldest an Apple Silicon Mac runs,
# not the building Mac's own. Set before project(), which reads it. A tree
# holding an empty value, or one this line set before (GE_MACOS_TARGET_APPLIED,
# or 26.0, MAC-004's value, in a tree configured before that was recorded),
# takes the current one; any other non-empty -D, or MACOSX_DEPLOYMENT_TARGET,
# still wins, for a measuring build. macos_build.py reads
# GE_MACOS_DEPLOYMENT_TARGET from this line. A toolchain file (MinGW, the
# browser, tvOS) builds for another system and is left alone; cmake/tvos.cmake
# sets its own oldest tvOS.
set(GE_MACOS_DEPLOYMENT_TARGET 11.0)
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin" AND NOT CMAKE_TOOLCHAIN_FILE
        AND NOT DEFINED ENV{MACOSX_DEPLOYMENT_TARGET}
        AND (NOT CMAKE_OSX_DEPLOYMENT_TARGET
             OR CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "${GE_MACOS_TARGET_APPLIED}"
             OR (NOT DEFINED GE_MACOS_TARGET_APPLIED AND CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "26.0")))
    set(CMAKE_OSX_DEPLOYMENT_TARGET ${GE_MACOS_DEPLOYMENT_TARGET} CACHE STRING
        "Oldest macOS the build runs on (MAC-006)" FORCE)
    set(GE_MACOS_TARGET_APPLIED ${GE_MACOS_DEPLOYMENT_TARGET} CACHE INTERNAL
        "The deployment target this file last set")
endif()
project(ge007 C)

# GoldenEye PC port build (docs/port/PORT-PLAN.md). 32-bit by default, which
# defuses the codebase's pointer<->s32 casts and keeps Gfx 8 bytes; 64-bit
# (Linux and macOS, per scripts/port/native_64bit_plan.md; Windows x64 with
# cmake/mingw-x86_64.cmake, per scripts/port/windows_x64_plan.md) by -DGE_POINTER_BITS=64.
# The N64 ROM build stays on the classic Makefile; this builds native and Wasm.

# Pointer width of the native build. Code never reads this; it reads IS_64_BIT.
# Validated before anything else can fail, so the message is the one reported.
set(GE_POINTER_BITS 32 CACHE STRING "Pointer width of the native build: 32 (default) or 64")
if(NOT GE_POINTER_BITS MATCHES "^(32|64)$")
    message(FATAL_ERROR "GE_POINTER_BITS must be 32 or 64")
endif()
if(GE_POINTER_BITS EQUAL 64)
    if(EMSCRIPTEN)
        message(FATAL_ERROR "The web build is 32-bit; GE_POINTER_BITS=64 is not supported")
    endif()
    # option() lives further down; the plain cache lookup is enough here.
    if(GE_ROMDATA_FALLBACK)
        message(FATAL_ERROR "GE_POINTER_BITS=64 requires runtime ROM loading (GE_ROMDATA_FALLBACK=OFF)")
    endif()
endif()
# Windows x64 (WIN64-001, scripts/port/windows_x64_plan.md): the MinGW toolchain
# fixes the width, so a toolchain and a GE_POINTER_BITS that disagree are
# refused rather than one of them silently winning.
if(WIN32)
    if(GE_POINTER_BITS EQUAL 64 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "GE_POINTER_BITS=64 on Windows needs the x86_64 MinGW toolchain (-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-x86_64.cmake)")
    elseif(GE_POINTER_BITS EQUAL 32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "The x86_64 MinGW toolchain builds only GE_POINTER_BITS=64; a 32-bit Windows build uses cmake/mingw-i686.cmake")
    endif()
    # The SDL2 MinGW development package's folder for this width.
    if(GE_POINTER_BITS EQUAL 64)
        set(GE_MINGW_TRIPLE x86_64-w64-mingw32)
    else()
        set(GE_MINGW_TRIPLE i686-w64-mingw32)
    endif()
endif()

# macOS (scripts/port/macos_plan.md): Apple Silicon and 64-bit pointers only.
# APPLE is false for the browser build and a MinGW cross build made on a Mac.
# It is true for tvOS (cmake/tvos.cmake, scripts/port/apple_tv_plan.md), which
# takes these checks too, availability included, against its oldest tvOS.
if(APPLE)
    if(NOT GE_POINTER_BITS EQUAL 64)
        message(FATAL_ERROR "macOS builds are 64-bit only: configure with -DGE_POINTER_BITS=64")
    endif()
    if(NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
        message(FATAL_ERROR "macOS builds are Apple Silicon only")
    endif()
    # A call to an API newer than the deployment target without an @available
    # check fails the build, so no change raises the oldest macOS by accident
    # (MAC-006 decision 1). It covers both classes, -new included.
    add_compile_options(-Werror=unguarded-availability)
endif()

# Upstream's switch for its i386 flags (-m32, the i386 symbol prefix of the
# asset objects, the i686 SDL3 folder) follows GE_POINTER_BITS, which stays
# the one width setting (FORK-148, UPS-002 decision 9). The browser build
# takes none of them; its place in upstream's scheme is settled with the
# browser's own stage of the merge.
if(GE_POINTER_BITS EQUAL 32 AND NOT EMSCRIPTEN)
    set(GE_32BIT ON CACHE BOOL "32-bit (i386) build with the old -m32 flags" FORCE)
else()
    set(GE_32BIT OFF CACHE BOOL "32-bit (i386) build with the old -m32 flags" FORCE)
endif()

# The converter oracle (LP64-004, scripts/port/native_64bit_lp64_004.md): a
# 32-bit headless build that also compiles the 64-bit ROM data converters and
# compares their output with the game's in-place conversions. Never shipped;
# validated where GE_HEADLESS is known, below.
option(GE_LP64_ORACLE "32-bit headless test build that checks the 64-bit ROM data converters against the in-place conversions" OFF)

# The comparison build (LP64-006 Task 4, FORK-089): at either width, headless or
# with video, it links port_compare_math.c's tanf, atanf and cosf and Arm's
# sinf, expf and powf (port_compare_math_arm*.c) in place of libm's, so the
# i686, x86_64, aarch64 and macOS builds compute them alike, and turns on the
# play harness (PORT_PLAY_HARNESS, port_playlog.h) in a 32-bit video build.
# Never a shipped build: package_linux.py and package_windows.py refuse it.
option(GE_COMPARE "LP64-006 comparison build: in-tree maths (tanf/atanf/cosf, Arm's sinf/expf/powf) and the play harness at either width. Never a shipped build" OFF)
option(GE_COMPARE_LIBM "With GE_COMPARE: keep libm's six maths functions (the twin that shows what the C library changes)" OFF)
if(GE_COMPARE_LIBM AND NOT GE_COMPARE)
    message(FATAL_ERROR "GE_COMPARE_LIBM=ON needs GE_COMPARE=ON")
endif()

set(CMAKE_C_STANDARD 11)

# No warnings in the 32-bit and web builds; the 64-bit branch replaces this.
set(GE_WARNING_OPTIONS -w)
include(cmake/shader_border.cmake) # midas_shader_border: the browser and tvOS
if(EMSCRIPTEN)
    include(cmake/emscripten.cmake)
elseif(GE_POINTER_BITS EQUAL 64)
    # -ffp-contract=off: no fused multiply-add, so floats round as on the N64 FPU
    # (the 32-bit build gets that from -mfpmath=sse; x86-64 and arm64 default to SSE/NEON).
    add_compile_options(-ffp-contract=off)
    # The LP64-002 gate: code mixing pointers with 32-bit integers does not
    # compile at 64 bits, so neither C nor C++ has -w (which would switch
    # -Werror= off). C++ needs only int-to-pointer-cast: it rejects the other
    # two conversions without a flag. Every other class the 64-bit build
    # printed is switched off by name, with the warnings it printed (headless /
    # video trees, GCC 13.3 on aarch64 and x86_64, identical). C:
    # incompatible-pointer-types 1820 / 1828, implicit-function-declaration
    # 226 / 226 (these two recounted at LP64-006's final review, each C file
    # compiled with -fsyntax-only and the class on), discarded-qualifiers 7,
    # format-truncation 4, overflow 2,
    # format-overflow 2, unused-result 1. C++ (video only):
    # deprecated-declarations 3 (std::filesystem::u8path, weapon_cache.cpp).
    # The first two C classes are left for later milestones; GCC 14 and later
    # make them errors by default, and naming them here keeps the verdict the
    # same there (only GCC 13.3 was run). The C log is clean. The C++ log keeps
    # eleven warnings that have no -W option, all in port/fast3d: ten
    # "initialized and declared 'extern'" (gfx_pc.cpp 8, gfx_roomcache.inl 2)
    # and one "null character(s) preserved in literal" (gfx_sdl2.cpp). The
    # MinGW x64 video tree (WIN64-001, GCC 13-win32) prints those and two
    # macro redefinitions, which have no option either: "M_PI" in
    # audio_pc.c (SDL_stdinc.h, then include/math.h) and "_WIN32_WINNT" in
    # about.cpp.
    # discarded-qualifiers is GCC's name: clang does not know it, and under
    # port_macos.c's -Werror an unknown warning option is an error (MAC-001).
    set(GE_WARNING_OPTIONS
        $<$<COMPILE_LANGUAGE:CXX>:-Werror=int-to-pointer-cast>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-declarations>
        $<$<COMPILE_LANGUAGE:C>:-Werror=int-conversion>
        $<$<COMPILE_LANGUAGE:C>:-Werror=pointer-to-int-cast>
        $<$<COMPILE_LANGUAGE:C>:-Werror=int-to-pointer-cast>
        $<$<COMPILE_LANGUAGE:C>:-Wno-incompatible-pointer-types>
        $<$<COMPILE_LANGUAGE:C>:-Wno-implicit-function-declaration>
        $<$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:GNU>>:-Wno-discarded-qualifiers>
        $<$<COMPILE_LANGUAGE:C>:-Wno-format-truncation>
        $<$<COMPILE_LANGUAGE:C>:-Wno-overflow>
        $<$<COMPILE_LANGUAGE:C>:-Wno-format-overflow>
        $<$<COMPILE_LANGUAGE:C>:-Wno-unused-result>)
    # Clang (macOS, MAC-001) prints 18 more classes where GCC's log is clean.
    # Each is switched off by name with the warnings a clean headless build
    # printed (Apple clang 21.0.0, 9,343 in all); never -w. FORK-093 has one
    # line a class for the twelve that can mark a defect, whose every site
    # was read first. microsoft-anon-tag 8148 (-fms-extensions' anonymous
    # struct members), pointer-sign 621, empty-body 217, macro-redefined 82,
    # comment 81, pragma-pack 46, implicit-enum-enum-cast 29,
    # implicit-const-int-float-conversion 29, pointer-bool-conversion 23,
    # unused-value 21, switch 13, format-security 12, parentheses 9,
    # tautological-constant-out-of-range-compare 5, shift-op-parentheses 2,
    # non-literal-null-conversion 2, logical-not-parentheses 2,
    # parentheses-equality 1. The three -Werror= checks above are the same for
    # both compilers. unknown-warning-option comes first and counts nothing
    # on the clang these were counted with: an older or newer clang (CI's
    # runner image has its own Xcode) may not know one of these names, and
    # says so with a warning that port_macos.c's -Werror would make an error.
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        foreach(GE_CLANG_CLASS unknown-warning-option microsoft-anon-tag pointer-sign empty-body macro-redefined comment
                pragma-pack implicit-enum-enum-cast implicit-const-int-float-conversion
                pointer-bool-conversion unused-value switch format-security parentheses
                tautological-constant-out-of-range-compare shift-op-parentheses
                non-literal-null-conversion logical-not-parentheses parentheses-equality)
            list(APPEND GE_WARNING_OPTIONS $<$<COMPILE_LANGUAGE:C>:-Wno-${GE_CLANG_CLASS}>)
        endforeach()
        # C++ (the video tree, MAC-002) prints two classes: macro-redefined 13
        # (the game's M_PI family in include/math.h after the system's, which
        # libc++'s <cmath> now reaches first) and null-character 1 (a NUL
        # inside a string literal, port/fast3d/gfx_sdl2.cpp).
        foreach(GE_CLANG_CLASS unknown-warning-option macro-redefined null-character)
            list(APPEND GE_WARNING_OPTIONS $<$<COMPILE_LANGUAGE:CXX>:-Wno-${GE_CLANG_CLASS}>)
        endforeach()
    endif()
else()
    add_compile_options(-m32 -msse2 -mfpmath=sse)
    if(GE_LP64_ORACLE)
        # GCC's -w also silences a -Werror=, so the oracle build gives -w to
        # every source but the converters, after add_executable below.
        set(GE_WARNING_OPTIONS)
    endif()
endif()

# GE_CCACHE: compile through ccache (a rebuild after a branch switch or a
# clean then costs seconds). Opt-in: OFF (the default) leaves the compile
# commands as they are even where ccache happens to be installed; AUTO = use
# it if found; ON = required. A launcher given on the command line
# (-DCMAKE_C_COMPILER_LAUNCHER=...) is left alone. Not covered: the asset
# objects below (custom commands, not through the launcher), and the .incbin
# TUs (port/src/segments.c, port/src/ramrom_data.c) are a known hazard -
# ccache keys on the preprocessed source, which does not contain the bytes an
# .incbin pulls in, and whether it spots the directive inside an asm("...")
# string depends on its version (not tested here: no ccache on the machine
# this was written on). With it on, make sure those two recompile when the
# data they embed changes.
set(GE_CCACHE OFF CACHE STRING "Compile through ccache: OFF (default), AUTO (if found), ON (required)")
set_property(CACHE GE_CCACHE PROPERTY STRINGS OFF AUTO ON)
if(GE_CCACHE AND NOT CMAKE_C_COMPILER_LAUNCHER AND NOT CMAKE_CXX_COMPILER_LAUNCHER)
    find_program(GE_CCACHE_PROGRAM ccache)
    if(GE_CCACHE_PROGRAM)
        set(CMAKE_C_COMPILER_LAUNCHER ${GE_CCACHE_PROGRAM})
        set(CMAKE_CXX_COMPILER_LAUNCHER ${GE_CCACHE_PROGRAM})
        message(STATUS "GE_CCACHE: compiling through ${GE_CCACHE_PROGRAM}")
    elseif(NOT GE_CCACHE STREQUAL "AUTO")
        message(FATAL_ERROR "GE_CCACHE=${GE_CCACHE} but no ccache was found (install it, or -DGE_CCACHE=OFF)")
    endif()
endif()

# GE_32BIT: the pre-x64 i386 build (-m32 everywhere, i386 PE symbol prefix,
# i386 SDL), kept so testers can A/B against the 64-bit one.
# cmake/mingw-i686.cmake turns it on; the default native build is 64-bit.
option(GE_32BIT "32-bit (i386) build with the old -m32 flags" OFF)
# A toolchain that is already 32-bit (MSYS2 mingw32, a native i686 compiler)
# needs the same i386 symbol prefix, SDL triple and fallback rule.
if(CMAKE_SIZEOF_VOID_P EQUAL 4 AND NOT EMSCRIPTEN)
    set(GE_32BIT ON CACHE BOOL "32-bit (i386) build with the old -m32 flags" FORCE)
endif()
if(GE_32BIT)
    add_compile_options(-m32)
endif()

add_compile_options(
    # Use SSE scalar floats so every operation rounds to single precision like
    # the N64 FPU; x87's 80-bit excess precision flips borderline comparisons
    # (it broke the stan.c tile-walk edge test and room visibility in Egypt).
    -fno-strict-aliasing
    -fwrapv
    -funsigned-char
    # crash-handler EBP-chain walk (port/src/main.c) needs real frame pointers
    -fno-omit-frame-pointer
    # DWARF in every build (incl. Windows PE): zero runtime cost, and it
    # upgrades crash symbolization from symbol+offset to file:line
    # (addr2line/gdb work on the exe directly)
    -g
    # -O2, keeping the flags that defuse decompiled-code UB (-fno-strict-aliasing
    # -fwrapv -funsigned-char -msse2 -mfpmath=sse); verified pixel-identical to
    # the old -Og build (see docs/port/optimisation-inventory.md).
    -O2
    # (Audit recipe: swap the -w in GE_WARNING_OPTIONS for -Wreturn-type and rebuild,
    # since falling off a non-void function is live UB at -O2. Keep the tree clean.)
    ${GE_WARNING_OPTIONS}
    # C-only: game code is self-contained against repo-local headers;
    # fast3d C++ needs hosted stdlib and no ms-extensions quirks.
    $<$<COMPILE_LANGUAGE:C>:-ffreestanding>
    $<$<COMPILE_LANGUAGE:C>:-fms-extensions>
    # A sanitizer build gives each global its own red zone (LP64-005 Task 2):
    # common symbols get none, and -fno-common makes a global defined twice a
    # link error. Shipped builds keep -fcommon. GE_SANITIZE is read here, before
    # its option() line below: a -DGE_SANITIZE=ON is already in the cache, and an
    # unset one reads as false, as the option's OFF default would. The choice
    # stays in -fcommon's place so the plain build's flags keep their order.
    $<$<COMPILE_LANGUAGE:C>:$<IF:$<BOOL:${GE_SANITIZE}>,-fno-common,-fcommon>>
    # -ffreestanding also drops GCC's builtins: give sqrtf back (bit-exact,
    # see the header). Two items, not SHELL:, so a path with spaces survives.
    $<$<COMPILE_LANGUAGE:C>:-include>
    "$<$<COMPILE_LANGUAGE:C>:${CMAKE_SOURCE_DIR}/src/game/port_mathbuiltins.h>"
)
# GE_EXTRA_OPT (empty by default): flags added AFTER the -O2 above, so they win -
# e.g. "-march=ivybridge;-O3" for one machine's CPU
# (2026-11-20 benchmark). Never an FMA target (-march=haswell / broadwell or
# newer): fused multiply-adds round differently from the players' builds - a
# desync risk; ivybridge has AVX and no FMA.
set(GE_EXTRA_OPT "" CACHE STRING "Compiler flags appended after -O2 (a ;-list), e.g. -march=ivybridge;-O3")
if(GE_EXTRA_OPT)
    add_compile_options(${GE_EXTRA_OPT})
endif()
# -no-pie: the compiled-in asset objects (below) are built -fno-pic so their
# pointer-laden .data needs no PIC indirection; a PIE final link would reject
# their R_386_32 / R_X86_64_32 relocations. MinGW PE has no PIE concept and
# its gcc driver rejects the flag, so it is ELF-only.
# The exe image is itself DL memory (static display lists, oddtextures.c),
# so both platforms pin it at 0x10000000: above the N64 segment range that
# gfx_pc.cpp seg_addr tells apart from host addresses, below the 0x20000000
# memp arena (pcsched.c).
if(GE_32BIT)
    add_link_options(-m32)
endif()
if(WIN32)
    # Statically link libstdc++/libgcc so the exe needs no extra DLLs, set the
    # image base above the N64 segment range so gfx_pc.cpp seg_addr can tell
    # addresses from segment refs, and use a 16MB stack (recursive room/portal
    # walks overflow 1MB).
    if(GE_POINTER_BITS EQUAL 64)
        # WIN64-001: no -m32, and no fixed low image base or ASLR opt-out.
        # MinGW links x64 images dynamic-base and high-entropy, which puts the
        # image, heaps and stacks above 4 GB as PORT_IS_HOST_ADDR needs;
        # portLp64CheckAddressSpace (port_lp64.c) checks that at startup.
        add_link_options(-static-libgcc -static-libstdc++ -Wl,--stack,16777216)
    else()
    add_link_options(-static-libgcc -static-libstdc++
                     -Wl,--image-base=0x10000000 -Wl,--disable-dynamicbase
                     -Wl,--stack,16777216)   # the link map is ProjectMidas.map, named where the target is made
    endif()
    link_libraries(dbghelp comctl32 comdlg32)
elseif(NOT EMSCRIPTEN AND GE_POINTER_BITS EQUAL 32)
    add_link_options(-no-pie -Wl,-Ttext-segment=0x10000000)
endif()

# The game's defines and include path, once: the tree's own (here) and the
# asset objects' hand-built command line (ASSET_C_FLAGS below) both use them.
set(GE_DEFS
    VERSION_US LANG_US REFRESH_NTSC
    LEFTOVERDEBUG LEFTOVERSPECTRUM BUGFIX_R0
    NONMATCHING AVOID_UB _LANGUAGE_C
)
add_compile_definitions(${GE_DEFS})
if(WIN32)
    # MinGW's ANSI-stdio layer defines static inline sprintf/printf wrappers
    # that collide with GE's own sprintf (src/sprintf.c, bespoke semantics).
    add_compile_definitions(__USE_MINGW_ANSI_STDIO=0)
endif()

# port/include: shim<->scheduler interface (port_libultra.h). src/libultra:
# lets vitbl.c resolve <io/viint.h>. Both appended LAST, so no include that
# resolved before can be shadowed.
set(PORT_PUBLIC_INCLUDE include)
if(EMSCRIPTEN)
    # libc++ must find its standard-header wrappers before the N64 headers.
    set(PORT_PUBLIC_INCLUDE $<$<COMPILE_LANGUAGE:C>:${CMAKE_SOURCE_DIR}/include>)
endif()
set(PORT_GAME_INCLUDE src src/game src/inflate)
if(GE_POINTER_BITS EQUAL 64)
    # The game's src/sched.h shadows the C library's <sched.h>, which GCC 13's
    # libstdc++ reaches from C++20 <chrono> through <pthread.h>; the C++ renderer
    # (port/fast3d) needs no header from the game folders. The 32-bit list is
    # unchanged: the Linux release image's GCC 11 (Ubuntu 22.04) compiled and
    # linked the 32-bit renderer with it (at 79138e5); that its <chrono> never
    # reaches <sched.h> is inferred from that, not traced.
    set(PORT_GAME_INCLUDE $<$<COMPILE_LANGUAGE:C>:${CMAKE_SOURCE_DIR}/src>
        $<$<COMPILE_LANGUAGE:C>:${CMAKE_SOURCE_DIR}/src/game>
        $<$<COMPILE_LANGUAGE:C>:${CMAKE_SOURCE_DIR}/src/inflate>)
endif()
include_directories(. ${PORT_PUBLIC_INCLUDE} include/ultra64 include/PR ${PORT_GAME_INCLUDE}
                    port/include src/libultra)
# Upstream's list of the same folders, plain, for the asset objects' own
# command line (ASSET_C_FLAGS below).
set(GE_INCLUDE_DIRS . include include/ultra64 include/PR src src/game src/inflate
                    port/include src/libultra)

# Game logic: everything in src/game.
file(GLOB GAME_SRC CONFIGURE_DEPENDS src/game/*.c)

# Engine layer: the src/*.c files the N64 build compiles, minus N64-only
# machinery the port deletes (boot chain, TLB pager, rmon, usb, crash handler).
file(GLOB ENGINE_SRC_ALL CONFIGURE_DEPENDS src/*.c)
set(ENGINE_EXCLUDE boot tlb_manage tlb_hardwire rmon usb debug crash motor)
# motor.c is GE's own osMotor* implementation over raw PIF-ram DMA - not
# backable by the shim; port/src/motor_stub.c provides the API.
set(ENGINE_SRC)
foreach(f ${ENGINE_SRC_ALL})
    get_filename_component(base ${f} NAME_WE)
    if(NOT base IN_LIST ENGINE_EXCLUDE)
        list(APPEND ENGINE_SRC ${f})
    endif()
endforeach()

# gu math: explicit list — only the files resolving actually-undefined gu/sins/
# coss symbols. Do NOT glob the dir: sqrtf.s/libm_vals.s are asm-backed, and
# sinf.c/cosf.c (fsin/fcos) are superseded by libm sinf/cosf (link -lm below).
set(GU_SRC
    src/libultra/gu/align.c        # guAlignF
    src/libultra/gu/coss.c         # coss (s16 sine-table cosine)
    src/libultra/gu/lookat.c       # guLookAt
    src/libultra/gu/lookatref.c    # guLookAtReflect
    src/libultra/gu/mtxutil.c      # guMtxF2L (+ guMtxIdentF used by ortho/perspective)
    src/libultra/gu/normalize.c    # guNormalize
    src/libultra/gu/ortho.c        # guOrtho
    src/libultra/gu/perspective.c  # guPerspective/guPerspectiveF
    src/libultra/gu/rotate.c       # guRotate/guRotateF
    src/libultra/gu/scale.c        # guScale/guScaleF
    src/libultra/gu/sins.c         # sins (s16 sine-table)
    src/libultra/gu/translate.c    # guTranslate
    # ---- AUDIO: the real AL synthesizer, which only builds Acmd lists that
    # port/src/audio_pc.c executes. bnkf.c is deliberately absent because
    # audio_stubs.c has the big-endian-aware alBnkfNew.
    src/libultra/audio/sl.c
    src/libultra/audio/synthesizer.c
    src/libultra/audio/event.c
    src/libultra/audio/heapinit.c
    src/libultra/audio/heapalloc.c
    src/libultra/audio/cents2ratio.c
    src/libultra/audio/copy.c
    src/libultra/audio/synaddplayer.c
    src/libultra/audio/synallocfx.c
    src/libultra/audio/synallocvoice.c
    src/libultra/audio/syndelete.c
    src/libultra/audio/synfreevoice.c
    src/libultra/audio/synsetfxmix.c
    src/libultra/audio/synsetpan.c
    src/libultra/audio/synsetpitch.c
    src/libultra/audio/synsetpriority.c
    src/libultra/audio/synsetvol.c
    src/libultra/audio/synstartvoice.c
    src/libultra/audio/synstartvoiceparam.c
    src/libultra/audio/synstopvoice.c
    src/libultra/audio/load.c
    src/libultra/audio/save.c
    src/libultra/audio/resample.c
    src/libultra/audio/filter.c
    src/libultra/audio/mainbus.c
    src/libultra/audio/auxbus.c
    src/libultrare/audio/drvrNew.c
    src/libultrare/audio/reverb.c
    src/libultrare/audio/env.c
    # MUSIC: the compressed-MIDI sequencer
    src/libultra/audio/cseq.c
    src/libultra/audio/csplayer.c
    src/libultra/audio/cspgetstate.c
    src/libultra/audio/cspplay.c
    src/libultra/audio/cspsetseq.c
    src/libultra/audio/cspsetvol.c
    src/libultra/audio/cspstop.c
    src/libultra/audio/seqpsetbank.c
    src/libultra/audio/seqplayer.c   # __lookupVoice/__vsVol/__initFromBank... shared voice machinery
    src/libultra/audio/seq.c
)

# ---------------------------------------------------------------------------
# Compiled-in assets.
#
# The N64 build compiles each asset .c into its own elf, so every Model.c reuses
# the same internal symbol names (proptextures, ModelNode_0x018, ...) and
# stan/setup/bg files reuse tile_0/padlist/header. Globbing them into one
# executable would cause thousands of duplicate definitions, so each asset TU is
# compiled separately and objcopy'd so only its file symbol (CarmourguardZ,
# Ump_setupameZ, ...) stays global:
#
#   DIRECT assets define their file symbol in the C; objcopy -G keeps just it.
#   SEG    assets (models, bg) don't define it anywhere (on N64 it's the
#          address of the linked blob). The TU is compiled with
#          -fno-toplevel-reorder -malign-data=abi -fno-common
#          -fno-zero-initialized-in-bss, which reproduces the N64 file layout
#          in .data byte-for-byte, and objcopy --add-symbol plants the file
#          symbol at .data offset 0. The layout must match because
#          load_object_fill_header finds Textures/RootNode by offset arithmetic.
#
# The per-file list is generated (port/generated/asset_manifest.cmake) by
# scripts/port/gen_asset_aliases.py. Rerun it if assets or the link surface
# change; it is not a configure-time glob.
#
# Known caveats: bg .c interior point tables, ANIM_DATA_* streams and
# oddtextures texel data are big-endian blobs.
# Pointer width: the -fno-toplevel-reorder/-malign-data=abi layout matches the
# N64 file only with 4-byte pointers, so the SEG models kept in the exe
# (PORT_ASSET_KEEP_SYMS) are 32-bit-only; the 64-bit build serves them from
# the ROM. -fno-pic on x86-64 needs the -no-pie link above.
if(GE_32BIT)
    set(ASSET_C_ARCH -m32)
else()
    set(ASSET_C_ARCH)
endif()
set(ASSET_C_FLAGS
    -std=gnu11
    ${ASSET_C_ARCH} -malign-data=abi
    -fms-extensions -ffreestanding -fno-strict-aliasing -fwrapv -funsigned-char
    -fno-common -fno-zero-initialized-in-bss -fno-toplevel-reorder -fno-pic
    -Og -w)
# the tree's defines and include path (GE_DEFS / GE_INCLUDE_DIRS above), spelled for a command line
foreach(d ${GE_DEFS})
    list(APPEND ASSET_C_FLAGS -D${d})
endforeach()
foreach(i ${GE_INCLUDE_DIRS})
    if(i STREQUAL ".")
        list(APPEND ASSET_C_FLAGS -I${CMAKE_SOURCE_DIR})
    else()
        list(APPEND ASSET_C_FLAGS -I${CMAKE_SOURCE_DIR}/${i})
    endif()
endforeach()

if(NOT CMAKE_OBJCOPY)
    set(CMAKE_OBJCOPY objcopy)
endif()
set(ASSET_OBJ_DIR ${CMAKE_BINARY_DIR}/asset_obj)
file(MAKE_DIRECTORY ${ASSET_OBJ_DIR})

# i386 PE/COFF prefixes C symbols with `_` (x86-64 PE and ELF don't), so add
# it here to the manifest's C-level names before objcopy uses them (like
# port/include/asmsym.h).
if(WIN32 AND GE_32BIT)
    set(ASSET_SYM_PREFIX "_")
else()
    set(ASSET_SYM_PREFIX "")
endif()

# Every file asset, including inline-texture menu models, comes from the user's
# ROM; with GE_ROMDATA_FALLBACK=OFF all generated asset objects are dropped and
# their weak file symbols resolve to NULL (ob_end.seg always lives in ob_seg.s).
set(PORT_ASSET_KEEP_SYMS "") # empty: the inline-texture menu models are served from the ROM too (romfile_model.c)
function(port_asset_record obj sym)
    if(PORT_ASSET_KEEP_SYMS AND ${sym} IN_LIST PORT_ASSET_KEEP_SYMS)
        set_property(GLOBAL APPEND PROPERTY PORT_ASSET_OBJS_KEEP ${obj})
    else()
        set_property(GLOBAL APPEND PROPERTY PORT_ASSET_OBJS_SERVED ${obj})
    endif()
endfunction()

# An asset object's dependencies: the compiler's own list of every header the
# TU read (a depfile), where the generator takes one from a custom command -
# Ninja always, the Makefile generators from CMake 3.20. Elsewhere, the old
# hand-kept list: the source and the four headers the asset data is built
# from (setup ai-list bytes come from aicommands2.h's macros, so it must stay
# in it; if an AI macro edit has no effect there, the asset object is stale).
if(CMAKE_GENERATOR MATCHES "Ninja" OR
   (CMAKE_GENERATOR MATCHES "Makefiles" AND NOT CMAKE_VERSION VERSION_LESS 3.20))
    set(ASSET_DEPFILES ON)
else()
    set(ASSET_DEPFILES OFF)
endif()
set(ASSET_HEADER_DEPS
    ${CMAKE_SOURCE_DIR}/src/bondtypes.h
    ${CMAKE_SOURCE_DIR}/src/bondconstants.h
    ${CMAKE_SOURCE_DIR}/src/bondaicommands.h
    ${CMAKE_SOURCE_DIR}/src/aicommands2.h)

# One asset TU -> asset_obj/<sym>.o with only its file symbol global. ARGN =
# extra objcopy arguments (port_add_asset_seg's --add-symbol).
function(port_add_asset src sym)
    set(obj ${ASSET_OBJ_DIR}/${sym}.o)
    if(ASSET_DEPFILES)
        # the depfile names the object as Ninja knows it: relative to the build tree
        file(RELATIVE_PATH objrel ${CMAKE_BINARY_DIR} ${obj})
        set(depflags -MD -MT ${objrel} -MF ${obj}.d)
        set(depargs DEPENDS ${CMAKE_SOURCE_DIR}/${src} DEPFILE ${obj}.d)
    else()
        set(depflags)
        set(depargs DEPENDS ${CMAKE_SOURCE_DIR}/${src} ${ASSET_HEADER_DEPS})
    endif()
    add_custom_command(OUTPUT ${obj}
        COMMAND ${CMAKE_C_COMPILER} ${ASSET_C_FLAGS} ${depflags} -c ${CMAKE_SOURCE_DIR}/${src} -o ${obj}.raw
        COMMAND ${CMAKE_OBJCOPY} -G ${ASSET_SYM_PREFIX}${sym} ${ARGN} ${obj}.raw ${obj}
        ${depargs}
        COMMENT "asset ${sym}" VERBATIM)
    port_asset_record(${obj} ${sym})
endfunction()

# Asset TU whose C defines the file symbol itself (stan/setup/brief/text):
# localize everything else.
function(port_add_asset_direct src sym)
    port_add_asset(${src} ${sym})
endfunction()

# Asset TU with no file symbol of its own (Model.c, bg .c): localize all
# internals and plant the file symbol at .data offset 0 (the file start).
function(port_add_asset_seg src sym)
    port_add_asset(${src} ${sym} --add-symbol ${ASSET_SYM_PREFIX}${sym}=.data:0,global,object)
endfunction()

include(${CMAKE_SOURCE_DIR}/port/generated/asset_manifest.cmake)
get_property(ASSET_OBJS_KEEP GLOBAL PROPERTY PORT_ASSET_OBJS_KEEP)
get_property(ASSET_OBJS_SERVED GLOBAL PROPERTY PORT_ASSET_OBJS_SERVED)
# GE_ROMDATA_FALLBACK OFF: drop the served asset objects (models/bg/setups/
# stans/text/briefs) - the exe then carries none of Rare's data and the ROM
# is mandatory. ON keeps them for the GE_ROMDATA=0 / missing-ROM fallback.
if(GE_ROMDATA_FALLBACK)
    set(ASSET_OBJS ${ASSET_OBJS_KEEP} ${ASSET_OBJS_SERVED})
else()
    set(ASSET_OBJS ${ASSET_OBJS_KEEP})
    message(STATUS "GE_ROMDATA_FALLBACK=OFF: dropping the served asset objects from the exe (ROM mandatory)")
endif()
set_source_files_properties(${ASSET_OBJS} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)

# Loose single-TU asset data (unique symbol names; compiled like game code):
set(ASSET_LOOSE_SRC
    assets/oddtextures.c         # s_*image + globalDL_* (texel data is BE: renders wrong until swapped; resolves image_bank externs)
    assets/rarewarelogo.c        # logo data; only reachable once _rarewarelogoSegment* aliases land (romdata wave)
    assets/font_dl.c             # dlBasicGeometry / dlZBufferGeometry / dlFastPipelineSetup: front.c/lv.c/title.c
                                 # gSPDisplayList(&dl...) them BY SYMBOL, so they stay in every build (the fontdl
                                 # SEGMENT copy comes off the ROM); 184 bytes
)
# ROM loading (docs/port/romdata.md): animation + fonts come off the
# user's ROM; these compiled copies stay only for GE_ROMDATA_FALLBACK (below).
set(ASSET_LOOSE_FALLBACK_SRC
    assets/animationtable_data.c    # animation_data segment blob (see animdata.c)
    assets/animationtable_entries.c # animation frame streams (see animdata.c)
    assets/font/fontBankGothic.c # TEXT WAVE: kerning + chartable + glyph bytes (composed by portFontBuildSegments)
    assets/font/fontZurichBold.c # TEXT WAVE: chartable + glyph bytes (kerning not extracted; zeros)
)
# animdata.c rebuilds the N64 animation segment images from these blobs by
# offset arithmetic - they must tile contiguously in declaration order.
# Kept at -Og with the tree at -O2: data-only TUs, layout is the contract.
set_source_files_properties(assets/animationtable_data.c assets/animationtable_entries.c
    PROPERTIES COMPILE_OPTIONS "-fno-toplevel-reorder;-malign-data=abi;-Og")
# ---------------------------------------------------------------------------

# Port layer (grows as PD-derived pieces land; see docs/port/).
file(GLOB PORT_SRC CONFIGURE_DEPENDS port/src/*.c)
# port_lp64.c (the 64-bit address check) has no code at 32 bits, but even its
# empty object adds a compiler ident to the Windows executable's .rdata.
# The 32-bit oracle build compiles it for the asset-class names.
if(NOT GE_POINTER_BITS EQUAL 64 AND NOT GE_LP64_ORACLE)
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_lp64.c
        ${CMAKE_SOURCE_DIR}/port/src/port_lp64_budget.c)
endif()
# The 64-bit stops' message box (port_lp64_notice.c, LP64-007 Task 6): only a
# 64-bit build has those stops (the oracle build compiles port_lp64.c for its
# class names only).
if(NOT GE_POINTER_BITS EQUAL 64)
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_lp64_notice.c)
endif()
# The XWayland pointer reset (port_xwayland_pointer.c, FORK-091) is for Linux
# native video builds (the video lists below drop it with input_pc.c); elsewhere
# its empty object would still add a compiler ident.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_xwayland_pointer.c)
endif()
# The macOS host functions (port_macos.h, MAC-001): the file includes dyld's
# headers, so only a macOS build compiles it, and under every warning. The
# player's folder (port_macos_data.c, MAC-003) includes sysdir.h: the same.
if(APPLE)
    set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_macos.c
        ${CMAKE_SOURCE_DIR}/port/src/port_macos_data.c APPEND PROPERTY
        COMPILE_OPTIONS -Wall -Wextra -Werror)
else()
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_macos.c
        ${CMAKE_SOURCE_DIR}/port/src/port_macos_data.c)
endif()
# Points to pixels and back (port_hidpi.h, MAC-002): only a macOS window has
# more than one pixel a point, and only macOS branches call these, so no
# other build compiles the file. Under every warning, like port_macos.c.
if(APPLE)
    set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_hidpi.c APPEND PROPERTY
        COMPILE_OPTIONS -Wall -Wextra -Werror)
else()
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_hidpi.c)
endif()
# The in-game updater's C files (port_update.h); the GE_VIDEO block below keeps
# them only where the updater is built.
set(UPDATER_SRC ${CMAKE_SOURCE_DIR}/port/src/port_update.c ${CMAKE_SOURCE_DIR}/port/src/port_update_core.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_install.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_archive.c ${CMAKE_SOURCE_DIR}/port/src/port_update_files.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_sha256.c ${CMAKE_SOURCE_DIR}/port/src/port_update_startup.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_swap.c ${CMAKE_SOURCE_DIR}/port/src/port_update_ui.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle.c ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle_swap.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle_plan.c ${CMAKE_SOURCE_DIR}/port/src/port_update_gate.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle_recover.c ${CMAKE_SOURCE_DIR}/port/src/port_update_page.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_move.c ${CMAKE_SOURCE_DIR}/port/src/port_update_offer.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_offer_ui.c ${CMAKE_SOURCE_DIR}/port/src/port_update_notice.c
    ${CMAKE_SOURCE_DIR}/port/src/port_update_notice_ui.c ${CMAKE_SOURCE_DIR}/port/src/port_update_removed_ui.c)
# RetroAchievements (port_ra.h, FORK-136): the client's C files and the
# rcheevos files they need (port/third_party/rcheevos/VENDORED.md). The
# GE_VIDEO block below keeps them only where GE_RETROACHIEVEMENTS builds them.
set(RA_SRC ${CMAKE_SOURCE_DIR}/port/src/port_ra_client.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_core.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_login.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_memory.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_memmap_us.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_report.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_fairplay.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_toast.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_levels.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_hold.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_play.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_game.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_console.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_pages.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_menu.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_badges.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_badge_draw.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_badge_rules.c
    ${CMAKE_SOURCE_DIR}/port/src/port_ra_site.c)
# port_ra_study.c is never one of the game's own files: a study build
# compiles it apart, as rcheevos is compiled.
list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_ra_study.c)
set(RCHEEVOS_DIR ${CMAKE_SOURCE_DIR}/port/third_party/rcheevos)
set(RCHEEVOS_SRC ${RCHEEVOS_DIR}/src/rc_client.c ${RCHEEVOS_DIR}/src/rc_compat.c ${RCHEEVOS_DIR}/src/rc_util.c
    ${RCHEEVOS_DIR}/src/rc_version.c
    ${RCHEEVOS_DIR}/src/rapi/rc_api_common.c ${RCHEEVOS_DIR}/src/rapi/rc_api_info.c
    ${RCHEEVOS_DIR}/src/rapi/rc_api_runtime.c ${RCHEEVOS_DIR}/src/rapi/rc_api_user.c
    ${RCHEEVOS_DIR}/src/rcheevos/alloc.c ${RCHEEVOS_DIR}/src/rcheevos/condition.c
    ${RCHEEVOS_DIR}/src/rcheevos/condset.c ${RCHEEVOS_DIR}/src/rcheevos/consoleinfo.c
    ${RCHEEVOS_DIR}/src/rcheevos/format.c ${RCHEEVOS_DIR}/src/rcheevos/lboard.c
    ${RCHEEVOS_DIR}/src/rcheevos/memref.c ${RCHEEVOS_DIR}/src/rcheevos/operand.c
    ${RCHEEVOS_DIR}/src/rcheevos/rc_validate.c ${RCHEEVOS_DIR}/src/rcheevos/richpresence.c
    ${RCHEEVOS_DIR}/src/rcheevos/runtime.c ${RCHEEVOS_DIR}/src/rcheevos/runtime_progress.c
    ${RCHEEVOS_DIR}/src/rcheevos/trigger.c ${RCHEEVOS_DIR}/src/rcheevos/value.c
    ${RCHEEVOS_DIR}/src/rhash/md5.c ${RCHEEVOS_DIR}/src/rhash/hash.c ${RCHEEVOS_DIR}/src/rhash/hash_rom.c)
# The models' list store (port_gdl_store.h, LP64-006 Task 11b) is the 64-bit
# build's alone: a 32-bit build converts as it always has (objecthandler_2.c).
if(NOT GE_POINTER_BITS EQUAL 64)
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_gdl_store.c)
endif()
# The ROM data converters (port_romconv.h) exist for 64-bit builds; at 32 bits
# only the oracle build compiles them, so no shipped 32-bit executable holds
# one. They make incompatible pointer types an error at both widths: the
# 64-bit build's -Wno-incompatible-pointer-types would hide a mismatched
# pointer, which the browser build's audit rejects.
file(GLOB ROMCONV_SRC CONFIGURE_DEPENDS port/src/romconv_*.c)
if(ROMCONV_SRC)
    if(NOT GE_POINTER_BITS EQUAL 64 AND NOT GE_LP64_ORACLE)
        list(REMOVE_ITEM PORT_SRC ${ROMCONV_SRC})
    else()
        set_property(SOURCE ${ROMCONV_SRC} APPEND PROPERTY COMPILE_OPTIONS -Werror=incompatible-pointer-types)
    endif()
endif()
if(NOT GE_LP64_ORACLE)
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_lp64_oracle.c)
endif()
# The comparison build's maths and sound lock (port_audio_lock.h): only in a
# GE_COMPARE build. The maths is port_compare_math.c (tanf, atanf and cosf)
# and, from MAC-001 Task 8, Arm's expf, powf and sinf (port_compare_math_arm.c,
# port_compare_math_arm_sinf.c; MIT, tools/THIRD_PARTY_NOTICES.txt). Its
# arithmetic must not fuse into multiply-adds at either width (64-bit builds
# already pass this).
set(GE_COMPARE_MATH_SRC
    ${CMAKE_SOURCE_DIR}/port/src/port_compare_math.c
    ${CMAKE_SOURCE_DIR}/port/src/port_compare_math_arm.c
    ${CMAKE_SOURCE_DIR}/port/src/port_compare_math_arm_sinf.c)
if(GE_COMPARE)
    set_property(SOURCE ${GE_COMPARE_MATH_SRC} APPEND PROPERTY COMPILE_OPTIONS -ffp-contract=off)
else()
    list(REMOVE_ITEM PORT_SRC ${GE_COMPARE_MATH_SRC} ${CMAKE_SOURCE_DIR}/port/src/port_audio_lock.c)
endif()
# Suspend images record 32-bit addresses: 64-bit builds report suspend points
# unavailable (port_state_unavailable.c) instead of compiling the serializer.
if(GE_POINTER_BITS EQUAL 64)
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_state.c)
else()
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_state_unavailable.c)
endif()
file(GLOB WEAPON_IMAGE_PACK CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets/port/weapon_icons/weapon_icons.rle")
set_source_files_properties(port/src/port_weapon_images.c PROPERTIES
    OBJECT_DEPENDS "${WEAPON_IMAGE_PACK}"
    COMPILE_OPTIONS "-Wa,-I${CMAKE_SOURCE_DIR}")

# GE_HEADLESS: no SDL at all (null renderer, silent audio), e.g. for a
# GE_32BIT ASan build where no 32-bit SDL exists. GE_SANITIZE adds ASan+UBSan
# (Linux gcc only).
option(GE_HEADLESS "Build without SDL (null renderer, no audio)" OFF)
option(GE_SANITIZE "AddressSanitizer + UBSan build (implies headless)" OFF)
if(GE_SANITIZE)
    # Only default to headless when GE_VIDEO wasn't explicitly requested -
    # a GE_VIDEO=ON + GE_SANITIZE=ON build (real fast3d/SDL3 renderer,
    # e.g. via Docker's from-source 32-bit SDL3) must NOT also pull in
    # headless_stubs.c, or duplicate-definition link errors result
    # (ge_sky_push, gfx_texture_cache_* defined in both gfx_pc.cpp and
    # headless_stubs.c).
    if(NOT GE_VIDEO)
        set(GE_HEADLESS ON)
    endif()
    # -g3 gives file:line in reports and no-sanitize-recover=all makes every UBSan
    # finding fatal; if deliberate decomp UB floods it, exempt specific checks here.
    # alignment is exempt: on 64-bit the rwdata slots (4-byte words) and the
    # setup/intro records are read through structs with 8-byte members, which
    # x86-64 and arm64 handle (docs/port/sdl3-x64-migration.md 1.6).
    add_compile_options(-g3 -fsanitize=address -fsanitize=undefined
                        -fno-sanitize=alignment
                        -fno-omit-frame-pointer -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address -fsanitize=undefined)
    # Clang's undefined-behaviour checks (macOS, MAC-001 Task 6) report 43
    # source lines that GCC's build never did: GCC's -fsanitize=undefined
    # lacks float-cast-overflow, and its bounds and object-size checks do not
    # fire on these. None is a memory error AddressSanitizer sees, and all
    # but one are decompiled idioms in upstream-owned or strict-tier lines,
    # so three kinds are switched off by name, and a fourth for one file
    # (the owner's decision 2 of scripts/port/macos_mac_001.md). The sites,
    # from the 20 missions run with reports made non-fatal:
    #   array-bounds, 38 lines: an index past struct coord2d[4] where
    #     rect4f.points is used as a longer polygon (stan.c, chrprop.c,
    #     propobj.c: 37 lines), and one past struct hand[2] (gunfire.c);
    #   object-size, 1: stan.c:782, a record wider than the object it is
    #     read through (prefix = &stan_prefix, as decompiled);
    #   float-cast-overflow, 1: bondview2.c:5505, (s8)(frac * 255) with
    #     246.5;
    #   pointer-overflow, model.c alone, 1: model.c:5959, += 1 on a null
    #     uselessPointer. Every other file keeps the check.
    # The other two lines, stan.c:3472-3473 (member access through a null
    # pointer in a debug trace), were the fork's and use offsetof on macOS.
    # A report from AddressSanitizer is never switched off. GCC's options do
    # not change.
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        add_compile_options(-fno-sanitize=array-bounds,object-size,float-cast-overflow)
        set_property(SOURCE ${CMAKE_SOURCE_DIR}/src/game/model.c APPEND PROPERTY
            COMPILE_OPTIONS -fno-sanitize=pointer-overflow)
        # AddressSanitizer switches off the SDK's checked sprintf macro, and
        # the plain function is marked deprecated there: 78 warnings.
        add_compile_options($<$<COMPILE_LANGUAGE:C>:-Wno-deprecated-declarations>)
    endif()
    # gfx_pc.cpp's check of each display-list command word (LP64-003): a
    # development build only. It compiles to nothing at 32 bits.
    add_compile_definitions(GE_LP64_DL_CHECK)
    # ASan redzones put gaps between globals and break animdata's contiguous
    # tiling, so exempt the data-only TUs (manifest assets are already
    # uninstrumented).
    set_source_files_properties(assets/animationtable_data.c assets/animationtable_entries.c
        PROPERTIES COMPILE_OPTIONS "-fno-toplevel-reorder;-malign-data=abi;-Og;-fno-sanitize=all")
    set_source_files_properties(assets/oddtextures.c assets/rarewarelogo.c
        assets/font_dl.c assets/font/fontBankGothic.c assets/font/fontZurichBold.c
        PROPERTIES COMPILE_OPTIONS "-fno-sanitize=all")
endif()
if(GE_LP64_ORACLE)
    if(NOT GE_POINTER_BITS EQUAL 32)
        message(FATAL_ERROR "GE_LP64_ORACLE=ON is a 32-bit build (GE_POINTER_BITS=32)")
    endif()
    if(NOT GE_HEADLESS)
        message(FATAL_ERROR "GE_LP64_ORACLE=ON needs a headless build (GE_HEADLESS=ON)")
    endif()
    add_compile_definitions(GE_LP64_ORACLE)
endif()
if(GE_HEADLESS)
    # No SDL, so no box: the 64-bit stop notice does nothing.
    set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_lp64_notice.c APPEND PROPERTY
        COMPILE_DEFINITIONS PORT_LP64_NOTICE_HEADLESS)
    list(REMOVE_ITEM PORT_SRC
        ${CMAKE_SOURCE_DIR}/port/src/audio_pc.c
        ${CMAKE_SOURCE_DIR}/port/src/video.c
        ${CMAKE_SOURCE_DIR}/port/src/input_pc.c
        ${CMAKE_SOURCE_DIR}/port/src/port_trigger_sdl.c
        ${CMAKE_SOURCE_DIR}/port/src/port_xwayland_pointer.c
        ${CMAKE_SOURCE_DIR}/port/src/raphnet.c)
    # port_baked_trace.c includes <SDL3/SDL.h> for its bake thread; headless has no
    # SDL, so give it the CI shim, which also selects the thread-free path.
    set_source_files_properties(port/src/port_baked_trace.c PROPERTIES
        INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/scripts/port/sdl_shim")
    list(FILTER PORT_SRC EXCLUDE REGEX "/port/src/input_[a-z]+\\.c$")   # the files split out of input_pc.c
else()
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/headless_stubs.c)
endif()
# segments.c .incbin's the raw image bank (texture wave); ramrom_data.c
# .incbin's the gunbarrel swirl RLE blob and the 14 attract-demo
# recordings. Give the assembler the include paths and re-assemble when
# the blobs change.
set_source_files_properties(port/src/segments.c PROPERTIES
    COMPILE_OPTIONS "-Wa,-I${CMAKE_SOURCE_DIR}/assets/images/combined;-Wa,-I${CMAKE_SOURCE_DIR}/assets/music"
    OBJECT_DEPENDS "${CMAKE_SOURCE_DIR}/assets/images/combined/combined.bin;${CMAKE_SOURCE_DIR}/assets/music/sfx.ctl;${CMAKE_SOURCE_DIR}/assets/music/sfx.tbl;${CMAKE_SOURCE_DIR}/assets/music/instruments.ctl;${CMAKE_SOURCE_DIR}/assets/music/instruments.tbl;${CMAKE_SOURCE_DIR}/assets/music/music.sbk")
set(PORT_RAMROM_DEMO_BINS
    ramrom_Dam_1 ramrom_Dam_2 ramrom_Facility_1 ramrom_Facility_2
    ramrom_Facility_3 ramrom_Runway_1 ramrom_Runway_2 ramrom_BunkerI_1
    ramrom_BunkerI_2 ramrom_Silo_1 ramrom_Silo_2 ramrom_Frigate_1
    ramrom_Frigate_2 ramrom_Train)
list(TRANSFORM PORT_RAMROM_DEMO_BINS PREPEND ${CMAKE_SOURCE_DIR}/assets/ramrom/)
list(TRANSFORM PORT_RAMROM_DEMO_BINS APPEND .bin)
set_source_files_properties(port/src/ramrom_data.c PROPERTIES
    COMPILE_OPTIONS "-Wa,-I${CMAKE_SOURCE_DIR}/assets"
    OBJECT_DEPENDS "${CMAKE_SOURCE_DIR}/assets/ge007.u.2A4D50.usedby7F008DE4.bin;${PORT_RAMROM_DEMO_BINS}")
# osViModeTable[42]: compile the repo's REAL table (fr.c/sched.c read
# comRegs.hStart/width/xScale + fldRegs[].vStart/yScale/origin from it)
# instead of transcribing data into the shim.
list(APPEND PORT_SRC src/libultrare/io/vitbl.c)

# ---------------------------------------------------------------------------
# Video: fast3d interpreter + SDL3/OpenGL. OFF by default until the
# GE microcode opcode work lands (docs/port/ge-microcode.md); the null
# renderer in pcsched.c stays the headless default.
option(GE_VIDEO "Build the fast3d renderer (SDL3 + OpenGL)" OFF)
if(APPLE AND GE_VIDEO AND CMAKE_SYSTEM_NAME STREQUAL "tvOS")
    # TV-002 (scripts/port/apple_tv_tv_002.md), and SDL3 since UPS-004
    # (FORK-148): the tvOS video build links SDL3 static, built by
    # tvos_build.py for its SDK from the pinned archive, with SDL's OpenGL ES
    # code compiled in and the Menu patch.
    set(SDL3_TVOS_ROOT "${CMAKE_SOURCE_DIR}/build/tvos/deps/${GE_TVOS_SDK}" CACHE PATH "Prefix holding include/SDL3 and lib/libSDL3.a for the tvOS video build")
    if(NOT EXISTS "${SDL3_TVOS_ROOT}/lib/libSDL3.a")
        message(FATAL_ERROR "SDL3_TVOS_ROOT (${SDL3_TVOS_ROOT}) has no lib/libSDL3.a: run python3 scripts/port/tvos_build.py sdl --sdk ${GE_TVOS_SDK}, or pass -DSDL3_TVOS_ROOT=<prefix>")
    endif()
elseif(APPLE AND GE_VIDEO)
    # MAC-002, and SDL3 since UPS-004 (FORK-148): the macOS video build takes
    # SDL3 from one prefix, the pinned 3.4.18 that macos_build.py builds from
    # its source archive under build/mac/deps. Every tree takes that one, the
    # development trees and the release tree alike: nothing comes from
    # Homebrew, so every build of the fork has one SDL version.
    set(SDL3_MACOS_ROOT "${CMAKE_SOURCE_DIR}/build/mac/deps/sdl" CACHE PATH "Prefix holding include/SDL3 and lib/libSDL3.dylib for the macOS video build")
    if(NOT EXISTS "${SDL3_MACOS_ROOT}/lib/libSDL3.dylib")
        message(FATAL_ERROR "SDL3_MACOS_ROOT (${SDL3_MACOS_ROOT}) has no lib/libSDL3.dylib: run python3 scripts/port/macos_build.py --sdl-only, or pass -DSDL3_MACOS_ROOT=<prefix>")
    endif()
endif()
# The save backup's file panels (port_macos_panel.c, MAC-003): AppKit's own,
# sent their messages through libobjc, which the macOS video link already
# names. Only that build has a window for a panel to open over, so no other
# compiles the file, tvOS included (it has no AppKit). Under every warning,
# like port_macos.c.
# MAC-007: so are HDR Output's two calls (port_macos_edr.c, FORK-082).
if(APPLE AND GE_VIDEO AND NOT CMAKE_SYSTEM_NAME STREQUAL "tvOS")
    set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_macos_panel.c
        ${CMAKE_SOURCE_DIR}/port/src/port_macos_edr.c APPEND PROPERTY
        COMPILE_OPTIONS -Wall -Wextra -Werror)
else()
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_macos_panel.c
        ${CMAKE_SOURCE_DIR}/port/src/port_macos_edr.c)
endif()
# The in-game updater's questions of macOS (port_macos_update.c, FORK-095
# UPD-006): the app's signature through the Security framework, linked below.
# GE_MAC_UPDATER_BUILT is also what lets the updater itself in (GE_UPDATER).
# Only a macOS video build that asks for the updater compiles it: never tvOS,
# a headless or a comparison build. Under every warning, like port_macos.c.
# Off unless asked for: the release tree asks (macos_build.py, UPD-008).
option(GE_MAC_UPDATER "The in-game updater on macOS (macos_build.py turns it on)" OFF)
set(GE_MAC_UPDATER_BUILT OFF)
if(GE_MAC_UPDATER AND APPLE AND GE_VIDEO AND NOT CMAKE_SYSTEM_NAME STREQUAL "tvOS" AND NOT GE_COMPARE)
    set(GE_MAC_UPDATER_BUILT ON)
    set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_macos_update.c APPEND PROPERTY
        COMPILE_OPTIONS -Wall -Wextra -Werror)
else()
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_macos_update.c)
    if(GE_MAC_UPDATER)
        message(WARNING "GE_MAC_UPDATER=ON does nothing in this configuration: only a macOS video build (GE_VIDEO=ON) without GE_COMPARE has the updater's macOS code")
    endif()
endif()
# TV-006: HDR Brightness' sums (port_edr_math.c) ask the system nothing, so
# the tvOS video build shares them with the macOS one; no other build has
# HDR Brightness.
if(APPLE AND GE_VIDEO)
    set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_edr_math.c APPEND PROPERTY
        COMPILE_OPTIONS -Wall -Wextra -Werror)
else()
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_edr_math.c)
endif()

# Testing convenience: every solo mission, bonus stage and difficulty
# (incl. 007 mode) selectable regardless of save state. Progression logic
# untouched otherwise - saves still record normally.
option(GE_UNLOCK_ALL "Unlock all missions and difficulties (testing)" OFF)
if(GE_UNLOCK_ALL)
    add_compile_definitions(GE_UNLOCK_ALL=1)
endif()
# GE_COMPARE (declared at the top): the comparison build's defines.
if(GE_COMPARE)
    add_compile_definitions(GE_COMPARE=1)
    if(GE_COMPARE_LIBM)
        add_compile_definitions(GE_COMPARE_LIBM=1)
    endif()
endif()

# By default the exe carries none of Rare's data and exits without the user's ROM.
# -DGE_ROMDATA_FALLBACK=ON keeps compiled-in copies as a no-ROM fallback (see docs/port/romdata.md).
# FORK-113: Pose Lab, a development build for placing the first-person gun,
# hands and arms: the game's pose lookups take the figures an on-screen panel
# (Dear ImGui, tools/pose_lab) is trying, and the panel exports them. It
# builds into its own tree (scripts/port/pose_lab.py, scripts/port/pose_lab.md).
# Never a shipped build: package_linux.py and package_windows.py refuse it.
option(GE_POSE_LAB "FORK-113 Pose Lab: try gun, hand and ADS pose figures in a running game. Never a shipped build" OFF)
if(GE_POSE_LAB)
    if(NOT GE_VIDEO OR EMSCRIPTEN OR GE_XBOX)
        message(FATAL_ERROR "GE_POSE_LAB=ON needs a native GE_VIDEO=ON build")
    endif()
    add_compile_definitions(GE_POSE_LAB=1)
endif()
# FORK-129: Rumble Lab, a macOS development build for tuning Reload Feel
# (FORK-128) live: an on-screen panel (Dear ImGui, tools/rumble_lab) changes
# the figures and draws the mixed sound and the pulses sent on one strip. It
# builds into its own tree (scripts/port/rumble_lab.py, rumble_lab.md).
# Never a shipped build: the packaging tools refuse it.
option(GE_RUMBLE_LAB "FORK-129 Rumble Lab: tune Reload Feel in a running game. Never a shipped build" OFF)
if(GE_RUMBLE_LAB)
    if(NOT GE_VIDEO OR NOT APPLE OR CMAKE_SYSTEM_NAME STREQUAL "tvOS")
        message(FATAL_ERROR "GE_RUMBLE_LAB=ON needs a macOS GE_VIDEO=ON build")
    endif()
    if(GE_POSE_LAB)
        message(FATAL_ERROR "GE_RUMBLE_LAB=ON and GE_POSE_LAB=ON share the panel's hooks: build one lab at a time")
    endif()
    add_compile_definitions(GE_RUMBLE_LAB=1)
endif()
option(GE_ROMDATA_FALLBACK "Keep compiled-in copies of the ROM-served asset classes (GE_ROMDATA=0 / missing-ROM fallback)" OFF)
# The compiled-in SEG assets reproduce the N64 file layout only with 4-byte
# pointers (ASSET_C_FLAGS above), so the fallback is 32-bit-only. GE_32BIT is
# forced ON above whenever the toolchain itself is 32-bit.
if(GE_ROMDATA_FALLBACK AND NOT GE_32BIT)
    message(FATAL_ERROR "GE_ROMDATA_FALLBACK=ON needs a 32-bit build (-DGE_32BIT=ON): the compiled-in asset layout assumes 4-byte pointers")
endif()
if(GE_ROMDATA_FALLBACK)
    set_source_files_properties(port/src/segments.c port/src/ramrom_data.c port/src/romdata.c port/src/animdata.c
        PROPERTIES COMPILE_DEFINITIONS GE_ROMDATA_FALLBACK=1)
    list(APPEND ASSET_LOOSE_SRC ${ASSET_LOOSE_FALLBACK_SRC})
else()
    # The normal player build reads these blobs from the user's ROM at runtime.
    # Do not require extracted files merely to compile the guarded .incbin TUs.
    set_source_files_properties(port/src/segments.c port/src/ramrom_data.c
        PROPERTIES OBJECT_DEPENDS "")
endif()

if(EMSCRIPTEN)
    midas_web_sources(PORT_SRC)
    midas_web_assets(ASSET_LOOSE_SRC)
endif()

if(GE_VIDEO)
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 20) # gfx_cc.h uses operator<=> (PD builds C++20)
    include(port/fast3d/open_fonts_embed.cmake)
    midas_embed_open_fonts(OPEN_FONTS_DATA_SRC)
    # UPS-002 (FORK-148): upstream 1.1.0's port/src/port_puff.c is a second puff(), the
    # extractor's, which takes five arguments and has no caller in upstream's 1.1.0. Two
    # functions of one name cannot be linked, and with only upstream's built the fork's
    # callers passed it four arguments: the ROM setup window crashed reading its font
    # (rom_setup_audit.py), as an HD pack or an update package would have. So a video
    # build leaves upstream's out. A later upstream caller of it must be given a name of
    # its own first.
    list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_puff.c)
    set(FAST3D_SRC
        port/fast3d/about.cpp
        port/fast3d/weapon_cache.cpp
        port/fast3d/weapon_worker.cpp
        # zlib's puff, which the fork's PNG and package readers call (png_decode.cpp,
        # hd_texture_pack.cpp, port_update_archive.c) with its own four arguments
        port/fast3d/third_party/puff/puff.c
        ${OPEN_FONTS_DATA_SRC}
        port/fast3d/gfx_pc.cpp
        port/fast3d/gfx_shiny.cpp
        port/fast3d/gfx_cc.cpp
        port/fast3d/gfx_cc_glsl.cpp
        port/fast3d/gfx_opengl.cpp
        port/fast3d/gfx_sdl3.cpp
        port/fast3d/glad/glad.c
    )
    # FORK-051, FORK-052: the font sources need no game headers, and the game's
    # include directories shadow system ones (src/sched.h for <sched.h>, which
    # GCC 11's <algorithm> reaches through <pthread.h>), so they build with none.
    add_library(ge_open_fonts OBJECT port/fast3d/open_fonts.cpp port/fast3d/png_decode.cpp
        port/fast3d/enhanced_fonts.cpp port/fast3d/enhanced_font_masks.cpp
        port/fast3d/enhanced_fonts_download.cpp port/fast3d/enhanced_fonts_install.cpp
        port/fast3d/enhanced_fonts_http.cpp
        port/fast3d/hd_glyphs.cpp)   # FORK-100: fork-drawn HD glyph masks
    set_target_properties(ge_open_fonts PROPERTIES INCLUDE_DIRECTORIES "")
    list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_open_fonts>)
    # FORK-082: HDR Output's DXGI presenter (stubs off Windows). The Windows
    # SDK headers collide with the game's include directories, so like the
    # font sources it builds without them.
    add_library(ge_hdr_dxgi OBJECT port/fast3d/gfx_hdr_dxgi.cpp)
    set_target_properties(ge_hdr_dxgi PROPERTIES INCLUDE_DIRECTORIES "")
    if(WIN32 AND NOT GE_XBOX)
        # SDL3 since UPS-002 (FORK-148): the file includes <SDL3/SDL.h>
        if(SDL3_MINGW_ROOT)
            target_include_directories(ge_hdr_dxgi PRIVATE ${SDL3_MINGW_ROOT}/include)
        else()
            target_include_directories(ge_hdr_dxgi PRIVATE
                ${CMAKE_SOURCE_DIR}/third_party/SDL3-3.4.18/${GE_MINGW_TRIPLE}/include)
        endif()
    endif()
    list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_hdr_dxgi>)
    if(GE_POSE_LAB)
        include(tools/pose_lab/pose_lab.cmake) # FORK-113
        midas_pose_lab(FAST3D_SRC)
    endif()
    if(GE_RUMBLE_LAB)
        include(tools/rumble_lab/rumble_lab.cmake) # FORK-129
        midas_rumble_lab(FAST3D_SRC)
    endif()
    if(NOT EMSCRIPTEN AND NOT GE_XBOX)
        # FORK-053: player-installed HD texture packs (native only). Like the
        # font sources, it builds without the game's include directories.
        include(port/fast3d/hd_texture_scope_embed.cmake)
        midas_embed_hd_texture_scope(HD_TEXTURE_SCOPE_SRC)
        add_library(ge_hd_textures OBJECT port/fast3d/hd_textures.cpp
            port/fast3d/hd_texture_pack.cpp port/fast3d/hd_texture_format.cpp port/fast3d/hd_texture_prefetch.cpp
            port/fast3d/hd_texture_ahead.cpp
            port/fast3d/hd_textures_download.cpp port/fast3d/hd_download_engine.cpp)
        set_target_properties(ge_hd_textures PROPERTIES
            INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/port/include")
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND GE_POINTER_BITS EQUAL 32)
            # i686 stat otherwise rejects large inode numbers on modern mounts.
            target_compile_definitions(ge_hd_textures PRIVATE _FILE_OFFSET_BITS=64 _TIME_BITS=64)
        endif()
        list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_hd_textures> ${HD_TEXTURE_SCOPE_SRC})
    endif()
    # TV-003 Task 7: tvOS has no file picker, and its only folders are the app's
    # own, so no save import or export there.
    if(NOT EMSCRIPTEN AND NOT GE_XBOX AND NOT CMAKE_SYSTEM_NAME STREQUAL "tvOS")
        add_compile_definitions(GE_SAVE_TRANSFER=1)
        add_library(ge_save_transfer OBJECT port/fast3d/save_backup.cpp
            port/fast3d/save_restore.cpp port/fast3d/save_transfer.cpp)
        if(NOT WIN32)
            # FORK-092: zenity / kdialog runner for the Linux dialogs
            target_sources(ge_save_transfer PRIVATE port/fast3d/posix_dialog.cpp)
        endif()
        set_target_properties(ge_save_transfer PROPERTIES
            INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/port/include")
        if(WIN32)
            # SDL3 since UPS-002 (FORK-148): the files include <SDL3/SDL.h>
            if(SDL3_MINGW_ROOT)
                target_include_directories(ge_save_transfer PRIVATE ${SDL3_MINGW_ROOT}/include)
            else()
                target_include_directories(ge_save_transfer PRIVATE
                    ${CMAKE_SOURCE_DIR}/third_party/SDL3-3.4.18/${GE_MINGW_TRIPLE}/include)
            endif()
        elseif(CMAKE_SYSTEM_NAME STREQUAL "tvOS")
            target_include_directories(ge_save_transfer PRIVATE ${SDL3_TVOS_ROOT}/include)
        elseif(APPLE)
            target_include_directories(ge_save_transfer PRIVATE ${SDL3_MACOS_ROOT}/include) # <SDL3/SDL.h>, UPS-004
        elseif(SDL3_LINUX_ROOT)
            # SDL3 on Linux since UPS-003 (FORK-148): <SDL3/SDL.h>, from the
            # self-built prefix or, without one, the system's include folder
            target_include_directories(ge_save_transfer PRIVATE ${SDL3_LINUX_ROOT}/include)
        endif()
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND GE_POINTER_BITS EQUAL 32)
            target_compile_definitions(ge_save_transfer PRIVATE _FILE_OFFSET_BITS=64 _TIME_BITS=64)
        endif()
        list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_save_transfer>)
    endif()
    # FORK-131: the ROM setup window (port_rom_setup.h), which takes a dropped
    # or chosen ROM when romdataInit finds none: Windows, Linux and macOS
    # desktop builds (tvOS has no file to drop and no picker). Its C++ builds
    # without the game's include folders, as the save transfer's does, and
    # uses that target's zenity / kdialog runner on Linux and
    # port_macos_panel.c's NSOpenPanel on a Mac.
    set(ROM_SETUP_C_SRC ${CMAKE_SOURCE_DIR}/port/src/port_rom_setup_logic.c
        ${CMAKE_SOURCE_DIR}/port/src/port_rom_setup_copy.c)
    if(NOT EMSCRIPTEN AND NOT GE_XBOX AND NOT CMAKE_SYSTEM_NAME STREQUAL "tvOS")
        set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/romdata.c
            APPEND PROPERTY COMPILE_DEFINITIONS GE_ROM_SETUP=1)
        add_library(ge_rom_setup OBJECT port/src/port_rom_setup.cpp port/src/port_rom_setup_text.cpp
            port/src/port_rom_setup_platform.cpp)
        set_target_properties(ge_rom_setup PROPERTIES
            INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/port/include")
        if(WIN32)
            # SDL3 since UPS-002 (FORK-148): the files include <SDL3/SDL.h>
            if(SDL3_MINGW_ROOT)
                target_include_directories(ge_rom_setup PRIVATE ${SDL3_MINGW_ROOT}/include)
            else()
                target_include_directories(ge_rom_setup PRIVATE
                    ${CMAKE_SOURCE_DIR}/third_party/SDL3-3.4.18/${GE_MINGW_TRIPLE}/include)
            endif()
        elseif(APPLE)
            target_include_directories(ge_rom_setup PRIVATE ${SDL3_MACOS_ROOT}/include)
        elseif(SDL3_LINUX_ROOT)
            target_include_directories(ge_rom_setup PRIVATE ${SDL3_LINUX_ROOT}/include) # as ge_save_transfer
        endif()
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND GE_POINTER_BITS EQUAL 32)
            # As ge_hd_textures: i686 stat fails on a file with a 64-bit inode number.
            target_compile_definitions(ge_rom_setup PRIVATE _FILE_OFFSET_BITS=64 _TIME_BITS=64)
        endif()
        list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_rom_setup>)
    else()
        list(REMOVE_ITEM PORT_SRC ${ROM_SETUP_C_SRC})
    endif()
    # The in-game updater (port_update.h, FORK-095 UPD-002): Windows and Linux
    # desktop builds, and a macOS one that asks with GE_MAC_UPDATER (UPD-006,
    # GE_MAC_UPDATER_BUILT above), never a tvOS or comparison build. Its HTTPS
    # bridge builds without the game's include folders, as the transport it wraps does.
    # GE_UPDATE_TEST=ON lets a test build take a local fixture's address and
    # build number from the environment (scripts/port/update_fixture.py).
    option(GE_UPDATE_TEST "In-game updater test build: honour GE_UPDATE_TEST_* (never shipped)" OFF)
    if(NOT EMSCRIPTEN AND NOT GE_XBOX AND NOT GE_COMPARE AND (NOT APPLE OR GE_MAC_UPDATER_BUILT))
        # Only the files with its hooks need to know it is there: the
        # startup hooks, the Updates option, the per-frame pump (boss.c's
        # main loop) and the two menus' Updates pages (UPD-003).
        set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/main.c ${CMAKE_SOURCE_DIR}/port/src/port_startup.c
            ${CMAKE_SOURCE_DIR}/port/src/video.c ${CMAKE_SOURCE_DIR}/port/src/port_options.c
            ${CMAKE_SOURCE_DIR}/port/src/port_watchpages.c ${CMAKE_SOURCE_DIR}/src/game/front.c
            ${CMAKE_SOURCE_DIR}/src/boss.c
            APPEND PROPERTY COMPILE_DEFINITIONS GE_UPDATER=1)
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND GE_POINTER_BITS EQUAL 32)
            # As ge_hd_textures: i686 stat fails (EOVERFLOW) on a file with a
            # 64-bit inode number (btrfs, XFS, network and container mounts),
            # and the updater then took every installed file for missing:
            # no .old copies, no NAME.edited, obsolete files left (UPD-004).
            set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_update_files.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_startup.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle_swap.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle_plan.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_bundle_recover.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_move.c
                APPEND PROPERTY COMPILE_DEFINITIONS _FILE_OFFSET_BITS=64 _TIME_BITS=64)
        endif()
        add_library(ge_update_http OBJECT port/src/port_update_http.cpp)
        set_target_properties(ge_update_http PROPERTIES INCLUDE_DIRECTORIES "")
        list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_update_http>)
        if(GE_UPDATE_TEST)
            set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_update_startup.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_ui.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_page.c
                ${CMAKE_SOURCE_DIR}/port/src/port_update_offer_ui.c
                APPEND PROPERTY COMPILE_DEFINITIONS GE_UPDATE_TEST=1)
        endif()
    else()
        list(REMOVE_ITEM PORT_SRC ${UPDATER_SRC})
    endif()
    # RetroAchievements (port_ra.h, FORK-136; scripts/port/retro_achievements_plan.md):
    # off unless asked for. The Windows, Linux and macOS releases ask for it
    # since the plan's RA-005 (the workflow's build_win and build_win64
    # lines, linux_build.py, macos_build.py), as tvos_update.py does.
    # Windows, Linux and macOS desktop builds (the plan's "desktop first",
    # and RA-MAC) and an Apple TV build (RA-TV, whose request code has a
    # POST now: port_tvos_http.m), never a browser or Xbox build, a
    # comparison build or a lab. rcheevos and the request pump build
    # without the game's include folders, which shadow the C library's.
    # GE_RA_TEST=ON lets a test build send its requests to a stand-in server
    # on 127.0.0.1 (scripts/port/ra_stub_server.py); no release configures it.
    option(GE_RETROACHIEVEMENTS "RetroAchievements client (FORK-136): casual mode; the releases turn it on" OFF)
    option(GE_RA_TEST "RetroAchievements test build: honour GE_RA_TEST_HOST (never shipped)" OFF)
    # GE_RA_STUDY=ON adds to `ra report` what the set reads, from rcheevos'
    # internal records (port_ra_study.c, RA-002); no release configures it.
    option(GE_RA_STUDY "RetroAchievements study build: ra report lists every reference (never shipped)" OFF)
    if((GE_RA_TEST OR GE_RA_STUDY) AND NOT GE_RETROACHIEVEMENTS)
        message(FATAL_ERROR "GE_RA_TEST=ON and GE_RA_STUDY=ON need GE_RETROACHIEVEMENTS=ON")
    endif()
    if(GE_RETROACHIEVEMENTS AND (EMSCRIPTEN OR GE_XBOX OR GE_COMPARE OR GE_POSE_LAB OR GE_RUMBLE_LAB))
        message(FATAL_ERROR "GE_RETROACHIEVEMENTS=ON is for Windows, Linux, macOS and Apple TV builds, never a browser or Xbox build, never a comparison build, never a lab")
    endif()
    if(GE_RETROACHIEVEMENTS)
        # Only the files with its hooks need to know it is there: the ROM's
        # hash (romdata.c), the per-tick call and the pop-ups (boss.c), the
        # console's `ra` command (port_console.c), a Suspend Point's copy
        # of the set's progress (port_state.c), and the Achievement
        # Challenges control: its action (joy_port.c), its name on a
        # controller (input_pc.c) and its Controls row (port_watchpages.c).
        # RA-004: the Achievements pages in the Options folder (front.c) and
        # on the watch (port_watchpages.c), and their three settings' rows
        # (port_options.c).
        set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/romdata.c ${CMAKE_SOURCE_DIR}/src/boss.c
            ${CMAKE_SOURCE_DIR}/port/src/port_console.c ${CMAKE_SOURCE_DIR}/port/src/port_state.c
            ${CMAKE_SOURCE_DIR}/port/src/joy_port.c ${CMAKE_SOURCE_DIR}/port/src/input_pc.c
            ${CMAKE_SOURCE_DIR}/port/src/port_watchpages.c
            ${CMAKE_SOURCE_DIR}/src/game/front.c ${CMAKE_SOURCE_DIR}/port/src/port_options.c
            APPEND PROPERTY COMPILE_DEFINITIONS GE_RETROACHIEVEMENTS=1)
        set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_ra_client.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_report.c
            ${CMAKE_SOURCE_DIR}/port/src/port_ra_play.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_console.c
            ${CMAKE_SOURCE_DIR}/port/src/port_ra_menu.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_badges.c
            APPEND PROPERTY INCLUDE_DIRECTORIES ${RCHEEVOS_DIR}/include)
        if(GE_RA_TEST)
            set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_ra_client.c
                ${CMAKE_SOURCE_DIR}/port/src/port_ra_badges.c
                APPEND PROPERTY COMPILE_DEFINITIONS GE_RA_TEST=1)
        endif()
        # RA-004: a badge's PNG to its texels, through the fonts' decoder
        # (png_decode.h); no game headers, as ge_open_fonts.
        add_library(ge_ra_badge_png OBJECT port/src/port_ra_badge_png.cpp)
        set_target_properties(ge_ra_badge_png PROPERTIES
            INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/port/fast3d;${CMAKE_SOURCE_DIR}/port/include")
        list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_ra_badge_png>)
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND GE_POINTER_BITS EQUAL 32)
            # As ge_hd_textures: i686 stat and fopen fail on a 64-bit inode number.
            # The login store alone: rc_client's records hold a time_t, so
            # port_ra_client.c is compiled as ge_rcheevos is.
            set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_ra_login.c
                APPEND PROPERTY COMPILE_DEFINITIONS _FILE_OFFSET_BITS=64 _TIME_BITS=64)
        endif()
        add_library(ge_rcheevos OBJECT ${RCHEEVOS_SRC})
        set_target_properties(ge_rcheevos PROPERTIES
            INCLUDE_DIRECTORIES "${RCHEEVOS_DIR}/include;${RCHEEVOS_DIR}/src"
            COMPILE_DEFINITIONS "RC_HASH_NO_DISC;RC_HASH_NO_ZIP;RC_HASH_NO_ENCRYPTED"
            C_STANDARD 99)
        # Its character tests and clock, kept apart from the game's own
        # (the header says why); the vendored files stay unmodified.
        # SHELL: keeps this -include beside its file: upstream 1.1.0 gives
        # every C file an -include of its own (port_mathbuiltins.h, above),
        # and CMake drops a repeated option, which left this header on the
        # line as a second source file and failed the compile (FORK-148).
        target_compile_options(ge_rcheevos PRIVATE
            "SHELL:-include \"${CMAKE_SOURCE_DIR}/port/src/port_ra_rcheevos_prefix.h\"")
        if(GE_RA_STUDY)
            # Compiled as rcheevos is, whose internal records it reads.
            set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_ra_client.c
                ${CMAKE_SOURCE_DIR}/port/src/port_ra_report.c ${CMAKE_SOURCE_DIR}/port/src/port_ra_memory.c
                APPEND PROPERTY COMPILE_DEFINITIONS GE_RA_STUDY=1)
            add_library(ge_ra_study OBJECT port/src/port_ra_study.c)
            set_target_properties(ge_ra_study PROPERTIES
                INCLUDE_DIRECTORIES "${RCHEEVOS_DIR}/include;${RCHEEVOS_DIR}/src;${CMAKE_SOURCE_DIR}/port/include"
                COMPILE_DEFINITIONS "RC_HASH_NO_DISC;RC_HASH_NO_ZIP;RC_HASH_NO_ENCRYPTED"
                C_STANDARD 99)
            list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_ra_study>)
        endif()
        add_library(ge_http_async OBJECT port/src/port_http_async.cpp)
        set_target_properties(ge_http_async PROPERTIES INCLUDE_DIRECTORIES "")
        list(APPEND FAST3D_SRC $<TARGET_OBJECTS:ge_rcheevos> $<TARGET_OBJECTS:ge_http_async>)
    else()
        list(REMOVE_ITEM PORT_SRC ${RA_SRC})
    endif()
    add_compile_definitions(GE_VIDEO=1)
    # The picture digest (port_gfx_digest.h, LP64-006 Task 7) wraps the
    # renderer only in a comparison build; no shipped build compiles it.
    if(GE_COMPARE)
        list(APPEND FAST3D_SRC port/src/port_gfx_digest.cpp)
    endif()
    # The play log (port_playlog.h, LP64-005 Task 8), lockstep
    # (port_lockstep.h, LP64-006 Task 2) and the simulation trace
    # (port_simtrace.h, Task 3) are empty in a 32-bit build with video, the
    # shipped kind; like port_lp64.c, an empty object would add a compiler
    # ident to the Windows executable's .rdata. A comparison build
    # (GE_COMPARE) keeps them: there PORT_PLAY_HARNESS is 1 at either width.
    if(NOT GE_POINTER_BITS EQUAL 64 AND NOT GE_COMPARE)
        list(REMOVE_ITEM PORT_SRC ${CMAKE_SOURCE_DIR}/port/src/port_playlog.c
            ${CMAKE_SOURCE_DIR}/port/src/port_lockstep.c
            ${CMAKE_SOURCE_DIR}/port/src/port_simtrace.c)
    endif()

    # GE_GPU: the SDL_GPU renderer beside GL ([display] renderer=gpu,
    # docs/port/sdl-gpu-renderer.md). Shaders are compiled at runtime with
    # shaderc (GLSL -> SPIR-V) and converted with spirv-cross (SPIR-V -> MSL),
    # both linked statically. The libraries: Linux from the distro's packages, MinGW from
    # scripts/port/build_gpu_mingw.sh (third_party/gpu-mingw/<triple>, or
    # GE_GPU_MINGW_ROOT). The i386 builds have no such libraries.
    if(WIN32)
        if(GE_32BIT)
            set(GE_GPU_MINGW_TRIPLE i686-w64-mingw32)
        else()
            set(GE_GPU_MINGW_TRIPLE x86_64-w64-mingw32)
        endif()
        set(GE_GPU_MINGW_ROOT "${CMAKE_SOURCE_DIR}/third_party/gpu-mingw/${GE_GPU_MINGW_TRIPLE}"
            CACHE PATH "shaderc + spirv-cross built for MinGW (scripts/port/build_gpu_mingw.sh)")
        # only that folder: the toolchain file confines finds to the MinGW
        # sysroot, and lifting that alone lets the host's /usr/include win
        set(GE_GPU_FIND_INC PATHS ${GE_GPU_MINGW_ROOT}/include NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
        set(GE_GPU_FIND_LIB PATHS ${GE_GPU_MINGW_ROOT}/lib NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
    else()
        set(GE_GPU_FIND_INC)
        set(GE_GPU_FIND_LIB)
    endif()
    find_path(GE_SHADERC_INCLUDE shaderc/shaderc.h ${GE_GPU_FIND_INC})
    find_library(GE_SHADERC_LIB NAMES libshaderc_combined.a shaderc_combined ${GE_GPU_FIND_LIB})
    find_path(GE_SPVC_INCLUDE spirv_cross/spirv_cross_c.h ${GE_GPU_FIND_INC})
    find_library(GE_SPVC_LIB NAMES libspirv-cross-c.a spirv-cross-c ${GE_GPU_FIND_LIB})
    # FORK-148, UPS-005: off unless asked for. Upstream turns it on wherever both
    # libraries are found, so what a machine has installed would change a build.
    option(GE_GPU "Build the SDL_GPU renderer (needs shaderc and spirv-cross)" OFF)
    if(GE_GPU)
        if(NOT (GE_SHADERC_INCLUDE AND GE_SHADERC_LIB AND GE_SPVC_INCLUDE AND GE_SPVC_LIB))
            message(FATAL_ERROR "GE_GPU=ON needs shaderc (libshaderc-dev) and spirv-cross (libspirv-cross-c-shared-dev; "
                                "for MinGW, scripts/port/build_gpu_mingw.sh); "
                                "found shaderc '${GE_SHADERC_LIB}', spirv-cross '${GE_SPVC_LIB}'")
        endif()
        list(APPEND FAST3D_SRC port/fast3d/gfx_sdlgpu.cpp port/fast3d/gfx_gpu_shaders.cpp)
        add_compile_definitions(GE_GPU=1 GE_GPU_MSL=1)
        message(STATUS "GE_GPU: SDL_GPU renderer on (shaderc ${GE_SHADERC_LIB}, spirv-cross ${GE_SPVC_LIB})")
    else()
        message(STATUS "GE_GPU: SDL_GPU renderer off (renderer=gpu falls back to GL); shaderc / spirv-cross "
                       "are not looked at; -DGE_GPU=ON builds it")
    endif()
else()
    set(FAST3D_SRC)
    list(REMOVE_ITEM PORT_SRC ${RA_SRC})   # FORK-136: RetroAchievements needs a video build
    # video.c/input_pc.c/raphnet.c are GE_VIDEO-only; exclude them from the port glob,
    # with input_pc.c's XWayland pointer reset and its DualSense trigger effects.
    list(REMOVE_ITEM PORT_SRC
        ${CMAKE_SOURCE_DIR}/port/src/video.c
        ${CMAKE_SOURCE_DIR}/port/src/input_pc.c
        ${CMAKE_SOURCE_DIR}/port/src/port_trigger_sdl.c
        ${CMAKE_SOURCE_DIR}/port/src/port_xwayland_pointer.c
        ${CMAKE_SOURCE_DIR}/port/src/raphnet.c
        ${UPDATER_SRC}
        # FORK-131: no window to set a ROM up in
        ${CMAKE_SOURCE_DIR}/port/src/port_rom_setup_logic.c
        ${CMAKE_SOURCE_DIR}/port/src/port_rom_setup_copy.c)
    list(FILTER PORT_SRC EXCLUDE REGEX "/port/src/input_[a-z]+\\.c$")   # the files split out of input_pc.c
endif()


add_executable(ge ${GAME_SRC} ${ENGINE_SRC} ${GU_SRC} ${PORT_SRC}
               ${ASSET_LOOSE_SRC} ${ASSET_OBJS} ${FAST3D_SRC})
include(scripts/port/sentry.cmake)
# Native player filenames use the fork identity. Keep the `ge` target, logs,
# profile identities and deployed Wasm runtime filenames stable.
if(EMSCRIPTEN)
    set_target_properties(ge PROPERTIES OUTPUT_NAME ProjectMidas)
else()
    set_target_properties(ge PROPERTIES OUTPUT_NAME IronSights)
endif()
# The tvOS app (TV-002, scripts/port/apple_tv_tv_002.md): the scene delegate
# UIKit's scene life cycle needs (port_tvos.m, Objective-C) and the app's
# Info.plist, embedded in the executable so a bare executable runs under
# simctl spawn. The bundle identifier is the macOS app's by default (the
# plan's decision 3); another builder passes their own.
# TV-003 (scripts/port/apple_tv_tv_003.md): the one name a shared C or C++
# file tests for tvOS, defined for every tvOS tree and for no other build.
if(CMAKE_SYSTEM_NAME STREQUAL "tvOS")
    add_compile_definitions(GE_TVOS=1)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "tvOS" AND GE_VIDEO)
    enable_language(OBJC)
    set(GE_TVOS_BUNDLE_ID "io.github.prizz.iron-sights" CACHE STRING "The tvOS app's bundle identifier")
    if(GE_TVOS_SDK STREQUAL "appletvos")
        set(GE_TVOS_PLATFORM AppleTVOS)
    else()
        set(GE_TVOS_PLATFORM AppleTVSimulator)
    endif()
    set(GE_TVOS_INFO_PLIST ${CMAKE_BINARY_DIR}/tvos/Info.plist)
    configure_file(${CMAKE_SOURCE_DIR}/port/tvos/Info.plist.in ${GE_TVOS_INFO_PLIST} @ONLY)
    # TV-003 Task 3: the store keeps the saves in the app's defaults.
    # FORK-019: the weapon icon progress screen (port_tvos_progress.m).
    # FORK-127: the DualSense's adaptive triggers, which SDL cannot set here.
    # TV-006: HDR Output's surfaces, layer and television mode (port_tvos_hdr.m).
    target_sources(ge PRIVATE ${CMAKE_SOURCE_DIR}/port/src/port_tvos.m
        ${CMAKE_SOURCE_DIR}/port/src/port_tvos_store.m ${CMAKE_SOURCE_DIR}/port/src/port_tvos_http.m
        ${CMAKE_SOURCE_DIR}/port/src/port_tvos_progress.m ${CMAKE_SOURCE_DIR}/port/src/port_trigger_feel_apple.m
        ${CMAKE_SOURCE_DIR}/port/src/port_tvos_hdr.m)
    set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/port_tvos.m ${CMAKE_SOURCE_DIR}/port/src/port_tvos_store.m
        ${CMAKE_SOURCE_DIR}/port/src/port_tvos_http.m ${CMAKE_SOURCE_DIR}/port/src/port_tvos_progress.m
        ${CMAKE_SOURCE_DIR}/port/src/port_trigger_feel_apple.m ${CMAKE_SOURCE_DIR}/port/src/port_tvos_hdr.m
        APPEND PROPERTY COMPILE_OPTIONS -fobjc-arc -Wall -Wextra -Werror)
    target_link_options(ge PRIVATE "LINKER:-sectcreate,__TEXT,__info_plist,${GE_TVOS_INFO_PLIST}")
    set_property(TARGET ge APPEND PROPERTY LINK_DEPENDS ${GE_TVOS_INFO_PLIST})
    # FORK-123: OpenGL ES 3.0 has no border clamp, so tvOS samples a grown
    # glyph's transparent border in the shader, as the browser does.
    midas_shader_border(ge)
    target_sources(ge PRIVATE ${CMAKE_SOURCE_DIR}/port/web/sampler.cpp)
endif()
if(EMSCRIPTEN)
    midas_web_target(ge)
else()
# The suspend-point serializer records only registered game-owned sections;
# the linker map supplies their exact bounds for this particular executable.
if(APPLE)
    # Apple's linker spells the map option differently. A 64-bit build has no
    # compiled-in assets, so several hundred weak references (the file symbols
    # of assets/obseg/obseg.h, and video-only functions a headless build tests
    # for) are undefined: ELF makes such a reference null at link time, and
    # Mach-O does only with dynamic lookup. That also lets a strong undefined
    # symbol through, so macos_link_check.py refuses one after every link.
    target_link_options(ge PRIVATE "-Wl,-map,${CMAKE_BINARY_DIR}/ProjectMidas.map"
        "-Wl,-undefined,dynamic_lookup")
    find_program(MAC_PYTHON NAMES python3 REQUIRED)
    set_property(TARGET ge APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/scripts/port/macos_link_check.py)
    add_custom_command(TARGET ge POST_BUILD
        COMMAND ${MAC_PYTHON} ${CMAKE_SOURCE_DIR}/scripts/port/macos_link_check.py $<TARGET_FILE:ge>
        VERBATIM)
else()
    target_link_options(ge PRIVATE "-Wl,-Map=${CMAKE_BINARY_DIR}/ProjectMidas.map")
endif()
# 64-bit builds have no serializer (port_state_unavailable.c), so no registry.
if(NOT GE_POINTER_BITS EQUAL 64)
    find_program(STATE_PYTHON NAMES python3 REQUIRED)
    set_property(TARGET ge APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/scripts/port/embed_state_layout.py)
    add_custom_command(TARGET ge POST_BUILD
        COMMAND ${STATE_PYTHON} ${CMAKE_SOURCE_DIR}/scripts/port/embed_state_layout.py
            --exe $<TARGET_FILE:ge> --map ${CMAKE_BINARY_DIR}/ProjectMidas.map
            --root ${CMAKE_SOURCE_DIR} --nm ${CMAKE_NM}
        VERBATIM)
endif()
endif()
# The exe's own icon (Explorer, a pinned taskbar entry): port/win/ProjectMidas.ico,
# generated with the window icon by scripts/port/make_brand_art.py.
if(WIN32)
    enable_language(RC)
    target_sources(ge PRIVATE ${CMAKE_SOURCE_DIR}/port/win/ProjectMidas.rc)
    # No console window: the GUI subsystem, keeping main() as the entry (unlike
    # -mwindows, which wants WinMain). The log goes to ge_direct.log instead
    # (main.c portDirectLaunchLog); redirected runs keep their output.
    target_link_options(ge PRIVATE -Wl,--subsystem,windows)
    # FORK-132: every exit() goes through main.c's __wrap_exit, which joins the
    # render thread before the C runtime's exit starts. Joined from inside
    # exit(), as the atexit list did, the game could hang or crash on its way
    # out (video.c, portRenderThreadStopBeforeExit). The definition and the
    # flag go together: __wrap_exit calls __real_exit, a name only this flag
    # gives a meaning. The console has no render thread to join.
    if(NOT GE_XBOX)
        # video_thread.c: upstream 1.1.0 moved the render thread, and with it the join the wrapper
        # calls, out of video.c (FORK-148)
        set_property(SOURCE ${CMAKE_SOURCE_DIR}/port/src/main.c ${CMAKE_SOURCE_DIR}/port/src/video.c
            ${CMAKE_SOURCE_DIR}/port/src/video_thread.c
            APPEND PROPERTY COMPILE_DEFINITIONS PORT_WRAP_EXIT=1)
        target_link_options(ge PRIVATE -Wl,--wrap=exit)
    endif()
    # Include directories on the command line, not in @response files, which
    # CMake's Windows-GNU platform module turns on each time a language is
    # enabled (so this follows the last enable_language): lp64_diagnostics.py
    # gate refuses a compile command whose flags it cannot see (WIN64-001),
    # and the builds run on Linux hosts, whose command lines are long enough.
    set(CMAKE_C_USE_RESPONSE_FILE_FOR_INCLUDES OFF)
    set(CMAKE_CXX_USE_RESPONSE_FILE_FOR_INCLUDES OFF)
endif()

# Project Midas build stamp: <git commit count>-<YYYYMMDD>, regenerated on
# every build (scripts/port/buildinfo.cmake has the why). sysstubs.c owns the
# string; the legal screen and the `ge: sys: build` log line both read it.
# build-info.json's "architecture" uses portBuildArchitecture()'s names
# (port/include/port_build_arch.h); a 32-bit native build is always x86 (-m32).
if(EMSCRIPTEN)
    set(GE_BUILD_ARCHITECTURE wasm32)
elseif(GE_POINTER_BITS EQUAL 32)
    set(GE_BUILD_ARCHITECTURE i686)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    set(GE_BUILD_ARCHITECTURE x86_64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
    set(GE_BUILD_ARCHITECTURE aarch64)
else()
    set(GE_BUILD_ARCHITECTURE unknown)
endif()
add_custom_target(ge_buildinfo
    COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR}
            -DOUT=${CMAKE_BINARY_DIR}/generated/port_buildinfo.h
            -DARCH=${GE_BUILD_ARCHITECTURE}
            -P ${CMAKE_SOURCE_DIR}/scripts/port/buildinfo.cmake
    BYPRODUCTS ${CMAKE_BINARY_DIR}/generated/port_buildinfo.h
               ${CMAKE_BINARY_DIR}/generated/port_whats_new_data.h
    COMMENT "build stamp"
    VERBATIM)
add_dependencies(ge ge_buildinfo)
# GE_BUILD_NAME="CLOSED NETPLAY": a named build - the window title and the
# legal screen's build line read "<name> Build <YYYYMMDD>" (the day it was
# built) in place of "<branch> Build <count>-<YYYYMMDD>". Empty = as ever.
set(GE_BUILD_NAME "" CACHE STRING "A named build: shown with the build date in place of the branch and build number; empty = the branch")
if(GE_BUILD_NAME)
    set_source_files_properties(${CMAKE_SOURCE_DIR}/port/src/sysstubs.c PROPERTIES COMPILE_DEFINITIONS "GE_BUILD_NAME=\"${GE_BUILD_NAME}\"")
    message(STATUS "NAMED BUILD: ${GE_BUILD_NAME}")
endif()
target_include_directories(ge PRIVATE ${CMAKE_BINARY_DIR}/generated)

# SOFT RESET range table (docs/port/soft-reset.md): the game's .data/.bss/
# COMMON ranges, from THIS link's map, written next to the exe as ge.snap.
# Ships with ge.exe; without it (or stale) soft reset says unavailable.
if(WIN32)
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_FOUND)
        add_custom_command(TARGET ge POST_BUILD
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/gen_softreset_ranges.py
                    ${CMAKE_BINARY_DIR}/ProjectMidas.map $<TARGET_FILE:ge> ${CMAKE_SOURCE_DIR}
                    $<TARGET_FILE_DIR:ge>/ge.snap
            COMMENT "soft reset range table (ge.snap)"
            VERBATIM)
    endif()
endif()


# libm: sinf/cosf/sqrtf (math_sincos.s and gu asm on N64; libm on PC).
target_link_libraries(ge m)
# MAC-003: CoreFoundation, in both macOS trees, for the main bundle's info
# dictionary a hidden run marks LSUIElement (port_macos_data.c,
# portMacStayOutOfDock).
if(APPLE)
    target_link_libraries(ge "-framework CoreFoundation")
endif()

if(GE_VIDEO AND NOT EMSCRIPTEN)
    if(WIN32)
        # the SDL3 MinGW development package: third_party/ by default, or
        # SDL3_MINGW_ROOT (the Docker image unpacks it in the home folder).
        # The package has one subfolder per target; pick it by pointer width.
        if(GE_32BIT)
            set(SDL3_MINGW_TRIPLE i686-w64-mingw32)
        else()
            set(SDL3_MINGW_TRIPLE x86_64-w64-mingw32)
        endif()
        set(SDL3_MINGW_ROOT "" CACHE PATH "SDL3 MinGW package's target folder (default: third_party/SDL3-3.4.18/<x86_64|i686>-w64-mingw32)")
        if(SDL3_MINGW_ROOT)
            set(SDL3_ROOT ${SDL3_MINGW_ROOT})
        else()
            set(SDL3_ROOT ${CMAKE_SOURCE_DIR}/third_party/SDL3-3.4.18/${SDL3_MINGW_TRIPLE})
        endif()
        # the code includes <SDL3/SDL.h>, so only the package's include/ root
        target_include_directories(ge PRIVATE ${SDL3_ROOT}/include)
        # the system libs are what the DLL import library still needs
        target_link_libraries(ge ${SDL3_ROOT}/lib/libSDL3.dll.a opengl32 gdi32 imm32 winmm setupapi hid version ole32 oleaut32
            winhttp)  # winhttp: the Enhanced fonts' download (FORK-052)
        # the game needs SDL3.dll beside the exe
        add_custom_command(TARGET ge POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SDL3_ROOT}/bin/SDL3.dll $<TARGET_FILE_DIR:ge>)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "tvOS")
        # TV-002, SDL3 since UPS-004: SDL3 static, with the frameworks its
        # sdl3.pc names and libobjc. CoreHaptics is weak there; GameController
        # stays weak as it was with SDL2, whose sdl2.pc had it so.
        # SDL3/SDL_main.h supplies the entry point, so there is no second
        # library. OpenGL ES comes from the OpenGLES framework through SDL,
        # whose sdl3.pc does not name it: SDL's CMake build leaves that code
        # out on tvOS and tvos_build.py compiles it in. sdl3.pc's CoreMedia
        # is on TV-006's line below.
        target_include_directories(ge PRIVATE ${SDL3_TVOS_ROOT}/include)
        target_link_libraries(ge ${SDL3_TVOS_ROOT}/lib/libSDL3.a
            "-framework CoreVideo" "-framework CoreAudio" "-framework AudioToolbox"
            "-framework AVFoundation" "-framework CoreBluetooth" "-framework CoreGraphics"
            "-framework Foundation" "-weak_framework GameController" "-framework Metal"
            "-framework OpenGLES" "-framework QuartzCore" "-framework UIKit"
            "-weak_framework CoreHaptics" objc
            # TV-006: HDR Output's surfaces and the television's mode
            "-framework IOSurface" "-framework AVKit" "-framework CoreMedia")
    elseif(APPLE)
        # MAC-002: SDL3 (UPS-004) and two system libraries. macOS has no libGL (glad
        # resolves every GL function through SDL) and dlopen and threads are
        # in libSystem. CoreGraphics holds the window server's pointer hide
        # count and libobjc sends AppKit the question of what lies under
        # the pointer (port_macos.h): SDL's own way of hiding the arrow does
        # not hold on macOS 27.
        target_include_directories(ge PRIVATE ${SDL3_MACOS_ROOT}/include)
        target_link_libraries(ge ${SDL3_MACOS_ROOT}/lib/libSDL3.dylib "-framework CoreGraphics" objc)
        if(GE_MAC_UPDATER_BUILT)
            target_link_libraries(ge "-framework Security")  # port_macos_update.c
        endif()
    else()
        # SDL3: set SDL3_LINUX_ROOT to a self-built prefix (include/SDL3,
        # lib/libSDL3.so; CI's cached, user-writable install, avoiding a
        # system-wide /usr install; Ubuntu 24.04 has no libsdl3-dev). Without
        # it, the distro's libsdl3-dev (Debian 13, Ubuntu 25.04+) is linked by
        # name. That also covers GE_32BIT with a multiarch libsdl3-dev:i386:
        # gcc -m32 searches the i386 libdir itself, where find_package(SDL3)
        # would not (-m32 is a compile option, so CMake still thinks the
        # toolchain is 64-bit and SDL3ConfigVersion rejects every 32-bit SDL3).
        set(SDL3_LINUX_ROOT "" CACHE PATH "self-built SDL3 install prefix matching the pointer width (include/SDL3, lib/libSDL3.so)")
        if(SDL3_LINUX_ROOT)
            target_include_directories(ge PRIVATE ${SDL3_LINUX_ROOT}/include)
            target_link_libraries(ge ${SDL3_LINUX_ROOT}/lib/libSDL3.so GL dl pthread)
            # the game needs libSDL3.so.0 beside the exe (as SDL3.dll above): the
            # prefix exists only on the machine that built it (a Docker build's
            # $HOME). $ORIGIN first, appended so a CMAKE_BUILD_RPATH survives.
            set_property(TARGET ge APPEND PROPERTY BUILD_RPATH "\$ORIGIN" ${SDL3_LINUX_ROOT}/lib)
            add_custom_command(TARGET ge POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SDL3_LINUX_ROOT}/lib/libSDL3.so.0 $<TARGET_FILE_DIR:ge>)
        else()
            target_link_libraries(ge SDL3 GL dl pthread)
        endif()
    endif()
    if(GE_GPU)
        # Debian/Ubuntu's libshaderc_combined.a leaves glslang and SPIRV-Tools
        # out: add their static libraries when they sit beside it
        get_filename_component(GE_SHADERC_DIR ${GE_SHADERC_LIB} DIRECTORY)
        get_filename_component(GE_SPVC_DIR ${GE_SPVC_LIB} DIRECTORY)
        set(GE_GPU_LIBS ${GE_SHADERC_LIB})
        foreach(l glslang MachineIndependent GenericCodeGen OSDependent SPIRV SPIRV-Tools-opt SPIRV-Tools)
            if(EXISTS ${GE_SHADERC_DIR}/lib${l}.a)
                list(APPEND GE_GPU_LIBS ${GE_SHADERC_DIR}/lib${l}.a)
            endif()
        endforeach()
        list(APPEND GE_GPU_LIBS ${GE_SPVC_LIB})
        foreach(l msl glsl hlsl cpp reflect util core)
            if(EXISTS ${GE_SPVC_DIR}/libspirv-cross-${l}.a)
                list(APPEND GE_GPU_LIBS ${GE_SPVC_DIR}/libspirv-cross-${l}.a)
            endif()
        endforeach()
        target_include_directories(ge PRIVATE ${GE_SHADERC_INCLUDE} ${GE_SPVC_INCLUDE})
        target_link_libraries(ge ${GE_GPU_LIBS})
    endif()
    # the files a release ships beside the game, so a fresh build runs the
    # same: controller mappings and layouts (without them a new install has
    # no default binds), the ini help and the base shader list
    add_custom_command(TARGET ge POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/tools/gamecontrollerdb.txt
            ${CMAKE_SOURCE_DIR}/tools/gamecontrollerdefault.txt
            ${CMAKE_SOURCE_DIR}/tools/midas_ini_help.txt
            $<TARGET_FILE_DIR:ge>
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:ge>/Data
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/tools/shaders_base.txt $<TARGET_FILE_DIR:ge>/Data/shaders_base.txt)
endif()

if(GE_LP64_ORACLE)
    # The 32-bit build's -w, for every source but the converters (above). Last,
    # so it also reaches the sources added after add_executable (sentry.cmake's
    # crash adapter).
    get_target_property(GE_ORACLE_QUIET_SRC ge SOURCES)
    list(FILTER GE_ORACLE_QUIET_SRC EXCLUDE REGEX "/romconv_[^/]*\\.c$")
    set_property(SOURCE ${GE_ORACLE_QUIET_SRC} APPEND PROPERTY COMPILE_OPTIONS -w)
endif()
# ProjectMidas.syms: the function map crash reports name stack frames from
# (port/src/crash_report.c, docs/port/crash-reports.md); ships beside the exe
add_custom_command(TARGET ge POST_BUILD
    COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DIN=$<TARGET_FILE:ge>
        -DOUT=$<TARGET_FILE_DIR:ge>/ProjectMidas.syms -P ${CMAKE_SOURCE_DIR}/scripts/port/gen_syms.cmake)
