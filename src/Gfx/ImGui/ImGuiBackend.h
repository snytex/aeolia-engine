/*
 * @file ImGuiBackend.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Window.h>
#include <Gfx/Core/VulkanContext.h>
#include <Gfx/Presentation/Swapchain.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

namespace vaeron::gfx {
    class ImGuiBackend {
    public:
        ImGuiBackend(core::Window& window, VkContext& ctx, Swapchain& swapchain);
        ~ImGuiBackend();

        void BeginFrame();
        void Record(VkCommandBuffer commandBuffer);

    private:
        void        CreateContext();
        void        Init();
        static void CheckVkResult(VkResult result);
        void        Destroy();

        GLFWwindow* window_    = nullptr;
        VkContext*  ctx_       = nullptr;
        Swapchain*  swapchain_ = nullptr;
    };
} // namespace vaeron::gfx
