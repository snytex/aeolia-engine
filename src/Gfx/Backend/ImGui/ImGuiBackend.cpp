/*
 * @file ImGuiBackend.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Logger.h>
#include <Gfx/Backend/Vulkan/Check.h>
#include <Gfx/Backend/ImGui/ImGuiBackend.h>

namespace aeo::gfx {
    ImGuiBackend::ImGuiBackend(core::Window& window, VkContext& ctx, Swapchain& swapchain) :
        window_   (window.Handle()),
        ctx_      (&ctx),
        swapchain_(&swapchain) {
        CreateContext();
        Init();
    }

    ImGuiBackend::~ImGuiBackend() {
        Destroy();
    }

    void ImGuiBackend::CreateContext() {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

        // setup style
        ImGui::StyleColorsDark();
    }

    void ImGuiBackend::Init() {
        ImGui_ImplGlfw_InitForVulkan(window_, true);
        ImGui_ImplVulkan_InitInfo initInfo{};
        initInfo.Instance            = ctx_->Instance();
        initInfo.PhysicalDevice      = ctx_->PhysicalDevice();
        initInfo.Device              = ctx_->Device();
        initInfo.QueueFamily         = ctx_->Families().graphics;
        initInfo.Queue               = ctx_->GraphicsQueue();
        initInfo.PipelineCache       = VK_NULL_HANDLE; // TODO
        initInfo.MinImageCount       = swapchain_->MinImageCount();
        initInfo.ImageCount          = swapchain_->ImageCount();
        initInfo.DescriptorPoolSize  = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;
        initInfo.DescriptorPool      = VK_NULL_HANDLE;
        initInfo.CheckVkResultFn     = CheckVkResult;
        initInfo.UseDynamicRendering = true;

        VkFormat colorFormat                                  = swapchain_->Format();
        VkFormat depthFormat                                  = ctx_->DepthFormat();
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo = {
            .sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
            .colorAttachmentCount    = 1,
            .pColorAttachmentFormats = &colorFormat,
            .depthAttachmentFormat   = depthFormat,
        };

        ImGui_ImplVulkan_Init(&initInfo);
        logger::Get(logger::Channel::Vulkan).debug("Dear ImGui initialized");
    }

    void ImGuiBackend::BeginFrame() {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void ImGuiBackend::Record(VkCommandBuffer commandBuffer) {
        ImGui::Render();
        ImDrawData* drawData = ImGui::GetDrawData();
        ImGui_ImplVulkan_RenderDrawData(drawData, commandBuffer);
    }

    void ImGuiBackend::CheckVkResult(VkResult result) {
        VK_CHECK(result);
    }

    void ImGuiBackend::Destroy() {
        vkDeviceWaitIdle(ctx_->Device());
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
} // namespace aeo::gfx
