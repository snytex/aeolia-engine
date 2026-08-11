/**
 * @file Pipeline.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#ifndef GFX_PIPELINE_H
#define GFX_PIPELINE_H

#include "gfx/VulkanContext.h"
#include <sn/core/types.hpp>
#include <string>
#include <vector>

namespace gfx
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
  auto operator=(const Pipeline&) -> Pipeline& = delete;

  [[nodiscard]] auto getPipeline() const -> VkPipeline { return pipeline_; }
  [[nodiscard]] auto getLayout() const -> VkPipelineLayout { return pipelineLayout_; }

private:
  auto createPipeline(const PipelineConfig& config) -> void;

  VkPipeline pipeline_ = VK_NULL_HANDLE;
  VkPipelineLayout pipelineLayout_ = VK_NULL_HANDLE;
};

} // namespace gfx

#endif
