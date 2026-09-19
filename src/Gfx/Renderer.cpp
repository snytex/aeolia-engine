/**
 * @file Renderer.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Renderer.h"
#include "Core/VulkanCheck.h"
#include "Utils/Logger.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

extern constexpr int kMaxFramesInFlight = 2;
static int framePassIndex = 0;

namespace
{
  // struct PushConstants
  // {
  //   glm::mat4 model;
  // };
  //
  // VkPushConstantRange range{.stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
  //                           .offset = 0,
  //                           .size = sizeof(PushConstants)};

  Frame::Frame(vaeron::gfx::VkContext& context)
  {
    VkDevice device = context.GetDevice();

    vaeron::logger::Get("Renderer")->info("=== PASS {} ===", framePassIndex);

    VkCommandPoolCreateInfo poolInfo{
        VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.queueFamilyIndex = context.GetGraphicsFamily();
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

    VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool));
    vaeron::logger::Get("Renderer")
        ->info("[{}] Command pool created at {}", framePassIndex,
               fmt::ptr(commandPool));

    VkCommandBufferAllocateInfo allocateInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocateInfo.commandPool = commandPool;
    allocateInfo.commandBufferCount = 1;

    VK_CHECK(vkAllocateCommandBuffers(device, &allocateInfo, &commandBuffer));
    vaeron::logger::Get("Renderer")
        ->info("[{}] Command buffer allocated at {}", framePassIndex,
               fmt::ptr(commandBuffer));

    VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &inFlight));
    vaeron::logger::Get("Renderer")
        ->info("[{}] Fence created at {}", framePassIndex, fmt::ptr(inFlight));

    VkSemaphoreCreateInfo semaphoreInfo{
        VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};

    VK_CHECK(
        vkCreateSemaphore(device, &semaphoreInfo, nullptr, &imageAvailable));
    vaeron::logger::Get("Renderer")
        ->info("[{}] Semaphore created at {}", framePassIndex,
               fmt::ptr(imageAvailable));

    ++framePassIndex;
  }
} // namespace

namespace vaeron::gfx
{
  Renderer::Renderer(VkContext& context, Swapchain& swapchain,
                     Pipeline& pipeline, PipelineConfig& pipelineConfig)
      : m_context(context), m_swapchain(swapchain), m_pipeline(pipeline),
        m_pipelineConfig(pipelineConfig)
  {
    m_frames.reserve(kMaxFramesInFlight);

    for (int i = 0; i < kMaxFramesInFlight; ++i)
    {
      m_frames.emplace_back(m_context);
    }
  }

  Renderer::~Renderer()
  {
  }

  void Renderer::Run()
  {
    RenderFrame();
    PresentFrame();
  }

  void Renderer::RenderFrame()
  {
    // m_pipelineConfig.pushConstants.push_back(range);
    //
    // PushConstants pc{
    //     .model = glm::translate(glm::mat4(1.0f), glm::vec3{5.0f, 0.0f,
    //     0.0f})};

    VkDevice device = m_context.GetDevice();
    VkSwapchainKHR swapchain = m_swapchain.GetSwapchain();

    VkCommandPool cmdPool = m_frames[m_frameIndex].commandPool;
    VkCommandBuffer cmdBuffer = m_frames[m_frameIndex].commandBuffer;
    VkFence inFlight = m_frames[m_frameIndex].inFlight;
    VkSemaphore imageAvailable = m_frames[m_frameIndex].imageAvailable;

    vkWaitForFences(device, 1, &inFlight, VK_TRUE, UINT64_MAX);
    vkResetFences(device, 1, &inFlight);

    VkResult r =
        vkAcquireNextImageKHR(device, m_swapchain.GetSwapchain(), UINT64_MAX,
                              imageAvailable, VK_NULL_HANDLE, &m_imageIndex);

    if (r == VK_ERROR_OUT_OF_DATE_KHR)
    {
      m_swapchain.Recreate();
    }

    VkImage image = m_swapchain.GetImage(m_imageIndex);

    // 3. record
    vkResetCommandBuffer(cmdBuffer, 0);
    VkCommandBufferBeginInfo beginInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    VK_CHECK(vkBeginCommandBuffer(cmdBuffer, &beginInfo));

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

      vkCmdPipelineBarrier2(cmdBuffer, &depInfo);
    };

    transition(VK_IMAGE_LAYOUT_UNDEFINED,
               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0,
               VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
               VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
               VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);

    VkRenderingAttachmentInfo colorInfo{
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colorInfo.imageView = m_swapchain.GetImageView(m_imageIndex);
    colorInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorInfo.clearValue = {{0.0, 0.0, 0.0, 1.0}};

    VkRenderingInfo renderInfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    renderInfo.layerCount = 1;
    renderInfo.renderArea = {{0, 0}, m_swapchain.GetExtent()};
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments = &colorInfo;

    vkCmdBeginRendering(cmdBuffer, &renderInfo);
    vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      m_pipeline.GetGraphicsPipeline());

    // vkCmdPushConstants(cmdBuffer, m_pipeline.GetLayout(),
    //                    VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstants),
    //                    &pc);

    VkExtent2D extent = m_swapchain.GetExtent();
    VkRect2D scissor = {{0, 0}, extent};
    VkViewport viewport = {0.0f,
                           0.0f,
                           static_cast<float>(extent.width),
                           static_cast<float>(extent.height),
                           0.0,
                           1.0};

    vkCmdSetScissor(cmdBuffer, 0, 1, &scissor);
    vkCmdSetViewport(cmdBuffer, 0, 1, &viewport);

    vkCmdDraw(cmdBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(cmdBuffer);

    transition(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
               VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
               VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, 0,
               VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
               VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT);

    vkEndCommandBuffer(cmdBuffer);
  }

  void Renderer::PresentFrame()
  {
    VkSwapchainKHR swapchain = m_swapchain.GetSwapchain();
    VkSemaphore renderFinished = m_swapchain.GetRenderFinished(m_imageIndex);

    VkSemaphoreSubmitInfo waitInfo{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    waitInfo.semaphore = m_frames[m_frameIndex].imageAvailable;
    waitInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSemaphoreSubmitInfo signalInfo{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    signalInfo.semaphore = renderFinished;
    signalInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkCommandBufferSubmitInfo cmdInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    cmdInfo.commandBuffer = m_frames[m_frameIndex].commandBuffer;

    VkSubmitInfo2 submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    submitInfo.commandBufferInfoCount = 1;
    submitInfo.pCommandBufferInfos = &cmdInfo;
    submitInfo.waitSemaphoreInfoCount = 1;
    submitInfo.pWaitSemaphoreInfos = &waitInfo;
    submitInfo.signalSemaphoreInfoCount = 1;
    submitInfo.pSignalSemaphoreInfos = &signalInfo;
    VK_CHECK(vkQueueSubmit2(m_context.GetGraphicsQueue(), 1, &submitInfo,
                            m_frames[m_frameIndex].inFlight));

    VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderFinished;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain;
    presentInfo.pImageIndices = &m_imageIndex;

    VkResult r = vkQueuePresentKHR(m_context.GetPresentQueue(), &presentInfo);

    m_frameIndex = (m_frameIndex + 1) % kMaxFramesInFlight;
  }
}; // namespace vaeron::gfx
