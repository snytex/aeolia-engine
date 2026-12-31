/*
 * @file Engine.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Window.h>
#include <Core/Input/InputManager.h>
#include <Core/Clock.h>
#include <Gfx/Core/VulkanContext.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <Renderer/Renderer.h>
#include <Scene/SceneManager.h>
#include <Scene/Camera.h>
#include <Scene/CameraController.h>
#include <volk.h>
#include <string>
#include <chrono>

namespace aeo {
    struct EngineDesc {
        uint32_t           windowWidth  = 0;
        uint32_t           windowHeight = 0;
        const std::string& applicationName;
        const uint32_t     applicationVersion = 0;
    };

    class Engine {
    public:
        explicit Engine(const EngineDesc& desc);
        ~Engine();

        Engine(const Engine&)                = delete;
        Engine& operator=(const Engine&)     = delete;
        Engine(Engine&&) noexcept            = delete;
        Engine& operator=(Engine&&) noexcept = delete;

        void Run();

    private:
        static gfx::VkContextDesc MakeContextDesc(const EngineDesc& desc, core::Window& window);
        void                      WaitIdle();

        core::Clock             clock_;
        core::Window            window_;
        core::InputManager      input_;
        gfx::VkContext          ctx_;
        gfx::ShaderRegistry     shaderRegistry_;
        renderer::Renderer      renderer_;
        scene::Camera           camera_;
        scene::CameraController cameraController_;
        scene::SceneManager     scenes_;
    };
} // namespace aeo
