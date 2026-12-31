/*
 * @file Renderer.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Resources/GlobalLayouts.h>
#include <Core/Data/Format.h>
#include <Gfx/Renderer/Renderer.h>
#include <Gfx/Backend/Vulkan/Sync.h>
#include <Gfx/Backend/Vulkan/Check.h>
#include <Core/Logger.h>
#include <vulkan/vk_enum_string_helper.h>
#include <volk.h>

namespace aeo::renderer {
    namespace {
        constexpr VkDescriptorPoolSize kFramePoolSizes[] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, kMaxFramesInFlight}};
    }

    struct Renderer::Impl {
        Impl(core::Window& window, gfx::VkContext& ctx, gfx::ShaderRegistry& shaders) :
            window        (&window),
            ctx           (&ctx),
            swapchain     (ctx, {window.FramebufferSize()}),
            depthImage    (
                ctx,
                swapchain.Extent(),
                ctx.DepthFormat(),
                VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                VK_IMAGE_ASPECT_DEPTH_BIT
            ),
            descriptorPool(ctx, {.sizes = kFramePoolSizes, .maxSets = kMaxFramesInFlight}),
            pipelines     (ctx.Device(), kMaxFramesInFlight),
            imgui         (window, ctx, swapchain) {
            layouts.Create(ctx.Device());
            pipelines.SetSharedLayout(layouts.pipeline);
            pipelineIds = CreateAllPipelines(pipelines, shaders, swapchain.Format(), ctx.DepthFormat());
        }

        std::array<Frame, kMaxFramesInFlight> frames;
        VkCommandPool                         cmdPool   = VK_NULL_HANDLE;
        VkCommandBuffer                       cmdBuffer = VK_NULL_HANDLE;

        core::Window*        window = nullptr;
        gfx::VkContext*      ctx    = nullptr;
        gfx::Swapchain       swapchain;
        gfx::Image           depthImage;
        gfx::DescriptorPool  descriptorPool;
        gfx::PipelineManager pipelines;
        gfx::ImGuiBackend    imgui;

        renderer::PipelineIDs pipelineIds;

        gfx::GlobalLayouts layouts;

        uint32_t frameIndex = 0;
        uint32_t imageIndex = 0;
    };

    Renderer::Renderer(core::Window& window, gfx::VkContext& ctx, gfx::ShaderRegistry& shaders) {
        impl_ = std::make_unique<Impl>(window, ctx, shaders);

        InitFrames();
        SetCameraBuffer();
    }

    Renderer::~Renderer() {
        Destroy();
    }

    VkCommandPool Renderer::CommandPool() const noexcept {
        return impl_->cmdPool;
    }
    VkCommandBuffer Renderer::CommandBuffer() const noexcept {
        return impl_->cmdBuffer;
    }
    VkSwapchainKHR Renderer::Swapchain() const noexcept {
        return impl_->swapchain.Handle();
    }
    VkExtent2D Renderer::Extent() const noexcept {
        return impl_->swapchain.Extent();
    }
    VkFormat Renderer::Format() const noexcept {
        return impl_->swapchain.Format();
    }
    float Renderer::Aspect() const {
        return static_cast<float>(Extent().width) / static_cast<float>(Extent().height);
    }

    void Renderer::InitFrames() {
        VkDevice device = impl_->ctx->Device();

        for (auto& frame : impl_->frames) {
            VkCommandPoolCreateInfo poolInfo{};
            poolInfo.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
            poolInfo.queueFamilyIndex = impl_->ctx->Families().graphics;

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
            setAllocInfo.descriptorPool     = impl_->descriptorPool.Handle();
            setAllocInfo.descriptorSetCount = 1;
            setAllocInfo.pSetLayouts        = &impl_->layouts.frame;

            VK_CHECK(vkAllocateDescriptorSets(device, &setAllocInfo, &frame.descriptorSet));

            frame.camBuffer = gfx::Buffer(
                *impl_->ctx,
                sizeof(CameraBuffer),
                VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                VMA_MEMORY_USAGE_AUTO
            );
        }
        logger::Get(logger::Channel::Renderer).debug("Frames initialized");
    }

    bool Renderer::BeginFrame(scene::Camera& camera) {
        VkDevice device = impl_->ctx->Device();

        impl_->imgui.BeginFrame();

        if (impl_->window->WasResized()) {
            RecreateSwapchain();
            impl_->depthImage.Recreate(impl_->swapchain.Extent());
        }

        VkSwapchainKHR swapchain = impl_->swapchain.Handle();
        Frame&         frame     = impl_->frames[impl_->frameIndex];

        vkWaitForFences(device, 1, &frame.inFlight, VK_TRUE, UINT64_MAX);

        VkResult r = vkAcquireNextImageKHR(
            device,
            swapchain,
            UINT64_MAX,
            frame.imageAvailable,
            VK_NULL_HANDLE,
            &impl_->imageIndex
        );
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

        gfx::Buffer& camBuffer = frame.camBuffer;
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
            impl_->swapchain.Image(impl_->imageIndex),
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
            impl_->depthImage.Handle(),
            frame.commandBuffer
        );

        VkRenderingAttachmentInfo color{};
        color.sType            = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        color.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        color.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.imageView        = impl_->swapchain.ImageView(impl_->imageIndex);
        color.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;

        VkRenderingAttachmentInfo depth{};
        depth.sType                   = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        depth.imageView               = impl_->depthImage.View();
        depth.resolveMode             = VK_RESOLVE_MODE_NONE;
        depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth.clearValue.depthStencil = {1.0f, 0};

        VkRenderingInfo rendering{};
        rendering.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments    = &color;
        rendering.renderArea           = {{0, 0}, impl_->swapchain.Extent()};
        rendering.layerCount           = 1;
        rendering.pDepthAttachment     = &depth;

        vkCmdBeginRendering(frame.commandBuffer, &rendering);

        float      width  = static_cast<float>(impl_->swapchain.Extent().width);
        float      height = static_cast<float>(impl_->swapchain.Extent().height);
        VkViewport viewport{0.0f, 0.0f, width, height, 0.0f, 1.0f};
        vkCmdSetViewport(frame.commandBuffer, 0, 1, &viewport);

        VkRect2D scissor{{0, 0}, impl_->swapchain.Extent()};
        vkCmdSetScissor(frame.commandBuffer, 0, 1, &scissor);

        return true;
    }

    bool Renderer::EndFrame() {
        VkSwapchainKHR swapchain = impl_->swapchain.Handle();
        Frame&         frame     = impl_->frames[impl_->frameIndex];

        impl_->imgui.Record(frame.commandBuffer);

        vkCmdEndRendering(frame.commandBuffer);

        gfx::BarrierTransition(
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            0,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            VK_IMAGE_ASPECT_COLOR_BIT,
            impl_->swapchain.Image(impl_->imageIndex),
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
        semaphoreSubmit[1].semaphore   = impl_->swapchain.RenderFinished(impl_->imageIndex);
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

        VK_CHECK(vkQueueSubmit2(impl_->ctx->GraphicsQueue(), 1, &submit, frame.inFlight));

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.pImageIndices      = &impl_->imageIndex;
        presentInfo.swapchainCount     = 1;
        presentInfo.pSwapchains        = &swapchain;
        presentInfo.waitSemaphoreCount = 1;

        VkSemaphore renderFinished  = impl_->swapchain.RenderFinished(impl_->imageIndex);
        presentInfo.pWaitSemaphores = &renderFinished;

        VkResult r = vkQueuePresentKHR(impl_->ctx->PresentQueue(), &presentInfo);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR || impl_->window->WasResized())
            RecreateSwapchain();

        impl_->frameIndex = (impl_->frameIndex + 1) % kMaxFramesInFlight;

        return true;
    }

    // void Renderer::BindTexture(VkCommandBuffer cmd, VkPipelineLayout layout, uint32_t descriptorSetID) {
    //     vkCmdBindDescriptorSets(
    //         cmd,
    //         VK_PIPELINE_BIND_POINT_GRAPHICS,
    //         layout,
    //         descriptorSetID,
    //         1,
    //         gfx::GlobalLayouts::material,
    //         0,
    //         nullptr
    //     );
    // }

    void Renderer::DrawGrid() {
        const Frame&    frame = impl_->frames[impl_->frameIndex];
        VkCommandBuffer cmd   = frame.commandBuffer;

        const gfx::Pipeline& p = impl_->pipelines.GetByID(impl_->pipelineIds.grid);
        impl_->pipelines.Bind(cmd, p);

        vkCmdBindDescriptorSets(
            cmd,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            p.Layout(),
            0,
            1,
            &frame.descriptorSet,
            0,
            nullptr
        );
        vkCmdDraw(cmd, 3, 1, 0, 0);
    }

    void Renderer::DrawMesh(const gfx::Mesh& mesh, const glm::mat4& model) {
        const Frame&    frame = impl_->frames[impl_->frameIndex];
        VkCommandBuffer cmd   = frame.commandBuffer;

        const gfx::Pipeline& p = impl_->pipelines.GetByID(impl_->pipelineIds.mesh);
        mesh.Bind(cmd);

        impl_->pipelines.PushConstants(cmd, p, model, 0);
        impl_->pipelines.Bind(cmd, p);

        vkCmdBindDescriptorSets(
            cmd,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            p.Layout(),
            0,
            1,
            &frame.descriptorSet,
            0,
            nullptr
        );
        mesh.Draw(cmd);
    }

    void Renderer::DrawModel(const scene::Model& model) {
        if (model.meshes.Empty()) {
            return;
        }

        for (const auto& node : model.nodes) {
            if (!node.meshID.has_value())
                continue;

            DrawMesh(model.meshes[node.meshID.value()], model.modelMatrix * node.worldMatrix);
        }
    }

    void Renderer::DrawTest() {
        const Frame&    frame = impl_->frames[impl_->frameIndex];
        VkCommandBuffer cmd   = frame.commandBuffer;

        const gfx::Pipeline& p = impl_->pipelines.GetByID(impl_->pipelineIds.test);
        impl_->pipelines.Bind(cmd, p);

        vkCmdDraw(cmd, 3, 1, 0, 0);
    }

    void Renderer::RenderScene(const scene::Scene& scene) {
        for (const auto& model : scene.Models()) {
            DrawModel(model);
        }
    }

    void Renderer::SetCameraBuffer() {
        for (Frame& frame : impl_->frames) {
            VkDescriptorBufferInfo bufferInfo{};
            bufferInfo.buffer = frame.camBuffer.Handle();
            bufferInfo.offset = 0;
            bufferInfo.range  = sizeof(CameraBuffer);

            VkWriteDescriptorSet write{};
            write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write.dstSet          = frame.descriptorSet;
            write.dstBinding      = 0;
            write.descriptorCount = 1;
            write.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            write.pBufferInfo     = &bufferInfo;

            vkUpdateDescriptorSets(impl_->ctx->Device(), 1, &write, 0, nullptr);
        }
    }

    void Renderer::RecreateSwapchain() {
        VkDevice   device = impl_->ctx->Device();
        VkExtent2D extent = impl_->window->FramebufferSize();

        vkDeviceWaitIdle(device);

        if (extent.width == 0 && extent.height == 0) {
            // wait
        }

        impl_->swapchain.Recreate(extent);
    }

    void Renderer::Destroy() {
        VkDevice device = impl_->ctx->Device();

        vkDeviceWaitIdle(device);

        for (auto& frame : impl_->frames) {
            vkDestroySemaphore(device, frame.imageAvailable, nullptr);
            vkDestroyFence(device, frame.inFlight, nullptr);
            vkDestroyCommandPool(device, frame.commandPool, nullptr);
        }

        impl_->layouts.Destroy(device);
        impl_ = nullptr;
    }
} // namespace aeo::renderer
