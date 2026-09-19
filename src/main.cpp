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

#include "Core/VulkanCheck.h"
#include <array>
#include <iostream>

#include <imgui.h>
#include <imgui_impl_vulkan.h>
#include <imgui_impl_glfw.h>

struct Frame
{
  VkCommandPool commandPool;
  VkCommandBuffer commandBuffer;
  VkFence inFlight;
  VkSemaphore imageAvailable;
};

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

  Window window(900, 600, "Window");
  VkContext context(window);
  Swapchain swapchain(window, context, swapchainConfig);
  Pipeline pipeline(context, swapchain, pipelineConfig);
  Renderer renderer(context, swapchain, pipeline);

  VkDevice device = context.GetDevice();

  while (!window.ShouldClose())
  {
    window.PollEvents();
    renderer.Run();
  }
  vkDeviceWaitIdle(device);
  return 0;
}
