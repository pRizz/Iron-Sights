# Optional pinned headers: native games load the matching platform SDK at runtime.
set(MIDAS_SENTRY_INCLUDE_DIR "" CACHE PATH "Pinned sentry-native include directory")
set(MIDAS_SENTRY_DSN "" CACHE STRING "Public Sentry ingestion DSN (never an auth token)")
# macOS shares the Linux adapter (MAC-005, scripts/port/macos_mac_005.md, decision 2).
# tvOS has none (TV-003, scripts/port/apple_tv_tv_003.md, decision 6): without
# MIDAS_POSIX_CRASH both menus leave out Crash Reporting.
if(WIN32 OR (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT EMSCRIPTEN)
   OR (APPLE AND NOT EMSCRIPTEN AND NOT CMAKE_SYSTEM_NAME STREQUAL "tvOS"))
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/scripts/port/sentry_config.json"
        "${CMAKE_SOURCE_DIR}/scripts/port/sentry_tools.py")
    find_program(SENTRY_PYTHON NAMES python3 python REQUIRED)
    execute_process(COMMAND ${SENTRY_PYTHON}
        ${CMAKE_SOURCE_DIR}/scripts/port/sentry_tools.py header
        --output ${CMAKE_BINARY_DIR}/generated/port_sentry_config.h
        --dsn "${MIDAS_SENTRY_DSN}" RESULT_VARIABLE sentry_header_result)
    if(NOT sentry_header_result EQUAL 0)
        message(FATAL_ERROR "Could not generate public Sentry configuration")
    endif()
    if(WIN32)
        set(sentry_adapter port/crash/reporting_win.c port/crash/stall_win.c)
    elseif(APPLE)
        # No version script, build id, dl library or $ORIGIN run path: those are
        # GNU linker options, dlopen is in libSystem, a Mach-O file carries its
        # LC_UUID, and the adapter finds the SDK by its path.
        set(sentry_adapter port/crash/reporting_posix.c)
        target_compile_definitions(ge PRIVATE MIDAS_POSIX_CRASH=1)
    else()
        set(sentry_adapter port/crash/reporting_posix.c)
        target_compile_definitions(ge PRIVATE MIDAS_POSIX_CRASH=1)
        target_link_libraries(ge dl)
        # The executable defines N64 sprintf/math/string routines. Exporting
        # them interposes on Mesa/LLVM and libcurl's standard libc calls.
        target_link_options(ge PRIVATE "-Wl,--version-script=${CMAKE_SOURCE_DIR}/port/crash/linux_game_symbols.map")
        set_property(TARGET ge APPEND PROPERTY LINK_DEPENDS
            "${CMAKE_SOURCE_DIR}/port/crash/linux_game_symbols.map")
        set_property(TARGET ge PROPERTY BUILD_RPATH "$ORIGIN/lib")
        set_property(TARGET ge PROPERTY INSTALL_RPATH "$ORIGIN/lib")
    endif()
    target_sources(ge PRIVATE ${sentry_adapter})
    if(NOT APPLE)
        target_link_options(ge PRIVATE -Wl,--build-id)
    endif()
    if(MIDAS_SENTRY_INCLUDE_DIR)
        if(NOT EXISTS "${MIDAS_SENTRY_INCLUDE_DIR}/sentry.h")
            message(FATAL_ERROR "MIDAS_SENTRY_INCLUDE_DIR must contain the pinned sentry.h")
        endif()
        set_source_files_properties(${sentry_adapter} PROPERTIES
            INCLUDE_DIRECTORIES "${MIDAS_SENTRY_INCLUDE_DIR}"
            COMPILE_DEFINITIONS MIDAS_SENTRY_ENABLED=1)
    endif()
endif()
