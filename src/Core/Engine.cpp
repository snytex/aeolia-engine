/*
 * @file Engine.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Engine.h>

namespace vaeron {
    Engine::Engine(const EngineDesc& desc) :
        window_        (desc.windowWidth, desc.windowHeight, desc.applicationName),
        ctx_           (MakeContextDesc(desc, window_)),
        shaderRegistry_(ctx_),
        renderer_      (window_, ctx_) {}

    Engine::~Engine() {}

    void Engine::Run() {
        while (!window_.ShouldClose()) {
            window_.PollEvents();

            if (renderer_.BeginFrame()) {
                renderer_.EndFrame();
            }
        }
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
} // namespace vaeron
