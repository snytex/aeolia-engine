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
#include <Core/Window.h>

int main(int argc, char** argv) {
    vaeron::logger::Init();

    vaeron::core::Window window{1920, 1080, "Vaeron Sandbox"};

    auto                       extensions = vaeron::core::Window::RequiredVulkanExtensions();
    vaeron::gfx::VkContextDesc ctxDesc    = {.instanceExtensions = extensions, .createSurface = [&](VkInstance i) {
                                              return window.CreateSurface(i);
                                             }};

    vaeron::gfx::VkContext ctx(ctxDesc);

    vaeron::gfx::SwapchainDesc swapchainDesc;
    vaeron::gfx::Swapchain     swapchain(ctx, swapchainDesc);

    vaeron::gfx::GraphicsPipelineDesc pipelineDesc;
    pipelineDesc.vertShader = "/home/snytex/Projects/vaeron-engine/build/release/shaders/Main.vert.spv";
    pipelineDesc.fragShader = "/home/snytex/Projects/vaeron-engine/build/release/shaders/Main.frag.spv";

    vaeron::gfx::Pipeline pipeline(ctx, pipelineDesc);

    return 0;
}
