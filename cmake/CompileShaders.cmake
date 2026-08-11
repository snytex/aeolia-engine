# CompileShaders.cmake
#
# add_shaders(<target> <shader1> <shader2> ...)
#
# Compiles each GLSL shader to SPIR-V with glslc and bundles the results into
# a custom target. Compiled .spv files land next to the binary in
# <build>/shaders/ so the app can load them at runtime with a relative path.

find_program(GLSLC_EXECUTABLE glslc HINTS "$ENV{VULKAN_SDK}/bin")

function(add_shaders TARGET_NAME)
  if(NOT GLSLC_EXECUTABLE)
    message(FATAL_ERROR "glslc not found; cannot compile shaders")
  endif()

  set(SPV_OUTPUTS "")
  set(SHADER_OUT_DIR "${CMAKE_BINARY_DIR}/shaders")
  file(MAKE_DIRECTORY "${SHADER_OUT_DIR}")

  foreach(SHADER ${ARGN})
    get_filename_component(SHADER_NAME "${SHADER}" NAME)
    set(SPV "${SHADER_OUT_DIR}/${SHADER_NAME}.spv")

    add_custom_command(
      OUTPUT "${SPV}"
      COMMAND ${GLSLC_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER}" -o "${SPV}"
      DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER}"
      COMMENT "Compiling shader ${SHADER}"
      VERBATIM)

    list(APPEND SPV_OUTPUTS "${SPV}")
  endforeach()

  add_custom_target(${TARGET_NAME} DEPENDS ${SPV_OUTPUTS})
endfunction()
