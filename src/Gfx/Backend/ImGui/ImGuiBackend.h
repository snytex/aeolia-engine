/**
 * @file ImGuiBackend.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Core/Window.h>
#include <Gfx/Backend/Vulkan/Context.h>
#include <Gfx/Backend/Vulkan/Swapchain.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

namespace aeo::gfx {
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
} // namespace aeo::gfx
