/**
 * @file Pipeline.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include "Gfx/VulkanContext.h"
#include "Gfx/Swapchain.h"

#include <string>
#include <vector>

namespace vaeron::gfx
{

  enum class PipelineType
  {
    PIPELINE_TYPE_GRAPHICS,
    PIPELINE_TYPE_COMPUTE,
    PIPELINE_TYPE_RAY_TRACING
  };

  struct ShaderModuleInfo
  {
    std::string path;
    VkShaderStageFlags stage;
    std::vector<char> code{};
  };

  struct PipelineConfig
  {
    std::vector<ShaderModuleInfo> shaders;
    std::vector<VkPushConstantRange> pushConstants;
    std::vector<VkDescriptorSetLayout> setLayouts;
  };

  class Pipeline
  {
  public:
    explicit Pipeline(VkContext& context, Swapchain& swapchain,
                      PipelineConfig& config);
    ~Pipeline();

    explicit Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    [[nodiscard]] VkPipeline GetGraphicsPipeline() const noexcept
    {
      return m_pipeline;
    }

    [[nodiscard]] VkPipelineLayout GetLayout() const noexcept
    {
      return m_pipelineLayout;
    }

    [[nodiscard]] VkRenderingInfo GetRenderingInfo() const noexcept
    {
    }

  private:
    void LoadShaderModules();
    void CreatePipelineLayout();
    void CreateGraphicsPipeline();
    void CreateComputePipeline();
    void CreateRayTracingPipeline();
    void BuildPipeline();
    void Cleanup();

    VkContext& m_context;
    Swapchain& m_swapchain;

    PipelineConfig m_config;
    PipelineType m_type;

    VkShaderModule m_vertexShaderModule;
    VkShaderModule m_fragmentShaderModule;

    VkPipeline m_pipeline = VK_NULL_HANDLE;
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
  };

} // namespace vaeron::gfx
