/*
 * @file Sync.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Backend/Vulkan/Sync.h>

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
    ) {
        VkImageMemoryBarrier2 b{};
        b.sType                           = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        b.image                           = image;
        b.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
        b.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
        b.srcStageMask                    = srcStage;
        b.dstStageMask                    = dstStage;
        b.srcAccessMask                   = srcAccess;
        b.dstAccessMask                   = dstAccess;
        b.oldLayout                       = from;
        b.newLayout                       = to;
        b.subresourceRange.aspectMask     = aspect;
        b.subresourceRange.baseArrayLayer = 0;
        b.subresourceRange.layerCount     = 1;
        b.subresourceRange.baseMipLevel   = 0;
        b.subresourceRange.levelCount     = 1;

        VkDependencyInfo dependency{};
        dependency.sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependency.imageMemoryBarrierCount = 1;
        dependency.pImageMemoryBarriers    = &b;

        vkCmdPipelineBarrier2(commandBuffer, &dependency);
    }
} // namespace aeo::gfx
