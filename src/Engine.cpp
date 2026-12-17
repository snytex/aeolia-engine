/*
 * @file Engine.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Engine.h>

#include <Gfx/Core/Sync.h>
#include <Gfx/Resources/Texture.h>
#include <Gfx/Core/Immediate.h>
#include <Editor/MeshLoader.h>
#include <Services/DiscordPresence.h>

namespace aeo {
    Engine::Engine(const EngineDesc& desc) :
        window_        (desc.windowWidth, desc.windowHeight, desc.applicationName),
        input_         (window_.Handle()),
        ctx_           (MakeContextDesc(desc, window_)),
        shaderRegistry_(ctx_),
        renderer_      (window_, ctx_, shaderRegistry_) {}

    Engine::~Engine() {}

    void Engine::Run() {
        window_.SetInputManager(&input_);
        glfwSetInputMode(window_.Handle(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        services::DiscordPresence discord(1582895655427506319);
        discord.SetActivity("doing absolutely nothing", "placeholder text! im lazy");

        editor::MeshLoader loader;
        gfx::MeshDesc      cubeDesc = loader.LoadFile("/home/snytex/Projects/aeolia-engine/assets/models/quad.obj");
        gfx::Mesh          cube(ctx_, cubeDesc);
        gfx::MeshDesc      lucyDesc = loader.LoadFile("/home/snytex/Projects/aeolia-engine/assets/models/lucy.obj");
        gfx::Mesh          lucy(ctx_, lucyDesc);

        glm::mat4 lucyMat = glm::mat4(1.0f);
        glm::mat4 cubeMat = glm::mat4(1.0f);

        lucyMat = glm::translate(lucyMat, glm::vec3(0.0f, 10.0f, 0.0f));

        logger::Get(logger::Channel::Engine).info("Ready in {:.0f}ms", clock_.Tick() * 1000.0f);

        while (!window_.ShouldClose()) {
            float delta = clock_.Tick();
            input_.Update();
            window_.PollEvents();
            discord.Update();
            cameraController_.Update(window_.Handle(), input_, camera_, delta);

            if (renderer_.BeginFrame(camera_)) {
                ImGui::ShowDemoWindow();
                cubeMat = glm::rotate(cubeMat, glm::radians(20.0f * delta), glm::vec3(0.0f, 1.0f, 0.0f));

                renderer_.DrawGrid();
                renderer_.DrawMesh(lucy, cubeMat);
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
} // namespace aeo
