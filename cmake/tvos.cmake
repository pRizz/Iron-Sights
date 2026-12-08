# Cross-compile toolchain: tvOS on Apple TV, arm64 (TV-001,
# scripts/port/apple_tv_tv_001.md). Builds only GE_POINTER_BITS=64 and, until
# TV-002, only the headless game. GE_TVOS_SDK picks the simulator (the default)
# or the Apple TV itself.
# Usage: cmake -S . -B build/tvos/headless -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake
#            [-DGE_TVOS_SDK=appletvos] -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON
set(CMAKE_SYSTEM_NAME tvOS)
# A cross build leaves the processor empty, and CMakeLists.txt's Apple check
# reads it.
set(CMAKE_SYSTEM_PROCESSOR arm64)
set(CMAKE_OSX_ARCHITECTURES arm64)

# The oldest tvOS the game runs on (the Apple TV plan's decision 7), set here
# alone. CMakeLists.txt's macOS target leaves a toolchain build alone.
set(GE_TVOS_DEPLOYMENT_TARGET 17.0)
set(CMAKE_OSX_DEPLOYMENT_TARGET ${GE_TVOS_DEPLOYMENT_TARGET})

set(GE_TVOS_SDK appletvsimulator CACHE STRING "tvOS SDK: appletvsimulator or appletvos")
if(NOT GE_TVOS_SDK STREQUAL "appletvsimulator" AND NOT GE_TVOS_SDK STREQUAL "appletvos")
    message(FATAL_ERROR "GE_TVOS_SDK is '${GE_TVOS_SDK}': use appletvsimulator or appletvos")
endif()
set(CMAKE_OSX_SYSROOT ${GE_TVOS_SDK})

# CMake makes a tvOS executable an app bundle by default. The headless game is
# a bare executable, as on macOS, so the harnesses copy and run one file; the
# app bundle arrives with the video build in TV-002.
set(CMAKE_MACOSX_BUNDLE OFF)
