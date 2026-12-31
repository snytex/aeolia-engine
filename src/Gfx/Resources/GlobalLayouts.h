/**
 * @file GlobalLayouts.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

namespace aeo::gfx {
    struct GlobalLayouts {
        VkDescriptorSetLayout frame; // set 0
        VkDescriptorSetLayout material; // set 1
        VkPipelineLayout      pipeline = VK_NULL_HANDLE; // shared

        void Create(VkDevice device);
        void Destroy(VkDevice device) noexcept;
    };
} // namespace aeo::gfx
