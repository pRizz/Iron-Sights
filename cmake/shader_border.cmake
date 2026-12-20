# The transparent texture border sampled in the fragment shader
# (port/web/sampler.glsl), for a GL without GL_CLAMP_TO_BORDER: the browser's
# WebGL 2 and tvOS's OpenGL ES 3.0 (GE_SHADER_BORDER in port/web/sampler.h,
# FORK-123). Writes generated/web_sampler_shader.h, which
# port/fast3d/gfx_opengl.cpp includes in those builds.
function(midas_shader_border target)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        ${CMAKE_SOURCE_DIR}/port/web/sampler.glsl)
    file(READ ${CMAKE_SOURCE_DIR}/port/web/sampler.glsl MIDAS_WEB_SAMPLER_GLSL)
    configure_file(${CMAKE_SOURCE_DIR}/port/web/sampler_shader.h.in
        ${CMAKE_BINARY_DIR}/generated/web_sampler_shader.h @ONLY)
    target_include_directories(${target} PRIVATE ${CMAKE_BINARY_DIR}/generated)
endfunction()
