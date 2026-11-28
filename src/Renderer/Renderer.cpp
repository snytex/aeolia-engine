/*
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
#include <Gfx/Core/Sync.h>
#include <vulkan/vk_enum_string_helper.h>
#include <volk.h>

namespace vaeron::renderer {
    namespace {
        constexpr gfx::DescriptorBinding kFrameBindings[] = {
            {.binding            = 0,
                .type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .descriptorCount = 1,
                .stages          = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT},
        };
    }

    constexpr VkDescriptorPoolSize kFramePoolSizes[] = {
        {.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = kMaxFramesInFlight},
    };

    Renderer::Renderer(core::Window& window, gfx::VkContext& ctx, gfx::ShaderRegistry& registry) :
        window_        (&window),
        ctx_           (&ctx),
        swapchain_     (ctx, {window.FramebufferSize()}),
        depthImage_    (
            ctx,
            swapchain_.Extent(),
            ctx.DepthFormat(),
            VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
            VK_IMAGE_ASPECT_DEPTH_BIT
        ),
        setLayout_     (ctx, kFrameBindings),
        descriptorPool_(ctx, {.sizes = kFramePoolSizes, .maxSets = kMaxFramesInFlight}),
        pipeline_      (ctx, MakePipelineDesc(registry, swapchain_.Format(), setLayout_.Handle())),
        imgui_         (window, ctx, swapchain_) {
        VkFormat format = swapchain_.Format();
        logger::Get(logger::Channel::Renderer).info("Chosen swapchain format: {}", string_VkFormat(format));
        InitFrames();
        SetCameraBuffer(frames_.at(frameIndex_).camBuffer);
    }

    Renderer::~Renderer() {
        Destroy();
    }

    void Renderer::InitFrames() {
        VkDevice              device    = ctx_->Device();
        VkDescriptorSetLayout setLayout = setLayout_.Handle();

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

            VkDescriptorSetAllocateInfo setAllocInfo{};
            setAllocInfo.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
            setAllocInfo.descriptorPool     = descriptorPool_.Handle();
            setAllocInfo.descriptorSetCount = 1;
            setAllocInfo.pSetLayouts        = &setLayout;

            VK_CHECK(vkAllocateDescriptorSets(device, &setAllocInfo, &frame.descriptorSet));

            frame.camBuffer =
                gfx::Buffer(*ctx_, sizeof(CameraBuffer), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO);
        }
        logger::Get(logger::Channel::Renderer).info("Frames initialized");
    }

    bool Renderer::BeginFrame(scene::Camera& camera) {
        VkDevice device = ctx_->Device();

        imgui_.BeginFrame();

        if (window_->WasResized())
            RecreateSwapchain();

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

        // camera
        CameraBuffer cam{};
        cam.view     = camera.View();
        cam.proj     = camera.Projection(Aspect());
        cam.viewProj = cam.proj * cam.view;
        cam.pos      = camera.Position();

        gfx::Buffer& camBuffer = frames_.at(frameIndex_).camBuffer;
        camBuffer.Write(&cam, sizeof(CameraBuffer), 0);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        VK_CHECK(vkBeginCommandBuffer(frame.commandBuffer, &beginInfo));

        // color
        gfx::BarrierTransition(
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            0,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_IMAGE_ASPECT_COLOR_BIT,
            swapchain_.Image(imageIndex_),
            frame.commandBuffer
        );

        // depth
        gfx::BarrierTransition(
            VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
            VK_IMAGE_ASPECT_DEPTH_BIT,
            depthImage_.Handle(),
            frame.commandBuffer
        );

        VkRenderingAttachmentInfo color{};
        color.sType            = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        color.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        color.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.imageView        = swapchain_.ImageView(imageIndex_);
        color.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;

        VkRenderingAttachmentInfo depth{};
        depth.sType                   = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        depth.imageView               = depthImage_.View();
        depth.resolveMode             = VK_RESOLVE_MODE_NONE;
        depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth.clearValue.depthStencil = {1.0f, 0};

        VkRenderingInfo rendering{};
        rendering.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments    = &color;
        rendering.renderArea           = {{0, 0}, swapchain_.Extent()};
        rendering.layerCount           = 1;
        rendering.pDepthAttachment     = &depth;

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

        imgui_.Record(frame.commandBuffer);

        vkCmdEndRendering(frame.commandBuffer);

        gfx::BarrierTransition(
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            0,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            VK_IMAGE_ASPECT_COLOR_BIT,
            swapchain_.Image(imageIndex_),
            frame.commandBuffer
        );

        VK_CHECK(vkEndCommandBuffer(frame.commandBuffer));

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

        VK_CHECK(vkQueueSubmit2(ctx_->GraphicsQueue(), 1, &submit, frame.inFlight));

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.pImageIndices      = &imageIndex_;
        presentInfo.swapchainCount     = 1;
        presentInfo.pSwapchains        = &swapchain;
        presentInfo.waitSemaphoreCount = 1;

        VkSemaphore renderFinished  = swapchain_.RenderFinished(imageIndex_);
        presentInfo.pWaitSemaphores = &renderFinished;

        VkResult r = vkQueuePresentKHR(ctx_->PresentQueue(), &presentInfo);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR || window_->WasResized())
            RecreateSwapchain();

        frameIndex_ = (frameIndex_ + 1) % kMaxFramesInFlight;

        return true;
    }

    void Renderer::DrawMesh(const gfx::Mesh& mesh, const glm::mat4& model) {
        VkCommandBuffer commandBuffer = frames_.at(frameIndex_).commandBuffer;

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_.Handle());
        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipeline_.Layout(),
            0,
            1,
            &frames_.at(frameIndex_).descriptorSet,
            0,
            nullptr
        );
        pipeline_.PushConstants(commandBuffer, model, 0);

        mesh.Bind(commandBuffer);
        mesh.Draw(commandBuffer);
    }

    void Renderer::SetCameraBuffer(const gfx::Buffer& buffer) {
        for (auto& frame : frames_) {
            VkDescriptorBufferInfo bufferInfo{};
            bufferInfo.buffer = buffer.Handle();
            bufferInfo.offset = 0;
            bufferInfo.range  = sizeof(CameraBuffer);

            VkWriteDescriptorSet write{};
            write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write.dstSet          = frame.descriptorSet;
            write.dstBinding      = 0;
            write.descriptorCount = 1;
            write.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            write.pBufferInfo     = &bufferInfo;

            vkUpdateDescriptorSets(ctx_->Device(), 1, &write, 0, nullptr);
        }
    }

    gfx::GraphicsPipelineDesc Renderer::MakePipelineDesc(
        gfx::ShaderRegistry&  registry,
        VkFormat              colorFormat,
        VkDescriptorSetLayout setLayout
    ) {
        return {
            .vertexModule   = registry.Module("Grid.vert.spv"),
            .fragmentModule = registry.Module("Grid.frag.spv"),
            .colorFormat    = colorFormat,
            .ranges         = {{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(glm::mat4)}},
            .setLayouts     = {setLayout}
        };
    };

    void Renderer::RecreateSwapchain() {
        VkDevice   device = ctx_->Device();
        VkExtent2D extent = window_->FramebufferSize();

        vkDeviceWaitIdle(device);

        if (extent.width == 0 && extent.height == 0) {
            // wait
        }

        swapchain_.Recreate(extent);
        depthImage_.window_->ResetResized();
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
