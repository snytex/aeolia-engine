/*
 * @file Window.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Core/Input/InputManager.h>
#include <Core/Window.h>
#include <Utils/Logger.h>
#include <volk.h>
#include <utility>
#include <stdexcept>

namespace aeo::core {
    Window::Window(uint32_t width, uint32_t height, const std::string& title) {
        Init();
        CreateWindow(width, height, title.c_str());
    }

    Window::~Window() {
        glfwDestroyWindow(window_);
        glfwTerminate();
    }

    Window::Window(Window&& o) noexcept : window_(std::exchange(o.window_, nullptr)) {}

    Window& Window::operator=(Window&& o) noexcept {
        if (this != &o) {
            std::swap(window_, o.window_);
        }
        return *this;
    }

    VkExtent2D Window::FramebufferSize() const noexcept {
        int w, h;

        glfwGetFramebufferSize(window_, &w, &h);
        return VkExtent2D{static_cast<uint32_t>(w), static_cast<uint32_t>(h)};
    }

    void Window::Init() {
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);

        if (!glfwInit()) {
            throw std::runtime_error("glfwInit() failed");
        }
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    }

    void Window::CreateWindow(uint32_t width, uint32_t height, const char* title) {
        window_ = glfwCreateWindow(width, height, title, nullptr, nullptr);
        if (!window_) {
            logger::Get(logger::Channel::Window).error("Couldn't create GLFW window");
        }
        logger::Get(logger::Channel::Window).info("{}x{}", width, height);

        glfwSetWindowUserPointer(window_, &ctx_);
        glfwSetKeyCallback(window_, KeyCallback);
        glfwSetFramebufferSizeCallback(window_, [](GLFWwindow* handle, int, int) {
            auto* self     = static_cast<Window*>(glfwGetWindowUserPointer(handle));
            self->resized_ = true;
        });
    }

    VkSurfaceKHR Window::CreateSurface(VkInstance instance) {
        // The owner should still be VkContext!
        VkSurfaceKHR surface = VK_NULL_HANDLE;

        VK_CHECK(glfwCreateWindowSurface(instance, window_, nullptr, &surface));
        logger::Get(logger::Channel::Window).debug("Surface created", fmt::ptr(surface));

        return surface;
    }

    std::vector<const char*> Window::RequiredVulkanExtensions() {
        uint32_t     glfwExtensionCount = 0;
        const char** glfwExtensions     = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        std::vector<const char*> extensions{glfwExtensions, glfwExtensions + glfwExtensionCount};

        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

        return extensions;
    }

    void Window::PollEvents() {
        glfwPollEvents();
    }

    void Window::KeyCallback(V_REQUIRED GLFWwindow* window, int key, V_UNUSED int, int action, V_UNUSED int) {
        auto* ctx = static_cast<WindowContext*>(glfwGetWindowUserPointer(window));
        if (ctx->pInputManager)
            ctx->pInputManager->OnKey(key, action);
    }

    void Window::SetInputManager(InputManager* input) {
        ctx_.pInputManager = input;
    }

    void Window::ToggleFullscreen() {
        // TODO: implement
    }
} // namespace aeo::core
