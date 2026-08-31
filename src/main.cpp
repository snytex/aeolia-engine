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

  struct Frame
  {
    VkCommandPool commandPool;
    VkCommandBuffer commandBuffer;
    VkSemaphore imageAvailable;
    VkFence inFlight;

    void Init()
    {
    }
  };

  constexpr uint32_t kFramesInFlight = 2;
  VkDevice device = context.GetDevice();

  std::array<VkCommandPool, kFramesInFlight> pools{};
  std::array<VkCommandBuffer, kFramesInFlight> cmds{};
  std::array<VkSemaphore, kFramesInFlight> imageAvailable{};
  std::array<VkFence, kFramesInFlight> inFlight;

  VkSemaphoreCreateInfo semInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
  fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

  for (uint32_t i = 0; i < kFramesInFlight; ++i)
  {
    VkCommandPoolCreateInfo poolInfo{
        VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    poolInfo.queueFamilyIndex = context.GetFamilies()[GRAPHICS_FAMILY];
    VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &pools[i]));

    VkCommandBufferAllocateInfo allocInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocInfo.commandPool = pools[i];
    allocInfo.commandBufferCount = 1;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    VK_CHECK(vkAllocateCommandBuffers(device, &allocInfo, &cmds[i]));

    vkCreateSemaphore(device, &semInfo, nullptr, &imageAvailable[i]);
    vkCreateFence(device, &fenceInfo, nullptr, &inFlight[i]);
  }

  // window.Run();

  return 0;
}
