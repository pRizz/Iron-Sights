# Pose Lab (FORK-113, -DGE_POSE_LAB=ON): the lab's sources for a video build.
# The core takes the game's headers for the ITEM_ ids; the panel, the export
# file and Dear ImGui build, like the font sources, without the game's include
# directories, which shadow system headers (src/sched.h for <sched.h>).
function(midas_pose_lab sources)
    set(lab ${CMAKE_SOURCE_DIR}/tools/pose_lab)
    set(imgui ${lab}/third_party/imgui)
    add_library(ge_pose_lab OBJECT ${lab}/pose_lab_ui.cpp ${lab}/pose_lab_file.cpp
        ${imgui}/imgui.cpp ${imgui}/imgui_draw.cpp ${imgui}/imgui_tables.cpp ${imgui}/imgui_widgets.cpp
        ${imgui}/imgui_impl_sdl3.cpp ${imgui}/imgui_impl_opengl3.cpp)
    set_target_properties(ge_pose_lab PROPERTIES INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/port/include;${imgui};${CMAKE_BINARY_DIR}/generated")
    # The export names the build it came from (port_buildinfo.h).
    target_compile_definitions(ge_pose_lab PRIVATE GE_POSE_LAB_BUILD_STAMP=1)
    add_dependencies(ge_pose_lab ge_buildinfo)
    if(WIN32)
        # SDL3 since UPS-002 (FORK-148): the panel and its backend include <SDL3/SDL.h>
        if(SDL3_MINGW_ROOT)
            target_include_directories(ge_pose_lab PRIVATE ${SDL3_MINGW_ROOT}/include)
        else()
            target_include_directories(ge_pose_lab PRIVATE
                ${CMAKE_SOURCE_DIR}/third_party/SDL3-3.4.18/${GE_MINGW_TRIPLE}/include)
        endif()
    elseif(APPLE)
        target_include_directories(ge_pose_lab PRIVATE ${SDL3_MACOS_ROOT}/include) # <SDL3/SDL.h>, UPS-004
    elseif(SDL2_LINUX_ROOT)
        target_include_directories(ge_pose_lab PRIVATE ${SDL2_LINUX_ROOT}/include/SDL2)
    else()
        target_include_directories(ge_pose_lab PRIVATE /usr/include/SDL2)
    endif()
    set(${sources} ${${sources}} ${lab}/pose_lab.c $<TARGET_OBJECTS:ge_pose_lab> PARENT_SCOPE)
endfunction()
