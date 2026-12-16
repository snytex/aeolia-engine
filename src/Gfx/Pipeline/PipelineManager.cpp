/*
 * @file PipelineManager.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Utils/Logger.h>
#include <File/File.h>
#include <Gfx/Pipeline/PipelineManager.h>
#include <Gfx/Resources/Vertex.h>
#include <vector>
#include <stdexcept>
#include <cstdint>

namespace aeo::gfx {
    PipelineManager::PipelineManager(VkDevice device, uint32_t framesInFlight) :
        device_        (device),
        framesInFlight_(framesInFlight) {}

    PipelineID PipelineManager::Create(PipelineDesc desc) {
        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = desc.vertexShader;
        stages[0].pName  = "main";

        stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = desc.fragmentShader;
        stages[1].pName  = "main";

        VkVertexInputBindingDescription binding{};
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        binding.stride    = static_cast<uint32_t>(sizeof(Vertex));
        binding.binding   = 0;

        VkVertexInputAttributeDescription attributes[] = {
            {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)},
            {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
            {2, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, uv)},
            {3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, color)},
        };

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount   = 1;
        vertexInput.pVertexBindingDescriptions      = &binding;
        vertexInput.vertexAttributeDescriptionCount = 4;
        vertexInput.pVertexAttributeDescriptions    = attributes;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = desc.topology;

        VkPipelineViewportStateCreateInfo viewport{};
        viewport.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewport.viewportCount = 1;
        viewport.scissorCount  = 1;

        VkPipelineRasterizationStateCreateInfo rasterization{};
        rasterization.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterization.polygonMode = desc.polygonMode;
        rasterization.cullMode    = desc.cullMode;
        rasterization.frontFace   = desc.frontFace;
        rasterization.lineWidth   = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

        constexpr VkDynamicState dynStates[] = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR,
        };

        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates    = dynStates;

        VkPipelineColorBlendStateCreateInfo colorBlend{};
        colorBlend.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlend.attachmentCount = 1;
        colorBlend.pAttachments    = &blendAttachment;

        VkPipelineDepthStencilStateCreateInfo depth{};
        depth.sType             = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depth.depthCompareOp    = desc.compareOp;
        depth.depthTestEnable   = desc.depthTest;
        depth.depthWriteEnable  = desc.depthWrite;
        depth.minDepthBounds    = 0.0f;
        depth.maxDepthBounds    = 1.0f;
        depth.stencilTestEnable = VK_FALSE;

        VkPipelineRenderingCreateInfo rendering{};
        rendering.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        rendering.colorAttachmentCount    = 1;
        rendering.pColorAttachmentFormats = desc.colorFormats.data();
        rendering.depthAttachmentFormat   = desc.depthFormat;

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.pNext               = &rendering;
        pipelineInfo.flags               = 0;
        pipelineInfo.stageCount          = 2;
        pipelineInfo.pStages             = stages;
        pipelineInfo.pVertexInputState   = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState      = &viewport;
        pipelineInfo.pRasterizationState = &rasterization;
        pipelineInfo.pMultisampleState   = &multisample;
        pipelineInfo.pColorBlendState    = &colorBlend;
        pipelineInfo.pDepthStencilState  = &depth;
        pipelineInfo.pDynamicState       = &dynamicState;
        pipelineInfo.layout              = sharedLayout_;
        pipelineInfo.renderPass          = VK_NULL_HANDLE;

        VkPipeline pipeline = VK_NULL_HANDLE;
        VK_CHECK(vkCreateGraphicsPipelines(device_, nullptr, 1, &pipelineInfo, nullptr, &pipeline));

        const PipelineID next = static_cast<PipelineID>(pipelines_.size() + 1);
        pipelineInfos_[next]  = std::move(pipelineInfo); // move? pipelinesInfos_
                                                         // should own everything

        pipelines_.try_emplace(static_cast<PipelineID>(nextId_), device_, pipeline, sharedLayout_);

        logger::Get(logger::Channel::Renderer).info("Created pipeline {} at: {}", nextId_, fmt::ptr(pipeline));

        ++nextId_;
        return next;
    }

    void PipelineManager::Bind(VkCommandBuffer cmd, const Pipeline& pipeline) const {
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.Handle());
    }

    const Pipeline& PipelineManager::GetByID(PipelineID id) const {
        if (id >= static_cast<PipelineID>(nextId_)) {
            throw(std::runtime_error(
                std::format(
                    "PipelineManager::GetByID() failed; Pipeline with ID: '{}' does not exist.",
                    static_cast<uint32_t>(id)
                )
            ));
        }

        return pipelines_.at(id);
    }

} // namespace aeo::gfx
