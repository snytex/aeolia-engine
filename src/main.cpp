/**
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>

#include <Gfx/Pipeline.h>
#include <Gfx/Swapchain.h>
#include <Gfx/VulkanContext.h>
#include <Renderer/Renderer.h>
#include <Core/Window.h>
#include <glm/mat4x4.hpp>

int main(int argc, char** argv) {
    vaeron::logger::Init();

    vaeron::core::Window window{1920, 1080, "Vaeron Sandbox"};

    auto                       extensions = vaeron::core::Window::RequiredVulkanExtensions();
    vaeron::gfx::VkContextDesc ctxDesc    = {.instanceExtensions = extensions, .createSurface = [&](VkInstance i) {
                                              return window.CreateSurface(i);
                                             }};

    vaeron::gfx::VkContext ctx(ctxDesc);

    glm::mat4 model(1.0f);

    vaeron::renderer::Renderer renderer(window, ctx);
    while (!glfwWindowShouldClose(window.Handle())) {
        glfwPollEvents();

        renderer.BeginFrame();
        renderer.DrawTestTriangle(model);
        renderer.EndFrame();
    }

    return 0;
}
