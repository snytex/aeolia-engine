/**
 * @file Renderer.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Utils/Logger.h>
#include <Renderer/Renderer.h>
#include <Gfx/Sync.h>
#include <vulkan/vk_enum_string_helper.h>
#include <volk.h>

namespace vaeron::renderer {
    Renderer::Renderer(core::Window& window, gfx::VkContext& ctx) :
        window_   (&window),
        ctx_      (&ctx),
        swapchain_(ctx, {window.FramebufferSize()}),
        pipeline_ (
            ctx,
            {.vertShader           = "/home/snytex/Projects/vaeron-engine/build/release/shaders/Main.vert.spv",
                .fragShader        = "/home/snytex/Projects/vaeron-engine/build/release/shaders/Main.frag.spv",
                .colorFormat       = VK_FORMAT_B8G8R8A8_SRGB,
                .pushConstantRange = {.stageFlags = VK_SHADER_STAGE_VERTEX_BIT, .offset = 0, .size = sizeof(glm::mat4)}}
        ) {
        VkFormat format = swapchain_.Format();
        logger::Get(logger::Channel::Renderer).info("Swapchain format: {}", string_VkFormat(format));
        InitFrames();
    }

    Renderer::~Renderer() {
        Destroy();
    }

    void Renderer::InitFrames() {
        VkDevice device = ctx_->Device();

        for (auto& frame : frames_) {
            VkCommandPoolCreateInfo poolInfo{};
            poolInfo.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
            poolInfo.queueFamilyIndex = ctx_->Families().graphics;

            VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &frame.commandPool));

            VkCommandBufferAllocateInfo commandBufferInfo{};
            commandBufferInfo.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
            commandBufferInfo.commandPool        = frame.commandPool;
            commandBufferInfo.commandBufferCount = 1;

            VK_CHECK(vkAllocateCommandBuffers(device, &commandBufferInfo, &frame.commandBuffer));

            VkSemaphoreCreateInfo semaphoreInfo{};
            semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

            VK_CHECK(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &frame.imageAvailable));

            VkFenceCreateInfo fenceInfo{};
            fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

            VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &frame.inFlight));
        }
        logger::Get(logger::Channel::Renderer).info("Frames created");
    }

    bool Renderer::BeginFrame() {
        VkDevice device = ctx_->Device();

        if (window_->WasResized()) {
            vkDeviceWaitIdle(device);
            swapchain_.Recreate(window_->FramebufferSize());

            window_->ResetResized();
        }

        VkSwapchainKHR swapchain = swapchain_.Handle();
        Frame&         frame     = frames_.at(frameIndex_);

        vkWaitForFences(device, 1, &frame.inFlight, VK_TRUE, UINT64_MAX);

        VkResult r =
            vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, frame.imageAvailable, VK_NULL_HANDLE, &imageIndex_);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) {
            RecreateSwapchain();
            return false;
        }

        vkResetFences(device, 1, &frame.inFlight);
        vkResetCommandPool(device, frame.commandPool, 0);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        VK_CHECK(vkBeginCommandBuffer(frame.commandBuffer, &beginInfo));
        gfx::BarrierTransition(
            VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            0,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            swapchain_.Image(imageIndex_),
            frame.commandBuffer
        );

        VkRenderingAttachmentInfo color{};
        color.sType            = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        color.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        color.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.imageView        = swapchain_.ImageView(imageIndex_);
        color.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;

        VkRenderingInfo rendering{};
        rendering.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments    = &color;
        rendering.renderArea           = {{0, 0}, swapchain_.Extent()};
        rendering.layerCount           = 1;

        vkCmdBeginRendering(frame.commandBuffer, &rendering);

        float      width  = static_cast<float>(swapchain_.Extent().width);
        float      height = static_cast<float>(swapchain_.Extent().height);
        VkViewport viewport{0.0f, 0.0f, width, height, 0.0f, 1.0f};
        vkCmdSetViewport(frame.commandBuffer, 0, 1, &viewport);

        VkRect2D scissor{{0, 0}, swapchain_.Extent()};
        vkCmdSetScissor(frame.commandBuffer, 0, 1, &scissor);

        return true;
    }

    bool Renderer::EndFrame() {
        VkSwapchainKHR swapchain = swapchain_.Handle();
        Frame&         frame     = frames_.at(frameIndex_);

        vkCmdEndRendering(frame.commandBuffer);

        gfx::BarrierTransition(
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            0,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            swapchain_.Image(imageIndex_),
            frame.commandBuffer
        );

        vkEndCommandBuffer(frame.commandBuffer);

        VkCommandBufferSubmitInfo bufferSubmit{};
        bufferSubmit.sType         = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
        bufferSubmit.commandBuffer = frame.commandBuffer;

        VkSemaphoreSubmitInfo semaphoreSubmit[2]{};
        semaphoreSubmit[0].sType       = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        semaphoreSubmit[0].semaphore   = frame.imageAvailable;
        semaphoreSubmit[0].deviceIndex = 0;
        semaphoreSubmit[0].stageMask   = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

        semaphoreSubmit[1].sType       = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        semaphoreSubmit[1].semaphore   = swapchain_.RenderFinished(imageIndex_);
        semaphoreSubmit[1].deviceIndex = 0;
        semaphoreSubmit[1].stageMask   = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

        VkSubmitInfo2 submit{};
        submit.sType                    = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
        submit.commandBufferInfoCount   = 1;
        submit.pCommandBufferInfos      = &bufferSubmit;
        submit.waitSemaphoreInfoCount   = 1;
        submit.pWaitSemaphoreInfos      = &semaphoreSubmit[0];
        submit.signalSemaphoreInfoCount = 1;
        submit.pSignalSemaphoreInfos    = &semaphoreSubmit[1];

        vkQueueSubmit2(ctx_->GraphicsQueue(), 1, &submit, frame.inFlight);

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.pImageIndices      = &imageIndex_;
        presentInfo.swapchainCount     = 1;
        presentInfo.pSwapchains        = &swapchain;
        presentInfo.waitSemaphoreCount = 1;

        VkSemaphore renderFinished  = swapchain_.RenderFinished(imageIndex_);
        presentInfo.pWaitSemaphores = &renderFinished;

        vkQueuePresentKHR(ctx_->PresentQueue(), &presentInfo);

        frameIndex_ = (frameIndex_ + 1) % kMaxFramesInFlight;

        return true;
    }

    void Renderer::DrawTestTriangle() {
        VkCommandBuffer commandBuffer = frames_.at(frameIndex_).commandBuffer;

        vkCmdPushConstants(
            commandBuffer,
            pipeline_.Layout(),
            VK_SHADER_STAGE_VERTEX_BIT,
            0,
            sizeof(glm::mat4),
            &model_
        );

        float       time     = static_cast<float>(glfwGetTime());
        const float rotSpeed = 100.0f;

        model_ = glm::rotate(glm::mat4(1.0f), glm::radians(time) * rotSpeed, glm::vec3(0.0f, 0.0f, 1.0f));

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_.Handle());
        vkCmdDraw(commandBuffer, 3, 1, 0, 0);
    }

    void Renderer::RecreateSwapchain() {
        VkDevice   device = ctx_->Device();
        VkExtent2D extent = window_->FramebufferSize();

        vkDeviceWaitIdle(device);

        swapchain_.Recreate(extent);
        window_->ResetResized();
    }

    void Renderer::Destroy() {
        VkDevice device = ctx_->Device();

        vkDeviceWaitIdle(device);

        for (auto& frame : frames_) {
            vkDestroySemaphore(device, frame.imageAvailable, nullptr);
            vkDestroyFence(device, frame.inFlight, nullptr);
            vkDestroyCommandPool(device, frame.commandPool, nullptr);
        }
    }
} // namespace vaeron::renderer
