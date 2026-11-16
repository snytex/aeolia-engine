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
#include <spdlog/spdlog.h>

namespace vaeron {
    Engine::Engine(const EngineDesc& desc) :
        window_        (desc.windowWidth, desc.windowHeight, desc.applicationName),
        input_         (window_.Handle()),
        ctx_           (MakeContextDesc(desc, window_)),
        shaderRegistry_(ctx_),
        renderer_      (window_, ctx_, shaderRegistry_) {}

    Engine::~Engine() {}

    const std::vector<gfx::Vertex> vertices = {
        {{0.0f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
        {{0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}},
    };

    const std::vector<uint32_t> indices = {0, 1, 2};

    void Engine::Run() {
        gfx::Mesh triangle(ctx_, vertices, indices);

        float lastTime = 0.0f;
        while (!window_.ShouldClose()) {
            glfwSetInputMode(window_.Handle(), GLFW_CURSOR, cursorState_);
            float thisTime = glfwGetTime();
            float delta    = thisTime - lastTime;
            lastTime       = thisTime;

            float     aspect = renderer_.Aspect();
            glm::mat4 model(1.0f);
            glm::mat4 view = camera_.View();
            glm::mat4 proj;

            proj = glm::perspective(glm::radians(camera_.Fov()), aspect, camera_.NearPlane(), camera_.FarPlane());
            proj[1][1] *= -1; // y flip

            window_.PollEvents();
            input_.Update();

            if (input_.IsActionDown(core::Action::MoveForward))
                camera_.Move(scene::Direction::Forward, delta);
            if (input_.IsActionDown(core::Action::MoveBackward))
                camera_.Move(scene::Direction::Backward, delta);
            if (input_.IsActionDown(core::Action::MoveLeft))
                camera_.Move(scene::Direction::Left, delta);
            if (input_.IsActionDown(core::Action::MoveRight))
                camera_.Move(scene::Direction::Right, delta);
            if (input_.IsActionDown(core::Action::MoveUp))
                camera_.Move(scene::Direction::Up, delta);
            if (input_.IsActionDown(core::Action::MoveDown))
                camera_.Move(scene::Direction::Down, delta);

            const glm::vec2 mouse = input_.MouseDelta();
            camera_.Rotate(mouse.x, mouse.y);

            glm::mat4 mvp = proj * view * model;

            if (renderer_.BeginFrame()) {
                renderer_.DrawMesh(triangle, mvp);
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
