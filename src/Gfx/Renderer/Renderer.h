/**
 * @file Renderer.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Gfx/Backend/Vulkan/Context.h>
#include <Gfx/Backend/Vulkan/Swapchain.h>
#include <Gfx/Pipeline/DescriptorManager.h>
#include <Gfx/Pipeline/PipelineManager.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <Gfx/Backend/ImGui/ImGuiBackend.h>
#include <Gfx/Resources/Buffer.h>
#include <Gfx/Resources/Mesh.h>
#include <Gfx/Resources/Image.h>
#include <Gfx/Resources/GlobalLayouts.h>
#include <Gfx/Renderer/GpuTypes.h>
#include <Gfx/Renderer/PipelineSetup.h>
#include <Scene/Scene.h>
#include <Scene/Model.h>
#include <Scene/Camera.h>
#include <volk.h>
#include <Core/Window.h>
#include <glm/mat4x4.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>

constexpr uint32_t kMaxFramesInFlight = 2;

namespace aeo::gfx::renderer {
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

        Renderer(const Renderer&)                  = delete;
        Renderer& operator=(const Renderer&)       = delete;
        Renderer(Renderer&& o) noexcept            = delete;
        Renderer& operator=(Renderer&& o) noexcept = delete;

        [[nodiscard]] VkCommandPool   CommandPool() const noexcept;
        [[nodiscard]] VkCommandBuffer CommandBuffer() const noexcept;
        [[nodiscard]] VkSwapchainKHR  Swapchain() const noexcept;
        [[nodiscard]] VkExtent2D      Extent() const noexcept;
        [[nodiscard]] VkFormat        Format() const noexcept;
        [[nodiscard]] float           Aspect() const;

        static bool Test(core::Window& window, gfx::VkContext& ctx, gfx::Swapchain& swapchain);

        bool BeginFrame(scene::Camera& camera);
        bool EndFrame();

        void BindTexture(VkCommandBuffer cmd, VkPipelineLayout layout, uint32_t descriptorSetID);

        // --- Drawing -----------------------
        void DrawTriangle(const glm::mat4& model);
        void DrawRectangle(const glm::mat4& model);
        void DrawModel(const scene::Model& model);
        void DrawFullscreen(const gfx::PipelineID pipeline);
        void DrawTest();

        // --- Scene Rendering ---------------
        void RenderScene(const scene::Scene& scene);

        void SetCameraBuffer();

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;

        void DrawMesh(const gfx::Mesh& mesh, const glm::mat4& model);
        void RecreateSwapchain();
        void InitFrames();
        void Destroy();
    };
} // namespace aeo::gfx::renderer
