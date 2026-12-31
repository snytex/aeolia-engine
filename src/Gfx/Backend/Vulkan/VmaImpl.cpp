/**
 * @file VmaImpl.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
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
