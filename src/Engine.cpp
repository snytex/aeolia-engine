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
#include <Assets/MeshLoader.h>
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

        gfx::Texture t(ctx_, std::filesystem::path(AEOLIA_ASSET_DIR) / "textures/bean.jpg");

        services::DiscordPresence discord(1582895655427506319);
        discord.SetActivity("doing absolutely nothing", "placeholder text! im lazy");

        editor::MeshLoader loader;
        gfx::MeshDesc      carDesc =
            loader.LoadGlb(std::filesystem::path(AEOLIA_ASSET_DIR) / "models/MultiPrimitiveTest.gltf");

        gfx::Mesh car(ctx_, carDesc);

        logger::Get(logger::Channel::Engine).info("Ready in {:.0f}ms", clock_.Tick() * 1000.0f);

        // model matrices
        glm::mat4 carMat(1.0f);
        carMat = glm::translate(carMat, glm::vec3(0.0f, 10.0f, 0.0f));

        while (!window_.ShouldClose()) {
            float delta = clock_.Tick();
            input_.Update();
            window_.PollEvents();
            discord.Update();
            cameraController_.Update(window_.Handle(), input_, camera_, delta);

            if (renderer_.BeginFrame(camera_)) {
                ImGui::ShowDemoWindow();

                renderer_.DrawGrid();
                renderer_.DrawMesh(car, carMat);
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
