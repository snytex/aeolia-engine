/**
 * @file Pipeline.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Gfx/Pipeline.h"
#include "Core/VulkanCheck.h"

#include <fstream>
#include <stdexcept>
#include <glm/glm.hpp>

namespace vaeron::gfx
{
  Pipeline::Pipeline(VkContext& context, Swapchain& swapchain,
                     PipelineConfig& config)
      : m_context(context), m_swapchain(swapchain), m_config(config)
  {
    LoadShaderModules();
    CreatePipelineLayout();
    CreateGraphicsPipeline();
  }

  Pipeline::~Pipeline()
  {
  }

  // TODO (maybe): use something faster than std::fstream (os-dependent)
  void Pipeline::LoadShaderModules()
  {
    auto& shaders = m_config.shaders;

    for (auto& shader : shaders)
    {
      std::ifstream inFile(shader.path, std::ios::ate | std::ios::binary);

      if (!inFile.is_open())
        throw std::runtime_error("failed to open file: " + shader.path);

      size_t codeSize = static_cast<size_t>(inFile.tellg());

      shader.code.resize(codeSize);

      inFile.seekg(0);
      inFile.read(shader.code.data(), static_cast<std::streamsize>(codeSize));
    }
  }

  void Pipeline::CreatePipelineLayout()
  {
    VkPipelineLayoutCreateInfo ci{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    ci.setLayoutCount = static_cast<uint32_t>(m_config.setLayouts.size());
    ci.pSetLayouts = m_config.setLayouts.data();
    ci.pushConstantRangeCount =
        static_cast<uint32_t>(m_config.pushConstants.size());
    ci.pPushConstantRanges = m_config.pushConstants.data();
    VK_CHECK(vkCreatePipelineLayout(m_context.GetDevice(), &ci, nullptr,
                                    &m_pipelineLayout));
    vaeron::logger::Get("Vulkan")->info("Pipeline layout created at {}",
                                        fmt::ptr(m_pipelineLayout));
  }

  void Pipeline::CreateGraphicsPipeline()
  {
    for (auto& shader : m_config.shaders)
    {
      if (shader.code.empty())
      {
        vaeron::logger::Get("Vulkan")->info("Skipping empty shader: {}",
                                            shader.path);
        continue;
      }

      VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
      ci.codeSize = static_cast<uint32_t>(shader.code.size());
      ci.pCode = reinterpret_cast<uint32_t*>(shader.code.data());

      if (shader.stage & VK_SHADER_STAGE_VERTEX_BIT)
      {
        VK_CHECK(vkCreateShaderModule(m_context.GetDevice(), &ci, nullptr,
                                      &m_vertexShaderModule));
        vaeron::logger::Get("Vulkan")->info(
            "Vertex shader module created at {}",
            fmt::ptr(m_vertexShaderModule));
        continue;
      }
      else if (shader.stage & VK_SHADER_STAGE_FRAGMENT_BIT)
      {
        VK_CHECK(vkCreateShaderModule(m_context.GetDevice(), &ci, nullptr,
                                      &m_fragmentShaderModule));
        vaeron::logger::Get("Vulkan")->info(
            "Fragment shader module created at {}",
            fmt::ptr(m_fragmentShaderModule));
        continue;
        ;
      }
    }

    VkPipelineShaderStageCreateInfo shaderStages[2]{};

    shaderStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStages[0].flags = 0;
    shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    shaderStages[0].module = m_vertexShaderModule;
    shaderStages[0].pName = "main";
    shaderStages[0].pSpecializationInfo = nullptr;

    shaderStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStages[1].flags = 0;
    shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    shaderStages[1].module = m_fragmentShaderModule;
    shaderStages[1].pName = "main";
    shaderStages[1].pSpecializationInfo = nullptr;

    VkPipelineViewportStateCreateInfo vs{
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vs.viewportCount = 1;
    vs.scissorCount = 1;

    VkPipelineVertexInputStateCreateInfo vi{
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexAttributeDescriptionCount = 0;
    vi.vertexBindingDescriptionCount = 0;

    VkPipelineColorBlendAttachmentState blendAttachment;
    blendAttachment.blendEnable = VK_FALSE;
    blendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineInputAssemblyStateCreateInfo ia{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;

    VkPipelineColorBlendStateCreateInfo bs{
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    bs.attachmentCount = 1;
    bs.pAttachments = &blendAttachment;

    VkPipelineRasterizationStateCreateInfo rs{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rs.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo ss{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ss.depthTestEnable = VK_FALSE;
    ss.depthWriteEnable = VK_FALSE;
    ss.depthCompareOp = VK_COMPARE_OP_LESS;
    ss.maxDepthBounds = 1.0f;

    VkDynamicState dynamics[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                 VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo ds{
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    ds.dynamicStateCount = 2;
    ds.pDynamicStates = dynamics;

    const VkFormat format = m_swapchain.GetFormat();

    VkPipelineRenderingCreateInfo rendering{
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    rendering.colorAttachmentCount = 1;
    rendering.pColorAttachmentFormats = &format;
    rendering.depthAttachmentFormat = VK_FORMAT_UNDEFINED;

    VkGraphicsPipelineCreateInfo ci{
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    ci.pNext = &rendering;
    ci.pViewportState = &vs;
    ci.pVertexInputState = &vi;
    ci.pInputAssemblyState = &ia;
    ci.pColorBlendState = &bs;
    ci.pRasterizationState = &rs;
    ci.pMultisampleState = &ms;
    ci.pDepthStencilState = &ss;
    ci.pDynamicState = &ds;
    ci.renderPass = VK_NULL_HANDLE;
    ci.stageCount = 2;
    ci.pStages = shaderStages;
    ci.layout = m_pipelineLayout;

    VK_CHECK(vkCreateGraphicsPipelines(m_context.GetDevice(), VK_NULL_HANDLE, 1,
                                       &ci, nullptr, &m_pipeline));
    vaeron::logger::Get("Vulkan")->info("Graphics pipeline created at {}",
                                        fmt::ptr(m_pipeline));
  }

  void Pipeline::BuildPipeline()
  {
    switch (m_type)
    {
    case PipelineType::PIPELINE_TYPE_GRAPHICS:
      CreateGraphicsPipeline();
    }
  }

  void Pipeline::Cleanup()
  {
  }
} // namespace vaeron::gfx
