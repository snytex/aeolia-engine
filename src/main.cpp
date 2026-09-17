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

  VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  poolInfo.queueFamilyIndex = context.GetGraphicsFamily();

  VkCommandPool commandPool;
  VK_CHECK(vkCreateCommandPool(context.GetDevice(), &poolInfo, nullptr,
                               &commandPool));

  VkCommandBufferAllocateInfo allocInfo{
      VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  allocInfo.commandPool = commandPool;
  allocInfo.commandBufferCount = 1;

  std::vector<VkCommandBuffer> commandBuffers(1);

  VK_CHECK(vkAllocateCommandBuffers(context.GetDevice(), &allocInfo,
                                    commandBuffers.data()));

  VkDevice device = context.GetDevice();
  VkCommandBuffer cmd = commandBuffers[0];

  VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
  fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
  VkFence inFlight;
  VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &inFlight));

  VkSemaphoreCreateInfo semInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  VkSemaphore imageAvailable;
  VK_CHECK(vkCreateSemaphore(device, &semInfo, nullptr, &imageAvailable));

  /*
   * RENDER LOOP
   *
   * SET UP FOR PRESENTATION
   */

  while (!window.ShouldClose())
  {
    window.PollEvents();

    // 1. wait for last frame
    vkWaitForFences(device, 1, &inFlight, VK_TRUE, UINT64_MAX);
    vkResetFences(device, 1, &inFlight);

    // 2. get image index
    uint32_t imageIndex;
    vkAcquireNextImageKHR(device, swapchain.GetSwapchain(), UINT64_MAX,
                          imageAvailable, nullptr, &imageIndex);

    VkImage image = swapchain.GetImage(imageIndex);

    // 3. record
    vkResetCommandBuffer(cmd, 0);
    VkCommandBufferBeginInfo beginInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    VK_CHECK(vkBeginCommandBuffer(cmd, &beginInfo));

    auto transition = [&](VkImageLayout from, VkImageLayout to,
                          VkAccessFlags srcAccess, VkAccessFlags dstAccess,
                          VkPipelineStageFlags srcStage,
                          VkPipelineStageFlags dstStage)
    {
      VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
      b.oldLayout = from;
      b.newLayout = to;
      b.srcAccessMask = srcAccess;
      b.dstAccessMask = dstAccess;
      b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      b.image = image;
      b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr,
                           1, &b);
    };

    transition(
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);

    VkRenderingAttachmentInfo color{
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    color.imageView = swapchain.GetImageView(imageIndex);
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};

    VkRenderingInfo renderingInfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    renderingInfo.renderArea = {{0, 0}, swapchain.GetExtent()};
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &color;

    vkCmdBeginRendering(cmd, &renderingInfo);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      pipeline.GetGraphicsPipeline());

    VkRect2D scissor = {{0, 0}, swapchain.GetExtent()};
    VkViewport viewport = {0.0f,
                           0.0f,
                           static_cast<float>(swapchain.GetExtent().width),
                           static_cast<float>(swapchain.GetExtent().height),
                           0.0f,
                           1.0f};
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdDraw(cmd, 3, 1, 0, 0);

    transition(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
               VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
               VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0,
               VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
               VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);

    VK_CHECK(vkEndCommandBuffer(cmd));

    VkSemaphore renderFinished = swapchain.GetRenderFinished(imageIndex);
    VkPipelineStageFlags waitStage =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &imageAvailable;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &renderFinished;
    VK_CHECK(vkQueueSubmit(context.GetGraphicsQueue(), 1, &submit, inFlight));

    // 5. present
    VkSwapchainKHR sc = swapchain.GetSwapchain();
    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &renderFinished;
    present.swapchainCount = 1;
    present.pSwapchains = &sc;
    present.pImageIndices = &imageIndex;
    vkQueuePresentKHR(context.GetPresentQueue(), &present);
  }

  vkDeviceWaitIdle(device);
  return 0;
}
