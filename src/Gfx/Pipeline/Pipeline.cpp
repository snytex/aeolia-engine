/*
 * @file Pipeline.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Utils/Logger.h>
#include <Gfx/Pipeline/Pipeline.h>
#include <Gfx/Resources/Vertex.h>
#include <File/File.h>
#include <utility>
#include <vulkan/vk_enum_string_helper.h>

namespace vaeron::gfx {
    Pipeline::Pipeline(const VkContext& ctx, const GraphicsPipelineDesc& desc) : ctx_(&ctx) {
        Create(desc);
    }

    Pipeline::~Pipeline() {
        Destroy();
    }

    Pipeline::Pipeline(Pipeline&& o) noexcept :
        pipeline_(std::exchange(o.pipeline_, VK_NULL_HANDLE)),
        layout_  (std::exchange(o.layout_, VK_NULL_HANDLE)) {}

    Pipeline& Pipeline::operator=(Pipeline&& o) noexcept {
        if (this != &o) {
            std::swap(pipeline_, o.pipeline_);
            std::swap(layout_, o.layout_);
        }
        return *this;
    }

    void Pipeline::Create(const GraphicsPipelineDesc& desc) {
        VkDevice device = ctx_->Device();

        // --- Pipeline layout --------------------------------
        const uint32_t rangeCount     = static_cast<uint32_t>(desc.ranges.size());
        const uint32_t setLayoutCount = static_cast<uint32_t>(desc.setLayouts.size());

        VkPipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        layoutInfo.pushConstantRangeCount = rangeCount;
        layoutInfo.pPushConstantRanges    = (rangeCount > 0) ? desc.ranges.data() : VK_NULL_HANDLE;
        layoutInfo.setLayoutCount         = setLayoutCount;
        layoutInfo.pSetLayouts            = (setLayoutCount > 0) ? desc.setLayouts.data() : VK_NULL_HANDLE;

        VK_CHECK(vkCreatePipelineLayout(device, &layoutInfo, nullptr, &layout_));

        ranges_     = desc.ranges;
        setLayouts_ = desc.setLayouts;

        // --- Shader stages ----------------------------------
        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = desc.vertexModule;
        stages[0].pName  = "main";

        stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = desc.fragmentModule;
        stages[1].pName  = "main";

        // --- Vertex Input -----------------------------------
        VkVertexInputBindingDescription binding{};
        binding.binding   = 0;
        binding.stride    = sizeof(Vertex);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attributes[] = {
            {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)},
            {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
            {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)},
            {3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, color)}
        };

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount   = 1;
        vertexInput.pVertexBindingDescriptions      = &binding;
        vertexInput.vertexAttributeDescriptionCount = 4;
        vertexInput.pVertexAttributeDescriptions    = attributes;

        // --- Input Assembly ---------------------------------
        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        // --- Viewport / Scissor (dynamic) -------------------
        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount  = 1;

        // --- Rasterizer -------------------------------------
        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.cullMode    = VK_CULL_MODE_NONE;
        rasterizer.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer.lineWidth   = 1.0f;

        // --- Multisampling (off) ----------------------------
        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        // --- Color Blend ------------------------------------
        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

        VkPipelineColorBlendStateCreateInfo colorBlend{};
        colorBlend.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlend.attachmentCount = 1;
        colorBlend.pAttachments    = &blendAttachment;

        // --- Dynamic State ----------------------------------
        constexpr VkDynamicState dynStates[] = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR,
        };

        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates    = dynStates;

        // --- Depth Stencil ----------------------------------
        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType            = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthWriteEnable = VK_TRUE;
        depthStencil.depthTestEnable  = VK_TRUE;
        depthStencil.depthCompareOp   = VK_COMPARE_OP_LESS;

        // --- Dynamic Rendering ------------------------------
        VkPipelineRenderingCreateInfo rendering{};
        rendering.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        rendering.colorAttachmentCount    = 1;
        rendering.pColorAttachmentFormats = &desc.colorFormat;
        rendering.depthAttachmentFormat   = ctx_->DepthFormat();

        // --- Pipeline Creation ------------------------------
        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.pNext               = &rendering;
        pipelineInfo.flags               = 0;
        pipelineInfo.stageCount          = 2;
        pipelineInfo.pStages             = stages;
        pipelineInfo.pVertexInputState   = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState      = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState   = &multisample;
        pipelineInfo.pColorBlendState    = &colorBlend;
        pipelineInfo.pDynamicState       = &dynamicState;
        pipelineInfo.pDepthStencilState  = &depthStencil;
        pipelineInfo.layout              = layout_;
        pipelineInfo.renderPass          = VK_NULL_HANDLE;

        VK_CHECK(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline_));
        logger::Get(logger::Channel::Vulkan).info("Graphics pipeline created at {}", fmt::ptr(pipeline_));
    }

    void Pipeline::Destroy() {
        VkDevice device = ctx_->Device();

        vkDestroyPipeline(device, pipeline_, nullptr);
        logger::Get(logger::Channel::Vulkan).info("Pipeline destroyed");

        vkDestroyPipelineLayout(device, layout_, nullptr);
        logger::Get(logger::Channel::Vulkan).info("Pipeline layout destroyed");
    }
} // namespace vaeron::gfx
