/**
 * @file Pipeline.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#pragma once

#include "gfx/VulkanContext.h"
#include <string>
#include <vector>

namespace vaeron::gfx
{

struct PipelineConfig
{
  std::string vertexShaderPath;
  std::string fragmentShaderPath;

  VkExtent2D extent;
  VkFormat colorAttachmentFormat;
};

class Pipeline
{
public:
  Pipeline(VkContext& context, const PipelineConfig& config);
  ~Pipeline();

  Pipeline(const Pipeline&) = delete;
  Pipeline& operator=(const Pipeline&) = delete;

  [[nodiscard]] VkPipeline Get() const { return m_pipeline; }
  [[nodiscard]] VkPipelineLayout GetLayout() const { return m_pipelineLayout; }

private:
  void CreatePipeline(const PipelineConfig& config);

  VkPipeline m_pipeline = VK_NULL_HANDLE;
  VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
};

} // namespace gfx
