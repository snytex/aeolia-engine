/*
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>
#include <Gfx/Core/VulkanContext.h>
#include <Gfx/Resources/Buffer.h>
#include <Gfx/Resources/Mesh.h>
#include <Gfx/Resources/Image.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <Renderer/Renderer.h>
#include <Core/Window.h>
#include <glm/mat4x4.hpp>
#include <File/File.h>
#include <sstream>

using namespace vaeron;

int main(int argc, char** argv) {
    logger::Init();

    core::Window window{1920, 1080, "Vaeron Sandbox"};

    auto               extensions = core::Window::RequiredVulkanExtensions();
    gfx::VkContextDesc ctxDesc    = {.instanceExtensions = extensions, .createSurface = [&](VkInstance i) {
                                      return window.CreateSurface(i);
                                     }};

    gfx::VkContext ctx(ctxDesc);

    gfx::ShaderRegistry registry(ctx);

    const std::vector<gfx::Vertex> vertices = {
        {{0.0f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
        {{-0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}},
    };

    const std::vector<uint32_t> indices = {0, 1, 2};

    gfx::Mesh m(ctx, vertices, indices);

    renderer::Renderer renderer(window, ctx);

    gfx::Image image(
        ctx,
        renderer.Extent(),
        ctx.DepthFormat(),
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        VK_IMAGE_ASPECT_DEPTH_BIT
    );

    while (!window.ShouldClose()) {
        float     aspect = renderer.Aspect();
        glm::mat4 model(1.0f);
        glm::mat4 projection = glm::ortho(-aspect, aspect, -1.0f, 1.0f);

        float time = static_cast<float>(glfwGetTime());
        // model      = glm::rotate(model, glm::radians(100.0f * time), glm::vec3(0.0f, 0.0f, 0.0f));

        glm::mat4 mp = projection * model;

        core::Window::PollEvents();
        if (renderer.BeginFrame()) {
            renderer.DrawMesh(m, mp);
            renderer.EndFrame();
        }
    }

    return 0;
}
