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

#ifdef __linux__

#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#endif

#include <stdexcept>
#include <glm/glm.hpp>

constexpr uint32_t kDynamicStateCount = 2;

namespace vaeron::gfx
{
  Pipeline::Pipeline(VkPipeline rawHandle, VkDevice device)
      : m_handle(rawHandle), m_device(device)
  {
  }

  Pipeline::~Pipeline()
  {
    if (m_handle != VK_NULL_HANDLE)
      vkDestroyPipeline(m_device, m_handle, nullptr);
  }

  Pipeline::Pipeline(Pipeline&& other) noexcept
      : m_handle(other.m_handle), m_device(other.m_device)
  {
    other.m_handle = VK_NULL_HANDLE;
    other.m_device = VK_NULL_HANDLE;
  }

  Pipeline& Pipeline::operator=(Pipeline&& other) noexcept
  {
    if (this == &other)
      return *this;

    if (this->m_handle != VK_NULL_HANDLE)
      vkDestroyPipeline(this->m_device, this->m_handle, nullptr);

    this->m_handle = other.m_handle;
    this->m_device = other.m_device;

    other.m_handle = VK_NULL_HANDLE;
    other.m_device = VK_NULL_HANDLE;

    return *this;
  }

  PipelineFactory::PipelineFactory(VkDevice device,
                                   ShaderRegistry& shaderRegistry)
      : m_device(device), m_shaderRegistry(shaderRegistry)
  {
  }

  Pipeline
  PipelineFactory::CreateGraphicsPipeline(const GraphicsPipelineConfig& config)
  {

    VkPipelineRenderingCreateInfo renderingInfo{};
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachmentFormats = &config.colorAttachmentFormat;
    renderingInfo.depthAttachmentFormat = config.depthAttachmentFormat;

    VkPipelineColorBlendAttachmentState colorAttachment{};
    colorAttachment.blendEnable = config.blendEnable;
    colorAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo blendState{
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blendState.attachmentCount = 1;
    blendState.pAttachments = &colorAttachment;

    VkPipelineDepthStencilStateCreateInfo stencilState{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    stencilState.depthTestEnable = config.depthTestEnable;
    stencilState.depthWriteEnable = config.depthWriteEnable;
    stencilState.maxDepthBounds = 1.0f;
    stencilState.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineInputAssemblyStateCreateInfo assemblyState{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assemblyState.topology = config.topology;

    VkPipelineVertexInputStateCreateInfo inputState{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputState.vertexAttributeDescriptionCount = 0;
    inputState.pVertexAttributeDescriptions = nullptr;
    inputState.vertexBindingDescriptionCount = 0;
    inputState.pVertexBindingDescriptions = nullptr;

    VkPipelineMultisampleStateCreateInfo sampleState{
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    sampleState.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    sampleState.sampleShadingEnable = VK_FALSE;
    sampleState.minSampleShading = 1.0f;
    sampleState.pSampleMask = nullptr;
    sampleState.alphaToCoverageEnable = VK_FALSE;
    sampleState.alphaToOneEnable = VK_FALSE;

    VkPipelineRasterizationStateCreateInfo rasterizationState{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rasterizationState.cullMode = config.cullMode;
    rasterizationState.polygonMode = config.polygonMode;
    rasterizationState.lineWidth = 1.0f;
    rasterizationState.frontFace = VK_FRONT_FACE_CLOCKWISE;

    const VkDynamicState dynamics[kDynamicStateCount] = {
        VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_VIEWPORT};

    VkPipelineDynamicStateCreateInfo dynamicState{
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamicState.dynamicStateCount = kDynamicStateCount;
    dynamicState.pDynamicStates = dynamics;

    VkPipelineViewportStateCreateInfo viewportState{
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkShaderModule vertexShader = m_shaderRegistry.Get(config.vertexShaderId);
    VkShaderModule fragmentShader =
        m_shaderRegistry.Get(config.fragmentShaderId);

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].flags = 0;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].pName = "main";
    stages[0].module = vertexShader;
    stages[0].pSpecializationInfo = nullptr;

    VkGraphicsPipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    pipelineInfo.pNext = &renderingInfo;
    pipelineInfo.pColorBlendState = &blendState;
    pipelineInfo.pDepthStencilState = &stencilState;
    pipelineInfo.pInputAssemblyState = &assemblyState;
    pipelineInfo.pVertexInputState = &inputState;
    pipelineInfo.pMultisampleState = &sampleState;
    pipelineInfo.pRasterizationState = &rasterizationState;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;

    VkPipeline pipelineHandle = VK_NULL_HANDLE;
    VK_CHECK(vkCreateGraphicsPipelines(m_device, nullptr, 1, &pipelineInfo,
                                       nullptr, &pipelineHandle));

    return Pipeline{pipelineHandle, m_device};
  }
} // namespace vaeron::gfx
