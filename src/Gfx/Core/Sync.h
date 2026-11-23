/*
 * @file Sync.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <volk.h>

namespace vaeron::gfx {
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
