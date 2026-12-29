# Browser platform configuration; native compiler/linker options stay separate.
set(GE_WEB_LINK_OPT "2" CACHE STRING "Wasm link optimization: 0 for fast runtime debugging, 2 for release")
if(NOT GE_WEB_LINK_OPT MATCHES "^[0-3]$")
    message(FATAL_ERROR "GE_WEB_LINK_OPT must be 0, 1, 2 or 3")
endif()
# PERF(FORK-130): the game pauses for the page (Asyncify) in a handful of
# places, all reached from main by direct calls. By default the linker assumes
# a pause can sit under any call through a function pointer and instruments
# half the runtime for it (1,842 of 3,727 functions), the display-list
# interpreter included. The build now says pointer calls never pause, which
# leaves the functions that reach a pause by direct calls (167) and takes
# 29 to 35% off the renderer's processor time. scripts/port/web_asyncify.py
# checks the linked runtime, in every web_build.py video, for a function that
# is called through a pointer and can reach a pause. ON here instruments as
# before (web_build.py --asyncify-indirect).
option(GE_WEB_ASYNCIFY_INDIRECT "Instrument every function for the browser's pauses, as before FORK-130" OFF)
# PERF(FORK-130): Emscripten's assertions are off in the shipped runtime
# (owner decision, 2026-12-19). On, every import, and so every WebGL call,
# went through a JavaScript wrapper that checked the pause state: 4 to 5
# points of the renderer's processor time and a fifth of a stage's load. The
# check that traps a pause through an uninstrumented function is kept
# (asyncify-asserts). The price is what an abort says: ON here, or
# web_build.py --assertions, is the build to reproduce one with, and names
# a failed check, a bad function pointer and a pause through an import.
option(GE_WEB_ASSERTIONS "Link the browser runtime with Emscripten's assertions, as before FORK-130" OFF)
set(SDL3_WEB_ROOT "" CACHE PATH "Prefix holding include/SDL3 and lib/libSDL3.a built for the browser (web_build.py)")
add_compile_definitions(GE_WEB=1 strtol=ge_strtol)
set_source_files_properties(src/str.c PROPERTIES
    COMPILE_DEFINITIONS "toupper=ge_n64_toupper;isdigit=ge_n64_isdigit;isalpha=ge_n64_isalpha;isspace=ge_n64_isspace")
# Inherited decompiled interfaces predate C99. Preserve their native build
# policy while declaration conflicts are fixed; do not demote linker failures.
add_compile_options(-Wno-error=implicit-function-declaration
    -Wno-error=int-conversion -Wno-error=incompatible-pointer-types
    -ffp-contract=off
    $<$<COMPILE_LANGUAGE:CXX>:-idirafter${CMAKE_SOURCE_DIR}/include>
    $<$<COMPILE_LANGUAGE:C>:-include${CMAKE_SOURCE_DIR}/port/web/compat.h>)

function(midas_web_sources source_variable)
    if(GE_ROMDATA_FALLBACK)
        message(FATAL_ERROR "The web target must load assets from a user-supplied ROM")
    endif()
    set(sources ${${source_variable}})
    list(REMOVE_ITEM sources ${CMAKE_SOURCE_DIR}/port/src/port_state.c)
    list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/state.c)
    list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/runtime.c)
    list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/logo.c)
    # The headless core takes its option and input adapters from
    # port/src/headless_stubs.c, as the native headless builds do; a second
    # copy here once broke its link with duplicate symbols (FORK-024).
    if(NOT GE_HEADLESS)
        list(REMOVE_ITEM sources ${CMAKE_SOURCE_DIR}/port/src/raphnet.c)
        list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/devices.c)
        list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/sampler.cpp)
        list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/lifecycle.c)
        list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/touch.c)
        list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/audio_output.c)
        list(APPEND sources ${CMAKE_SOURCE_DIR}/port/web/frame_pace.c)
    endif()
    set(${source_variable} ${sources} PARENT_SCOPE)
    # These TUs synthesize segments; Wasm's assembler has no native -Wa,-I path.
    set_source_files_properties(port/src/segments.c port/src/ramrom_data.c
        port/src/port_weapon_images.c PROPERTIES COMPILE_OPTIONS "")
    # UPS-004 (FORK-148): upstream's serve list declares every table as bytes
    # (port/generated/cdata_tables.h), and the browser's prototypes header brings
    # in bondtypes.h, which declares three of them as records. The file calls
    # nothing that header declares, so it is compiled without it.
    set_source_files_properties(port/src/romdata_tables.c PROPERTIES
        COMPILE_DEFINITIONS GE_WEB_PROTOTYPE_SCAN)
endfunction()

function(midas_web_assets source_variable)
    find_program(WEB_ASSET_PYTHON NAMES python3 REQUIRED)
    set(generator ${CMAKE_SOURCE_DIR}/scripts/port/web_logo.py)
    set(original ${CMAKE_SOURCE_DIR}/assets/rarewarelogo.c)
    set(generated ${CMAKE_BINARY_DIR}/generated/web_logo.c)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${generator} ${original})
    execute_process(COMMAND ${WEB_ASSET_PYTHON} ${generator} --output ${generated}
        RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "ROM-free web logo generation failed")
    endif()
    set(sources ${${source_variable}})
    list(REMOVE_ITEM sources assets/rarewarelogo.c)
    list(APPEND sources ${generated})
    set(${source_variable} ${sources} PARENT_SCOPE)
    include_directories(${CMAKE_SOURCE_DIR}/port/web)
endfunction()

function(midas_web_target target)
    set(runtime_methods "FS,callMain,ENV")
    if(GE_VIDEO)
        string(APPEND runtime_methods ",IDBFS")
    endif()
    set_target_properties(${target} PROPERTIES SUFFIX ".mjs")
    target_link_options(${target} PRIVATE
        -O${GE_WEB_LINK_OPT} -g2 -Wl,--error-limit=0 -Wl,--fatal-warnings
        -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createMidas
        -sENVIRONMENT=web,node -sFORCE_FILESYSTEM=1
        -sEXPORTED_RUNTIME_METHODS=${runtime_methods}
        -sINVOKE_RUN=0 -sEXIT_RUNTIME=1
        -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=1048576
        -sGLOBAL_BASE=268435456 -sSTACK_SIZE=16777216
        -sINITIAL_MEMORY=536870912 -sMAXIMUM_MEMORY=1073741824
        -sALLOW_MEMORY_GROWTH=1 -Wl,-Map=${CMAKE_BINARY_DIR}/ProjectMidas.map)
    if(NOT GE_WEB_ASYNCIFY_INDIRECT)
        target_link_options(${target} PRIVATE -sASYNCIFY_IGNORE_INDIRECT=1)
        # FORK-130, UPS-004 (FORK-148): functions the link is told never
        # pause, each with its reason in scripts/port/web_asyncify_removed.txt.
        # SDL3 can wait (SDL_Delay) in far more of its functions than SDL2 could,
        # which instrumented 505 functions where SDL2's build had 163; with SDL's
        # delay named here it is 145. The pause check (web_asyncify.py) reads the
        # same file, and the kept asyncify-asserts trap a pause in one of them.
        # -DGE_WEB_ASYNCIFY_INDIRECT=ON instruments every function, these too.
        set(removed_list ${CMAKE_SOURCE_DIR}/scripts/port/web_asyncify_removed.txt)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${removed_list})
        file(STRINGS ${removed_list} removed_lines REGEX "^[A-Za-z_]")
        set(removed_names "")
        foreach(line IN LISTS removed_lines)
            string(REGEX REPLACE " \\|.*$" "" name "${line}")
            list(APPEND removed_names ${name})
        endforeach()
        if(removed_names)
            list(JOIN removed_names "," removed_joined)
            target_link_options(${target} PRIVATE -sASYNCIFY_REMOVE=${removed_joined})
        endif()
    endif()
    if(GE_WEB_ASSERTIONS)
        target_link_options(${target} PRIVATE -sASSERTIONS=1)
    else()
        target_link_options(${target} PRIVATE -sASSERTIONS=0
            -sBINARYEN_EXTRA_PASSES=--pass-arg=asyncify-asserts)
    endif()
    if(GE_VIDEO)
        midas_shader_border(${target})
        # SDL3 since UPS-004 (FORK-148): upstream's pinned release, built for the browser
        # from its source archive by scripts/port/web_build.py, which passes its prefix.
        # The toolchain's own port (--use-port=sdl3) is an older release.
        if(NOT EXISTS "${SDL3_WEB_ROOT}/lib/libSDL3.a")
            message(FATAL_ERROR "SDL3_WEB_ROOT (${SDL3_WEB_ROOT}) has no lib/libSDL3.a: build with python3 scripts/port/web_build.py video")
        endif()
        target_include_directories(${target} PRIVATE ${SDL3_WEB_ROOT}/include)
        target_link_libraries(${target} ${SDL3_WEB_ROOT}/lib/libSDL3.a)
        target_link_options(${target} PRIVATE -lidbfs.js
            -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
            --pre-js=${CMAKE_SOURCE_DIR}/port/web/audio_output.js)
        set_target_properties(${target} PROPERTIES LINK_DEPENDS
            ${CMAKE_SOURCE_DIR}/port/web/audio_output.js)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_SOURCE_DIR}/tools/gamecontrollerdb.txt
                ${CMAKE_SOURCE_DIR}/tools/gamecontrollerdefault.txt
                $<TARGET_FILE_DIR:${target}>
            COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${target}>/Data
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_SOURCE_DIR}/tools/shaders_base.txt $<TARGET_FILE_DIR:${target}>/Data/shaders_base.txt
            VERBATIM)
    endif()
endfunction()
