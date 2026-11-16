cmake_minimum_required(VERSION 3.20)
project(snUI VERSION 0.1.0 LANGUAGES CXX)

# Standalone build (not pulled in through add_subdirectory / FetchContent)?
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(SNUI_TOP_LEVEL ON)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
else()
    set(SNUI_TOP_LEVEL OFF)
endif()

option(SNUI_BUILD_GLFW "Build the GLFW input helper (snui::glfw)" ON)
option(SNUI_BUILD_EXAMPLE "Build the example application" ${SNUI_TOP_LEVEL})
option(SNUI_BUILD_TESTS "Build the tests" ${SNUI_TOP_LEVEL})

find_package(Vulkan REQUIRED)

function(snui_common target)
    target_compile_features(${target} PUBLIC cxx_std_17)
    if(SNUI_TOP_LEVEL AND NOT MSVC)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers)
    endif()
endfunction()

# Core: widgets, layout, animation, draw data. No graphics API involved.
add_library(snui_core STATIC
    src/context.cpp
    src/widgets.cpp
    src/draw_list.cpp
    src/font.cpp
)
add_library(snui::core ALIAS snui_core)
target_include_directories(snui_core PUBLIC include PRIVATE src)
target_include_directories(snui_core SYSTEM PRIVATE third_party)
snui_common(snui_core)

# Vulkan renderer.
add_library(snui_vulkan STATIC src/vulkan_renderer.cpp)
add_library(snui::vulkan ALIAS snui_vulkan)
target_include_directories(snui_vulkan PRIVATE shaders)
target_link_libraries(snui_vulkan PUBLIC snui_core Vulkan::Vulkan)
snui_common(snui_vulkan)

if(SNUI_BUILD_GLFW OR SNUI_BUILD_EXAMPLE)
    if(NOT TARGET glfw)
        find_package(glfw3 REQUIRED)
    endif()
    add_library(snui_glfw STATIC src/glfw.cpp)
    add_library(snui::glfw ALIAS snui_glfw)
    target_link_libraries(snui_glfw PUBLIC snui_core glfw)
    snui_common(snui_glfw)
endif()

if(SNUI_BUILD_EXAMPLE)
    add_executable(snui_example example/main.cpp)
    target_link_libraries(snui_example PRIVATE snui_vulkan snui_glfw)
    snui_common(snui_example)
endif()

if(SNUI_BUILD_TESTS)
    enable_testing()
    add_executable(snui_core_test tests/core_test.cpp)
    target_link_libraries(snui_core_test PRIVATE snui_core)
    snui_common(snui_core_test)
    add_test(NAME snui_core_test COMMAND snui_core_test)
endif()
