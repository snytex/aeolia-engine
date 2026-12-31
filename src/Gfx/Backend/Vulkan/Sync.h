/**
 * @file Sync.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

namespace aeo::gfx {
    void BarrierTransition(
        VkPipelineStageFlags2 srcStage,
        VkPipelineStageFlags2 dstStage,
        VkAccessFlags2        srcAccess,
        VkAccessFlags2        dstAccess,
        VkImageLayout         from,
        VkImageLayout         to,
        VkImageAspectFlags    aspect,
        VkImage               image,
        VkCommandBuffer       commandBuffer
    );
}
