/*
 * @file Immediate.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Backend/Vulkan/Check.h>
#include <Gfx/Backend/Vulkan/Immediate.h>

namespace aeo::gfx {
    ImSubmitter::ImSubmitter(VkContext& ctx) : ctx_(ctx) {
        VkDevice device = ctx.Device();

        // --- Im. Command Pool ------------------------
        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.queueFamilyIndex = ctx.Families().graphics;
        poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

        VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &imPool_));

        // --- Im. Command Buffer  ----------------------
        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool        = imPool_;
        allocInfo.commandBufferCount = 1;

        VK_CHECK(vkAllocateCommandBuffers(device, &allocInfo, &imCommandBuffer_));

        // --- Im. Fence --------------------------------
        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &imFence_));
    }

    ImSubmitter::~ImSubmitter() {
        VkDevice device = ctx_.Device();

        if (imFence_)
            vkDestroyFence(device, imFence_, nullptr);
        if (imPool_)
            vkDestroyCommandPool(device, imPool_, nullptr);
    }

    void ImSubmitter::Submit(std::function<void(VkCommandBuffer cmd)>&& function) {
        VkDevice device = ctx_.Device();

        vkResetFences(device, 1, &imFence_);
        vkResetCommandBuffer(imCommandBuffer_, 0);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        vkBeginCommandBuffer(imCommandBuffer_, &beginInfo);

        function(imCommandBuffer_);

        vkEndCommandBuffer(imCommandBuffer_);

        VkCommandBufferSubmitInfo cmdInfo{};
        cmdInfo.sType         = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
        cmdInfo.commandBuffer = imCommandBuffer_;

        VkSubmitInfo2 submit{};
        submit.sType                  = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
        submit.commandBufferInfoCount = 1;
        submit.pCommandBufferInfos    = &cmdInfo;

        vkQueueSubmit2(ctx_.GraphicsQueue(), 1, &submit, imFence_);

        vkWaitForFences(device, 1, &imFence_, VK_TRUE, UINT64_MAX);
    }
} // namespace aeo::gfx
