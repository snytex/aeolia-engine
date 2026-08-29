cmake_minimum_required(VERSION 4.0)

project(vaeron LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# --- dependencies -----------------------------------------------------------
find_package(Vulkan REQUIRED)      # Vulkan::Vulkan
find_package(glfw3 3.3 REQUIRED)   # glfw
find_package(glm REQUIRED)         # glm::glm

include(FetchContent)

# Volk - Vulkan function loader
FetchContent_Declare(volk
  GIT_REPOSITORY https://github.com/zeux/volk.git
  GIT_TAG        1.4.350)
FetchContent_MakeAvailable(volk)

# VMA - Vulkan Memory Allocator
FetchContent_Declare(VulkanMemoryAllocator
  GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
  GIT_TAG        v3.2.1)
FetchContent_MakeAvailable(VulkanMemoryAllocator)

# spdlog - logging
FetchContent_Declare(spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG        v1.15.3)
FetchContent_MakeAvailable(spdlog)

# Doctest
FetchContent_Declare(doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG        v2.4.11)
FetchContent_MakeAvailable(doctest)

# --- main executable --------------------------------------------------------
file(GLOB_RECURSE VAERON_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(vaeron ${VAERON_SOURCES})

target_include_directories(vaeron PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(vaeron PRIVATE
  volk
  Vulkan::Vulkan
  glfw
  glm::glm
  GPUOpen::VulkanMemoryAllocator
  spdlog::spdlog)

target_compile_options(vaeron PRIVATE -Wall -Wextra)

# --- shaders ----------------------------------------------------------------
# include(cmake/CompileShaders.cmake)
#
# add_shaders(vaeron_shaders
#   shaders/triangle.vert
#   shaders/triangle.frag)
# add_dependencies(vaeron vaeron_shaders)

# --- tests ------------------------------------------------------------------
enable_testing()
add_executable(tests tests/test_main.cpp)
target_link_libraries(tests PRIVATE doctest::doctest)
target_compile_features(tests PRIVATE cxx_std_23)
add_test(NAME tests COMMAND tests)
