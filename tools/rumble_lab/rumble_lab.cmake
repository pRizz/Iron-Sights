# Rumble Lab (FORK-129, -DGE_RUMBLE_LAB=ON): the lab's sources for a macOS
# video build. The core and the glue take the game's headers; the panel and
# Dear ImGui (Pose Lab's vendored copy) build without the game's include
# directories, which shadow system headers (src/sched.h for <sched.h>).
function(midas_rumble_lab sources)
    set(lab ${CMAKE_SOURCE_DIR}/tools/rumble_lab)
    set(imgui ${CMAKE_SOURCE_DIR}/tools/pose_lab/third_party/imgui)
    add_library(ge_rumble_lab OBJECT ${lab}/rumble_lab_ui.cpp
        ${imgui}/imgui.cpp ${imgui}/imgui_draw.cpp ${imgui}/imgui_tables.cpp ${imgui}/imgui_widgets.cpp
        ${imgui}/imgui_impl_sdl2.cpp ${imgui}/imgui_impl_opengl3.cpp)
    set_target_properties(ge_rumble_lab PROPERTIES INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/port/include;${imgui};${SDL2_MACOS_ROOT}/include/SDL2")
    set(${sources} ${${sources}} ${lab}/rumble_lab_core.c ${lab}/rumble_lab_glue.c
        $<TARGET_OBJECTS:ge_rumble_lab> PARENT_SCOPE)
endfunction()
