#pragma once

#include <vulkan/vulkan.h>

struct Frame
{
  VkCommandPool commandPool;
  VkCommandBuffer commandBuffer;
  VkSemaphore imageAvailable;
  VkFence inFlight;

  void Init();
};
