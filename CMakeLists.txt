cmake_minimum_required(VERSION 3.16)
project(alloy_engine LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- dependencies -----------------------------------------------------------
find_package(Vulkan REQUIRED)    # Vulkan::Vulkan
find_package(glfw3 3.3 REQUIRED) # glfw
find_package(glm REQUIRED)       # glm::glm

# --- main executable --------------------------------------------------------
file(GLOB_RECURSE ALLOY_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(alloy_engine ${ALLOY_SOURCES})

target_include_directories(alloy_engine PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(alloy_engine PRIVATE
  Vulkan::Vulkan
  glfw
  glm::glm)

target_compile_options(alloy_engine PRIVATE -Wall -Wextra)

# --- shaders ----------------------------------------------------------------
# Reusable add_shaders() helper (compiles GLSL -> SPIR-V with glslc).
# include(cmake/CompileShaders.cmake)
#
# add_shaders(alloy_shaders
#   shaders/triangle.vert
#   shaders/triangle.frag)
# add_dependencies(alloy_engine alloy_shaders)

# --- tests (doctest, fetched automatically) ---------------------------------
# Let older third-party CMakeLists configure under CMake 4+.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
include(FetchContent)
FetchContent_Declare(doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.11)
FetchContent_MakeAvailable(doctest)

enable_testing()
add_executable(tests tests/test_main.cpp)
target_link_libraries(tests PRIVATE doctest::doctest)
target_compile_features(tests PRIVATE cxx_std_23)
add_test(NAME tests COMMAND tests)
