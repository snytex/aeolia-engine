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

extern constexpr int kMaxFramesInFlight = 2;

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

  std::vector<Frame> frames(kMaxFramesInFlight);
  int frameIndex = 0;

  VkDevice vkDevice = context.GetDevice();
  VkSwapchainKHR vkSwapchain = swapchain.GetSwapchain();
  // VkCommandBuffer cmd = commandBuffers[0];
  //
  // VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
  // fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
  // VkFence inFlight;
  // VK_CHECK(vkCreateFence(vkDevice, &fenceInfo, nullptr, &inFlight));
  //
  // VkSemaphoreCreateInfo semInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  // VkSemaphore imageAvailable;
  // VK_CHECK(vkCreateSemaphore(vkDevice, &semInfo, nullptr, &imageAvailable));

  /*
   * RENDER LOOP
   *
   * SET UP FOR PRESENTATION
   */

  for (int i = 0; i < kMaxFramesInFlight; ++i)
  {
    spdlog::info("=== PASS {} ===", i);
    VkCommandPoolCreateInfo poolInfo{
        VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = context.GetGraphicsFamily();

    VK_CHECK(vkCreateCommandPool(vkDevice, &poolInfo, nullptr,
                                 &frames[i].commandPool));

    spdlog::info("[{}] Command pool created at {}", i,
                 fmt::ptr(frames[i].commandPool));

    VkCommandBufferAllocateInfo allocateInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocateInfo.commandPool = frames[i].commandPool;
    allocateInfo.commandBufferCount = 1;

    VK_CHECK(vkAllocateCommandBuffers(vkDevice, &allocateInfo,
                                      &frames[i].commandBuffer));

    spdlog::info("[{}] Command buffer created at {}", i,
                 fmt::ptr(frames[i].commandBuffer));

    VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    VK_CHECK(vkCreateFence(vkDevice, &fenceInfo, nullptr, &frames[i].inFlight));

    spdlog::info("[{}] Fence created at {}", i, fmt::ptr(frames[i].inFlight));

    VkSemaphoreCreateInfo semaphoreInfo{
        VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};

    VK_CHECK(vkCreateSemaphore(vkDevice, &semaphoreInfo, nullptr,
                               &frames[i].imageAvailable));

    spdlog::info("[{}] Semaphore created at {}", i,
                 fmt::ptr(frames[i].imageAvailable));
  }

  while (!window.ShouldClose())
  {
    // ++frameIndex;
    // std::cout << "Frame Index: " << frameIndex << std::endl;
    window.PollEvents();

    VkFence inFlight = frames[frameIndex].inFlight;
    VkSemaphore imageAvailable = frames[frameIndex].imageAvailable;
    VkCommandBuffer cmd = frames[frameIndex].commandBuffer;
    VkCommandPool cmdPool = frames[frameIndex].commandPool;

    // 1. wait for last frame
    vkWaitForFences(vkDevice, 1, &inFlight, VK_TRUE, UINT64_MAX);
    vkResetFences(vkDevice, 1, &inFlight);

    // 2. get image data
    uint32_t imageIndex;
    VkResult r =
        vkAcquireNextImageKHR(vkDevice, swapchain.GetSwapchain(), UINT64_MAX,
                              imageAvailable, VK_NULL_HANDLE, &imageIndex);

    if (r == VK_ERROR_OUT_OF_DATE_KHR)
    {
      // recreate swapchain
      continue;
    }

    VkImage image = swapchain.GetImage(imageIndex);

    // 3. record
    vkResetCommandBuffer(cmd, 0);
    VkCommandBufferBeginInfo beginInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    VK_CHECK(vkBeginCommandBuffer(cmd, &beginInfo));

    auto transition = [&](VkImageLayout from, VkImageLayout to,
                          VkAccessFlags2 srcAccess, VkAccessFlags2 dstAccess,
                          VkPipelineStageFlags2 srcStage,
                          VkPipelineStageFlags2 dstStage)
    {
      VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
      b.image = image;
      b.oldLayout = from;
      b.newLayout = to;
      b.srcAccessMask = srcAccess;
      b.dstAccessMask = dstAccess;
      b.srcStageMask = srcStage;
      b.dstStageMask = dstStage;
      b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

      VkDependencyInfo depInfo{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
      depInfo.dependencyFlags = 0;
      depInfo.imageMemoryBarrierCount = 1;
      depInfo.pImageMemoryBarriers = &b;

      vkCmdPipelineBarrier2(cmd, &depInfo);
    };

    transition(VK_IMAGE_LAYOUT_UNDEFINED,
               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0,
               VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
               VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
               VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);

    VkRenderingAttachmentInfo colorInfo{
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colorInfo.imageView = swapchain.GetImageView(imageIndex);
    colorInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorInfo.clearValue = {{0.0, 0.0, 0.0, 1.0}};

    VkRenderingInfo renderInfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    renderInfo.layerCount = 1;
    renderInfo.renderArea = {{0, 0}, swapchain.GetExtent()};
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments = &colorInfo;

    vkCmdBeginRendering(cmd, &renderInfo);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      pipeline.GetGraphicsPipeline());

    VkExtent2D extent = swapchain.GetExtent();
    VkRect2D scissor = {{0, 0}, extent};
    VkViewport viewport = {0.0f,
                           0.0f,
                           static_cast<float>(extent.width),
                           static_cast<float>(extent.height),
                           0.0,
                           1.0};

    vkCmdSetScissor(cmd, 0, 1, &scissor);
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdDraw(cmd, 3, 1, 0, 0);

    vkCmdEndRendering(cmd);

    transition(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
               VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
               VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, 0,
               VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
               VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT);

    vkEndCommandBuffer(cmd);

    VkSemaphore renderFinished = swapchain.GetRenderFinished(imageIndex);

    VkSemaphoreSubmitInfo waitInfo{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    waitInfo.semaphore = imageAvailable;
    waitInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSemaphoreSubmitInfo signalInfo{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    signalInfo.semaphore = renderFinished;
    signalInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkCommandBufferSubmitInfo cmdInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    cmdInfo.commandBuffer = cmd;

    VkSubmitInfo2 submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    submitInfo.commandBufferInfoCount = 1;
    submitInfo.pCommandBufferInfos = &cmdInfo;
    submitInfo.waitSemaphoreInfoCount = 1;
    submitInfo.pWaitSemaphoreInfos = &waitInfo;
    submitInfo.signalSemaphoreInfoCount = 1;
    submitInfo.pSignalSemaphoreInfos = &signalInfo;
    VK_CHECK(
        vkQueueSubmit2(context.GetGraphicsQueue(), 1, &submitInfo, inFlight));

    VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderFinished;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &vkSwapchain;
    presentInfo.pImageIndices = &imageIndex;

    r = vkQueuePresentKHR(context.GetPresentQueue(), &presentInfo);

    frameIndex = frameIndex % kMaxFramesInFlight;
  }

  vkDeviceWaitIdle(vkDevice);
  return 0;
}
