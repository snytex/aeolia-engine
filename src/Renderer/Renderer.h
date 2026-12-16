/*
 * @file Renderer.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <Gfx/Presentation/Swapchain.h>
#include <Gfx/Pipeline/DescriptorManager.h>
#include <Gfx/Pipeline/PipelineManager.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <Gfx/ImGui/ImGuiBackend.h>
#include <Gfx/Resources/Buffer.h>
#include <Gfx/Resources/Mesh.h>
#include <Gfx/Resources/Image.h>
#include <Renderer/GpuTypes.h>
#include <Renderer/PipelineSetup.h>
#include <Scene/Camera.h>
#include <volk.h>
#include <Core/Window.h>
#include <array>
#include <glm/mat4x4.hpp>
#include <glm/gtc/type_ptr.hpp>

constexpr uint32_t kMaxFramesInFlight = 2;

namespace aeo::renderer {
    struct Frame {
        VkCommandPool   commandPool;
        VkCommandBuffer commandBuffer;
        VkSemaphore     imageAvailable;
        VkFence         inFlight;

        VkDescriptorSet descriptorSet;
        gfx::Buffer     camBuffer;
    };

    class Renderer {
    public:
        Renderer(core::Window& window, gfx::VkContext& ctx, gfx::ShaderRegistry& registry);
        ~Renderer();

        Renderer(const Renderer&)            = delete;
        Renderer& operator=(const Renderer&) = delete;
        Renderer(Renderer&& o) noexcept;
        Renderer& operator=(Renderer&& o) noexcept;

        [[nodiscard]] VkCommandPool   CommandPool() const noexcept { return commandPool_; }
        [[nodiscard]] VkCommandBuffer CommandBuffer() const noexcept { return commandBuffer_; }
        [[nodiscard]] VkSwapchainKHR  Swapchain() const noexcept { return swapchain_.Handle(); }
        [[nodiscard]] VkExtent2D      Extent() const noexcept { return swapchain_.Extent(); }
        [[nodiscard]] VkFormat        Format() const noexcept { return swapchain_.Format(); }
        [[nodiscard]] float           Aspect() const {
            return static_cast<float>(Extent().width) / static_cast<float>(Extent().height);
        }

        static bool Test(core::Window& window, gfx::VkContext& ctx, gfx::Swapchain& swapchain);

        bool BeginFrame(scene::Camera& camera);
        bool EndFrame();

        // --- Shapes -----------------------
        void DrawGrid();
        void DrawTriangle(const glm::mat4& model);
        void DrawRectangle(const glm::mat4& model);
        void DrawMesh(const gfx::Mesh& mesh, const glm::mat4& model);

        void SetCameraBuffer(const gfx::Buffer& buffer);

    private:
        // static gfx::GraphicsPipelineDesc MakePipelineDesc(
        //     gfx::ShaderRegistry&  registry,
        //     VkFormat              colorFormat,
        //     VkDescriptorSetLayout setLayout
        // );
        void RecreateSwapchain();
        void InitFrames();
        void Destroy();

        std::array<Frame, kMaxFramesInFlight> frames_;
        VkCommandPool                         commandPool_   = VK_NULL_HANDLE;
        VkCommandBuffer                       commandBuffer_ = VK_NULL_HANDLE;

        core::Window*            window_ = nullptr;
        gfx::VkContext*          ctx_    = nullptr;
        gfx::Swapchain           swapchain_;
        gfx::Image               depthImage_;
        gfx::DescriptorSetLayout setLayout_;
        gfx::DescriptorPool      descriptorPool_;
        gfx::PipelineManager     pipelineManager_;
        gfx::ImGuiBackend        imgui_;

        renderer::PipelineIDs pipelineIds_;

        uint32_t frameIndex_ = 0;
        uint32_t imageIndex_ = 0;
    };
} // namespace aeo::renderer
