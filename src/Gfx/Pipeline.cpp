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
#include <Gfx/Pipeline.h>
#include <Gfx/Vertex.h>
#include <array>
#include <utility>

namespace {
    std::vector<uint32_t> ReadSpirv(const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file)
            vaeron::logger::Get(vaeron::logger::Channel::Vulkan).error("Shader not found: {}", path.string());

        const auto size = static_cast<size_t>(file.tellg());
        if (size == 0 || size % 4 != 0)
            vaeron::logger::Get(vaeron::logger::Channel::Vulkan).error("Invalid SPIR-V file: {}", path.string());

        std::vector<uint32_t> code(size / 4);
        file.seekg(0);
        file.read(reinterpret_cast<char*>(code.data()), size);

        return code;
    }
} // namespace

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

        VkShaderModule vertModule = VK_NULL_HANDLE;
        VkShaderModule fragModule = VK_NULL_HANDLE;

        std::vector<uint32_t> vertShaderData = ReadSpirv(desc.vertShader);
        std::vector<uint32_t> fragShaderData = ReadSpirv(desc.fragShader);

        std::array<VkShaderModuleCreateInfo, 2> shaderInfos{};
        shaderInfos[0].sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderInfos[0].codeSize = vertShaderData.size() * sizeof(uint32_t);
        shaderInfos[0].pCode    = vertShaderData.data();

        shaderInfos[1].sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderInfos[1].codeSize = fragShaderData.size() * sizeof(uint32_t);
        shaderInfos[1].pCode    = fragShaderData.data();

        VK_CHECK(vkCreateShaderModule(device, &shaderInfos[0], nullptr, &vertModule));
        VK_CHECK(vkCreateShaderModule(device, &shaderInfos[1], nullptr, &fragModule));

        // --- Pipeline layout --------------------------------
        VkPipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        if (desc.pushConstantRange.size > 0) {
            layoutInfo.pushConstantRangeCount = 1;
            layoutInfo.pPushConstantRanges    = &desc.pushConstantRange;
        } else {
            layoutInfo.pushConstantRangeCount = 0;
            layoutInfo.pPushConstantRanges    = nullptr;
        }

        pushConstantRange_ = desc.pushConstantRange;

        VK_CHECK(vkCreatePipelineLayout(device, &layoutInfo, nullptr, &layout_));

        // --- Shader stages ----------------------------------
        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = vertModule;
        stages[0].pName  = "main";

        stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = fragModule;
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
        rasterizer.frontFace   = VK_FRONT_FACE_CLOCKWISE;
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

        // --- Dynamic Rendering ------------------------------
        VkPipelineRenderingCreateInfo rendering{};
        rendering.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        rendering.colorAttachmentCount    = 1;
        rendering.pColorAttachmentFormats = &desc.colorFormat;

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
        pipelineInfo.layout              = layout_;
        pipelineInfo.renderPass          = VK_NULL_HANDLE;

        VK_CHECK(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline_));
        logger::Get(logger::Channel::Vulkan).info("Graphics pipeline created at {}", fmt::ptr(pipeline_));

        vkDestroyShaderModule(device, vertModule, nullptr);
        vkDestroyShaderModule(device, fragModule, nullptr);
    }

    void Pipeline::Destroy() {
        VkDevice device = ctx_->Device();

        vkDestroyPipeline(device, pipeline_, nullptr);
        logger::Get(logger::Channel::Vulkan).info("Pipeline destroyed");

        vkDestroyPipelineLayout(device, layout_, nullptr);
        logger::Get(logger::Channel::Vulkan).info("Pipeline layout destroyed");
    }
} // namespace vaeron::gfx
