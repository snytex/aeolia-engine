/**
 * @file VmaImpl.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

/*  vk_mem_alloc.h is a header-only library and the compiler will slime you if
 *  you dont have a single implementation file defined */

// ignore all the errors because of -Wall and -Wextra
#pragma GCC diagnostic push

// dont load func pointers; volk.h already does that
#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0
#define VMA_IMPLEMENTATION

#include <volk.h>
#include <vk_mem_alloc.h>
