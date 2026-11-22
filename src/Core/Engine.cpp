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

#include <Renderer/GpuTypes.h>
#include <imgui.h>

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
        window_.SetInputManager(&input_);
        glfwSetInputMode(window_.Handle(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        gfx::Mesh triangle(ctx_, vertices, indices);
        gfx::Buffer
            camBuffer(ctx_, sizeof(renderer::CameraUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO);

        renderer_.SetCameraBuffer(camBuffer);
        while (!window_.ShouldClose()) {
            float     aspect = renderer_.Aspect();
            glm::mat4 model(1.0f);
            glm::mat4 proj;

            proj = glm::perspective(glm::radians(camera_.Fov()), aspect, camera_.NearPlane(), camera_.FarPlane());
            proj[1][1] *= -1; // y flip

            float delta = clock_.Tick();
            input_.Update();
            window_.PollEvents();
            cameraController_.Update(window_.Handle(), input_, camera_, delta);

            glm::mat4 view = camera_.View();
            glm::mat4 mvp  = proj * view * model;

            renderer::CameraUBO cam{};
            cam.view     = view;
            cam.proj     = proj;
            cam.viewProj = proj * view;

            camBuffer.Write(&cam, sizeof(cam), 0);

            if (renderer_.BeginFrame()) {
                renderer_.DrawMesh(triangle, model);
                ImGui::ShowDemoWindow();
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
