cmake_minimum_required(VERSION 4.0)

project(aeolia LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(AEOLIA_SHADER_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")
set(AEOLIA_ASSET_OUTPUT_DIR "${CMAKE_BINARY_DIR}/assets")
set(AEOLIA_SCENE_VERSION 1)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# --- dependencies -----------------------------------------------------------
find_package(Vulkan REQUIRED)      # Vulkan::Vulkan

include(FetchContent)

# Volk - Vulkan function loader
FetchContent_Declare(volk
  GIT_REPOSITORY https://github.com/zeux/volk.git
  GIT_TAG        1.4.350)
FetchContent_MakeAvailable(volk)

# VMA - Vulkan Memory Allocator
FetchContent_Declare(VulkanMemoryAllocator
  GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
  GIT_TAG        v3.3.0)
FetchContent_MakeAvailable(VulkanMemoryAllocator)

# spdlog - logging
FetchContent_Declare(spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG        v1.15.3)
FetchContent_MakeAvailable(spdlog)

# glfw - window management
set(GLFW_BUILD_EXAMPLES OFF)
set(GLFW_BUILD_TESTS OFF)
set(GLFW_BUILD_DOCS OFF)

FetchContent_Declare(glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        3.5.1)
FetchContent_MakeAvailable(glfw)
target_compile_definitions(glfw INTERFACE GLFW_INCLUDE_NONE)

# glm - math library for
FetchContent_Declare(glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG        0af55ccecd98d4e5a8d1fad7de25ba429d60e863)
FetchContent_MakeAvailable(glm)

# imgui - immediate ui overlay
# imgui has no CMakeLists.txt upstream, so FetchContent only downloads it.
# The library target is defined manually below.
FetchContent_Declare(imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG        v1.92.9)
FetchContent_MakeAvailable(imgui)

# fastgltf - gltf file loader
FetchContent_Declare(fastgltf
  GIT_REPOSITORY https://github.com/spnda/fastgltf.git
  GIT_TAG        v1.0.2)
FetchContent_MakeAvailable(fastgltf)


add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/imgui_demo.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp)

target_include_directories(imgui PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends)

target_link_libraries(imgui PUBLIC
  glfw
  volk)

add_library(stb_image STATIC third_party/stb/stb_image_impl.cpp)
target_include_directories(stb_image PUBLIC third_party/stb)
target_compile_options(stb_image PRIVATE -w)

add_library(inplace_vector INTERFACE)
target_include_directories(inplace_vector SYSTEM INTERFACE third_party/beman)

# Discord Social SDK

option(AEOLIA_DISCORD "Enable Discord Rich Presence" OFF)
set(AEOLIA_DISCORD_APP_ID "" CACHE STRING "Discord application ID")

if(AEOLIA_DISCORD)
  if(NOT AEOLIA_DISCORD_APP_ID)
    message(FATAL_ERROR "Set AEOLIA_DISCORD_APP_ID")
  endif()
  set(DISCORD_SDK "${CMAKE_CURRENT_SOURCE_DIR}/third_party/discord_social_sdk")
  add_library(discord_sdk SHARED IMPORTED)
  set_target_properties(discord_sdk PROPERTIES
    IMPORTED_LOCATION "${DISCORD_SDK}/lib/release/libdiscord_partner_sdk.so"
    INTERFACE_INCLUDE_DIRECTORIES "${DISCORD_SDK}/include")
endif()

# Route the Vulkan backend's calls through volk's function pointers
target_compile_definitions(imgui PUBLIC 
  IMGUI_IMPL_VULKAN_USE_VOLK)

# Doctest
FetchContent_Declare(doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG        v2.4.11)
FetchContent_MakeAvailable(doctest)

# --- main executable --------------------------------------------------------
file(GLOB_RECURSE AEOLIA_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(aeolia ${AEOLIA_SOURCES})
# add_executable(aeolia "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
target_compile_definitions(aeolia PRIVATE
    AEOLIA_ASSET_DIR="${AEOLIA_ASSET_OUTPUT_DIR}"
    AEOLIA_SHADER_DIR="${AEOLIA_SHADER_OUTPUT_DIR}"
    AEOLIA_SCENE_VERSION=1
    GLM_FORCE_DEPTH_ZERO_TO_ONE VK_NO_PROTOTYPES)

# --- assets ----------------------------------------------------------------
file(MAKE_DIRECTORY "${AEOLIA_ASSET_OUTPUT_DIR}")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
  add_custom_target(aeolia_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "${AEOLIA_ASSET_OUTPUT_DIR}"
    COMMENT "Copying assets to ${AEOLIA_ASSET_OUTPUT_DIR}")
  add_dependencies(aeolia aeolia_assets)
else()
  message(WARNING "No assets/ folder found, building without assets")
endif()

target_include_directories(aeolia PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_include_directories(aeolia SYSTEM PRIVATE
  "${fastgltf_BINARY_DIR}/simdjson")

target_link_libraries(aeolia PRIVATE
  fastgltf
  inplace_vector
  stb_image
  volk
  imgui
  Vulkan::Headers
  glfw
  glm::glm
  GPUOpen::VulkanMemoryAllocator
  spdlog::spdlog)

if(AEOLIA_DISCORD)
  target_link_libraries(aeolia PRIVATE discord_sdk)
  target_compile_definitions(aeolia PRIVATE
    AEOLIA_DISCORD AEOLIA_DISCORD_APP_ID=${AEOLIA_DISCORD_APP_ID}ULL)
endif()

target_compile_options(aeolia PRIVATE -Wall -Wextra -Werror=return-type -fsanitize=address,undefined -fno-omit-frame-pointer)
target_link_options(aeolia PRIVATE -fsanitize=address,undefined)

# --- shaders ----------------------------------------------------------------
include(cmake/CompileShaders.cmake)

add_shaders(aeolia_shaders
  src/Shaders/TriangleTest.vert
  src/Shaders/TriangleTest.frag
  src/Shaders/Grid.vert
  src/Shaders/Grid.frag
  src/Shaders/Mesh.vert
  src/Shaders/Mesh.frag
  src/Shaders/Sky.vert
  src/Shaders/Sky.frag)
add_dependencies(aeolia aeolia_shaders)

# --- tests ------------------------------------------------------------------
# enable_testing()
# add_executable(tests tests/test_main.cpp tests/interpolation.test.cpp)
# target_link_libraries(tests PRIVATE doctest::doctest)
# target_compile_features(tests PRIVATE cxx_std_23)
# add_test(NAME tests COMMAND tests)
