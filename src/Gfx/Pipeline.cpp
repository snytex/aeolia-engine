/**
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
#include <array>

namespace {
    std::vector<uint32_t> ReadSpirv(const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file)
            vaeron::logger::Get("Vulkan")->error("Shader not found: {}", path.string());

        const auto size = static_cast<size_t>(file.tellg());
        if (size == 0 || size % 4 != 0)
            vaeron::logger::Get("Vulkan")->error("Invalid SPIR-V file: {}", path.string());

        std::vector<uint32_t> code(size / 4);
        file.seekg(0);
        file.read(reinterpret_cast<char*>(code.data()), size);

        return code;
    }
} // namespace

namespace vaeron::gfx {
    Pipeline::Pipeline(const VkContext& ctx) {
        VkDevice device = ctx.Device();
    }

    void Pipeline::Create(const GraphicsPipelineDesc& desc) {
        VkDevice device = ctx_->Device();

        VkShaderModule vertShader = VK_NULL_HANDLE;
        VkShaderModule fragShader = VK_NULL_HANDLE;

        std::vector<uint32_t> vertShaderData = ReadSpirv(desc.vertShader);
        std::vector<uint32_t> fragShaderData = ReadSpirv(desc.fragShader);

        std::array<VkShaderModuleCreateInfo, 2> shaderModuleCreateInfos{};
        shaderModuleCreateInfos[0].sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderModuleCreateInfos[0].codeSize = vertShaderData.size();
        shaderModuleCreateInfos[0].pCode    = vertShaderData.data();

        shaderModuleCreateInfos[1].sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderModuleCreateInfos[1].codeSize = fragShaderData.size();
        shaderModuleCreateInfos[1].pCode    = fragShaderData.data();

        VK_CHECK(vkCreateShaderModule(device, &shaderModuleCreateInfos[0], nullptr, &vertShader));
        VK_CHECK(vkCreateShaderModule(device, &shaderModuleCreateInfos[1], nullptr, &fragShader));

        VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo{};
        pipelineLayoutCreateInfo.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutCreateInfo.setLayoutCount         = 0;
        pipelineLayoutCreateInfo.pushConstantRangeCount = 0;

        VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo{};

        vkDestroyShaderModule(device, vertShader, nullptr);
        vkDestroyShaderModule(device, fragShader, nullptr);
    }
} // namespace vaeron::gfx
