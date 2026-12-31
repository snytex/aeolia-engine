/**
 * @file Engine.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Engine.h>
#include <Gfx/Backend/Vulkan/Immediate.h>
#include <Editor/Panel.h>
#include <Services/DiscordPresence.h>

#include <Import/ModelLoader.h>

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

        #ifdef AEOLIA_DISCORD
        services::DiscordPresence discord(AEOLIA_DISCORD_APP_ID);
        discord.SetActivity("doing absolutely nothing", "placeholder text! im lazy");
        #endif

        // example for object loading (just here temporarily)
        // import::ModelLoader loader(ctx_);
        // scene::Model        myModel = loader.Load(std::filesystem::path(AEOLIA_ASSET_DIR) /
        // "models/<modelfilename>");

        scene::SceneID scene = scenes_.CreateScene("MainScene");
        scenes_.SetActiveScene(scene);

        scene::Scene& sceneInstance = scenes_.ActiveScene();

        logger::Get(logger::Channel::Engine).info("Ready in {:.0f}ms", clock_.Tick() * 1000.0f);
        while (!window_.ShouldClose()) {
            float delta = clock_.Tick();
            input_.Update();
            window_.PollEvents();

            #ifdef AEOLIA_DISCORD
            discord.Update();
            #endif

            cameraController_.Update(window_.Handle(), input_, camera_, delta);

            if (renderer_.BeginFrame(camera_)) {
                editor::ShowPanels();

                // draw the loaded model
                // renderer_.DrawModel(myModel);

                // hehe funny magic numbers in my code 🥶🥶🥶🥶🥶🥶🥶🥶🥶🥶
                // ( Shoutout to Pirate Software )
                // (no this is getting removed soon, im just ina rush)
                renderer_.RenderScene(sceneInstance);

                renderer_.DrawFullscreen((gfx::PipelineID)2);
                renderer_.DrawFullscreen((gfx::PipelineID)4);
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
