/*
 * @file Engine.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once
#define VK_NO_PROTOTYPES

#include <Core/Window.h>
#include <Gfx/Core/VulkanContext.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <Renderer/Renderer.h>
#include <volk.h>
#include <string>

namespace vaeron {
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

        core::Window        window_;
        gfx::VkContext      ctx_;
        gfx::ShaderRegistry shaderRegistry_;
        renderer::Renderer  renderer_;
    };
} // namespace vaeron
