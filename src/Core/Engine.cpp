/*
 * @file Engine.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Engine.h>
#include <Gfx/Resources/Mesh.h>
#include <glm/mat4x4.hpp>

namespace vaeron {
    Engine::Engine(const EngineDesc& desc) :
        window_        (desc.windowWidth, desc.windowHeight, desc.applicationName),
        ctx_           (MakeContextDesc(desc, window_)),
        shaderRegistry_(ctx_),
        renderer_      (window_, ctx_, shaderRegistry_) {}

    Engine::~Engine() {}

    const std::vector<gfx::Vertex> vertices = {
        {{0.0f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
        {{-0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}},
    };

    const std::vector<uint32_t> indices = {0, 1, 2};

    void Engine::Run() {
        float     aspect = renderer_.Aspect();
        gfx::Mesh triangle(ctx_, vertices, indices);
        glm::mat4 model(1.0f);
        glm::mat4 proj = glm::ortho(-aspect, aspect, -1.0f, 1.0f);

        float time = static_cast<float>(glfwGetTime());

        glm::mat4 mp = proj * model;

        while (!window_.ShouldClose()) {
            window_.PollEvents();

            if (renderer_.BeginFrame()) {
                renderer_.DrawMesh(triangle, mp);
                renderer_.EndFrame();
            }
        }
        WaitIdle();
    }

    gfx::VkContextDesc Engine::MakeContextDesc(const EngineDesc& desc, core::Window& window) {
        return {
            .applicationName    = desc.applicationName,
            .applicationVersion = desc.applicationVersion,
            .instanceExtensions = core::Window::RequiredVulkanExtensions(),
            .createSurface      = [&window](VkInstance instance) { return window.CreateSurface(instance); },
            .enableValidation   = true
        };
    }

    void Engine::WaitIdle() {
        VkDevice device = ctx_.Device();

        vkDeviceWaitIdle(device);
    }
} // namespace vaeron
