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
#include "Gfx/ShaderRegistry.h"

#include <string>
#include <string_view>
#include <vector>
#include <optional>

namespace vaeron::gfx
{
  class Pipeline
  {
  public:
    explicit Pipeline(VkPipeline rawHandle, VkDevice device);
    virtual ~Pipeline();

    Pipeline(const Pipeline&) noexcept = delete;
    Pipeline& operator=(const Pipeline&) noexcept = delete;

    Pipeline(Pipeline&& other) noexcept;
    Pipeline& operator=(Pipeline&& other) noexcept;

    [[nodiscard]] VkPipeline GetHandle() const noexcept { return m_handle; }
    void Bind(VkCommandBuffer cmd);

  private:
    VkPipeline m_handle = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
  };

  struct GraphicsPipelineConfig
  {
    uint32_t vertexShaderId = 0;
    uint32_t fragmentShaderId = 0;

    // Render targets
    VkFormat colorAttachmentFormat = VK_FORMAT_B8G8R8A8_SRGB;
    VkFormat depthAttachmentFormat = VK_FORMAT_UNDEFINED;

    // State switches
    VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkCullModeFlagBits cullMode = VK_CULL_MODE_BACK_BIT;
    VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;

    // Toggles
    VkBool32 depthTestEnable = true;
    VkBool32 depthWriteEnable = true;
    VkBool32 blendEnable = false;

    // Layout

    bool operator==(const GraphicsPipelineConfig&) const = default;
  };

  class PipelineFactory
  {
  public:
    PipelineFactory(VkDevice device, ShaderRegistry& shaderRegistry);
    virtual ~PipelineFactory() = default;

    Pipeline CreateGraphicsPipeline(const GraphicsPipelineConfig& config);

  private:
    VkDevice m_device;
    ShaderRegistry& m_shaderRegistry;
  };
} // namespace vaeron::gfx
