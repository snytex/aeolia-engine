/**
 * @file Window.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Core/Window.h>
#include <Utils/Logger.h>
#include <volk.h>

namespace vaeron::core {
    Window::Window(uint32_t width, uint32_t height, const char* title) {
        Init();
        CreateWindow(width, height, title);
    }
    Window::~Window() {}

    VkExtent2D Window::FramebufferSize() const noexcept {
        int w, h;

        glfwGetFramebufferSize(handle_, &w, &h);
        return VkExtent2D{static_cast<uint32_t>(w), static_cast<uint32_t>(h)};
    }

    void Window::Init() {
        // glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
        glfwInit();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    }

    void Window::CreateWindow(uint32_t width, uint32_t height, const char* title) {
        handle_ = glfwCreateWindow(width, height, title, nullptr, nullptr);
        if (!handle_) {
            logger::Get(logger::Channel::Glfw).info("Couldn't create GLFW window");
        }
        logger::Get(logger::Channel::Glfw).info("Window created at {}", fmt::ptr(handle_));
    }

    VkSurfaceKHR Window::CreateSurface(VkInstance instance) {
        // The owner should still be VkContext!
        VkSurfaceKHR surface = VK_NULL_HANDLE;

        VK_CHECK(glfwCreateWindowSurface(instance, handle_, nullptr, &surface));
        logger::Get(logger::Channel::Glfw).info("Surface created at {}", fmt::ptr(surface));

        return surface;
    }

    std::vector<const char*> Window::RequiredVulkanExtensions() {
        uint32_t     glfwExtensionCount = 0;
        const char** glfwExtensions     = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        std::vector<const char*> extensions{glfwExtensions, glfwExtensions + glfwExtensionCount};

        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

        return extensions;
    }
} // namespace vaeron::core
