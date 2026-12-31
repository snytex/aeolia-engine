/**
 * @file VulkanCheck.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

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
