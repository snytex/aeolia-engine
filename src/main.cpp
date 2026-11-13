/*
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>

#include <Gfx/VulkanContext.h>
#include <Gfx/Mesh.h>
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

    vaeron::gfx::Mesh mesh(ctx);

    vaeron::renderer::Renderer renderer(window, ctx);

    while (!window.ShouldClose()) {
        float     aspect = renderer.Aspect();
        glm::mat4 model(1.0f);
        glm::mat4 projection = glm::ortho(-aspect, aspect, -1.0f, 1.0f);

        float time = static_cast<float>(glfwGetTime());
        model      = glm::rotate(model, glm::radians(100.0f * time), glm::vec3(0.0f, 0.0f, 1.0f));

        glm::mat4 mp = projection * model;

        vaeron::core::Window::PollEvents();
        if (renderer.BeginFrame()) {
            renderer.DrawTestTriangle(mp);
            renderer.EndFrame();
        }
    }

    return 0;
}
