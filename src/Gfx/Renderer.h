/**
 * @file Renderer.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "VulkanContext.h"
#include "Swapchain.h"
#include "Pipeline.h"

#include <vector>

#pragma once

namespace
{
  struct Frame
  {
    VkCommandPool commandPool;
    VkCommandBuffer commandBuffer;
    VkFence inFlight;
    VkSemaphore imageAvailable;

    explicit Frame(vaeron::gfx::VkContext& context);
  };
} // namespace

namespace vaeron::gfx
{
  class Renderer
  {
  public:
    explicit Renderer(VkContext& context, Swapchain& swapchain,
                      Pipeline& pipeline, PipelineConfig& pipelineConfig);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    [[nodiscard]] VkCommandPool GetActiveCommandPool() const noexcept
    {
      return m_frames[m_frameIndex].commandPool;
    }
    [[nodiscard]] VkCommandBuffer GetActiveCommandBuffer() const noexcept
    {
      return m_frames[m_frameIndex].commandBuffer;
    }

    void Run();

  private:
    void RenderFrame();
    void PresentFrame();

    VkContext& m_context;
    Swapchain& m_swapchain;
    PipelineConfig& m_pipelineConfig;
    Pipeline& m_pipeline;

    int m_frameIndex = 0;
    uint32_t m_imageIndex = 0;
    std::vector<Frame> m_frames;
  };
} // namespace vaeron::gfx
