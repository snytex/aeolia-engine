/*
 * @file Window.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#define GLFW_INCLUDE_VULKAN

#include <GLFW/glfw3.h>
#include <vector>
#include <string>

namespace vaeron::core {
    class Window {
    public:
        explicit Window(uint32_t width, uint32_t height, const std::string& title);
        ~Window();

        Window(const Window&) noexcept            = delete;
        Window& operator=(const Window&) noexcept = delete;

        Window(Window&&) noexcept;
        Window& operator=(Window&&) noexcept;

        [[nodiscard]] GLFWwindow* Handle() const noexcept { return window_; }

        VkExtent2D                      FramebufferSize() const noexcept;
        void                            Init();
        void                            CreateWindow(uint32_t width, uint32_t height, const char* title);
        VkSurfaceKHR                    CreateSurface(VkInstance instance);
        static std::vector<const char*> RequiredVulkanExtensions();

        static void PollEvents();
        bool        ShouldClose() const { return glfwWindowShouldClose(window_); }
        bool        WasResized() const { return resized_; }
        void        ResetResized() noexcept { resized_ = false; }

    private:
        GLFWwindow* window_  = nullptr;
        bool        resized_ = false;
    };
} // namespace vaeron::core
