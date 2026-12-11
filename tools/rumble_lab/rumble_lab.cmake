# Rumble Lab (FORK-129, -DGE_RUMBLE_LAB=ON): the lab's sources for a macOS
# video build. The core and the glue take the game's headers; the panel and
# Dear ImGui (Pose Lab's vendored copy) build without the game's include
# directories, which shadow system headers (src/sched.h for <sched.h>).
function(midas_rumble_lab sources)
    set(lab ${CMAKE_SOURCE_DIR}/tools/rumble_lab)
    set(${sources} ${${sources}} ${lab}/rumble_lab_core.c ${lab}/rumble_lab_glue.c PARENT_SCOPE)
endfunction()
