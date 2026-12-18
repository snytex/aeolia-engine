/*
 * @file GlobalLayouts.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <volk.h>

namespace aeo::gfx {
    struct GlobalLayouts {
        VkDescriptorSetLayout frame    = VK_NULL_HANDLE; // set 0
        VkDescriptorSetLayout material = VK_NULL_HANDLE; // set 1
        VkPipelineLayout      pipeline = VK_NULL_HANDLE; // shared

        void Create(VkDevice device);
        void Destroy(VkDevice device) noexcept;
    };
} // namespace aeo::gfx
