/**
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Core/Application.h"
#include "Utils/Logger.h"

int main(int argc, char** argv)
{
  spdlog::info("Hello from Vaeron Engine");

  const SwapchainConfig swapchainConfig = {};

  ShaderModuleInfo vs = {.path = "./shaders/Main.vert.spv",
                         .stage = VK_SHADER_STAGE_VERTEX_BIT};

  ShaderModuleInfo fs = {.path = "./shaders/Main.frag.spv",
                         .stage = VK_SHADER_STAGE_FRAGMENT_BIT};

  PipelineConfig pipelineConfig = {.shaders =
                                       std::vector<ShaderModuleInfo>{vs, fs}};

  spdlog::info("BEFORE WINDOW");
  Window window(900, 600, "Window");

  window.Run();

  spdlog::info("BEFORE CONTEXT");
  VkContext context(window);

  spdlog::info("BEFORE SWAPCHAIN");
  Swapchain swapchain(window, context, swapchainConfig);

  spdlog::info("BEFORE PIPELINE");
  Pipeline pipeline(context, swapchain, pipelineConfig);

  spdlog::info("BEFORE RUN");

  return 0;
}
