/**
 * @file VulkanCheck.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#define VK_NO_PROTOTYPES
#include <volk.h>
#include <string>
#include <stdexcept>

#define VK_CHECK(call) \
    do { \
        VkResult _res = (call); \
        if (_res != VK_SUCCESS) { \
            throw std::runtime_error( \
                std::string("Vulkan call failed (") + std::to_string(int32_t(_res)) + "): " + #call \
            ); \
        } \
    } while (0)
