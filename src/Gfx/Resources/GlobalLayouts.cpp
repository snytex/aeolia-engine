/*
 * @file GlobalLayouts.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Backend/Vulkan/Check.h>
#include <Gfx/Resources/GlobalLayouts.h>
#include <Gfx/Resources/PushConstants.h>
#include <stdexcept>

namespace aeo::gfx {
    void GlobalLayouts::Create(VkDevice device) {
        const VkDescriptorSetLayoutBinding frameBindings[] = {
            {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT},
        };

        const VkDescriptorSetLayoutBinding materialBindings[] = {
            {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT}
        };

        VkDescriptorSetLayoutCreateInfo frameInfo{};
        frameInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        frameInfo.bindingCount = static_cast<uint32_t>(std::size(frameBindings));
        frameInfo.pBindings    = frameBindings;

        VkDescriptorSetLayoutCreateInfo materialInfo{};
        materialInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        materialInfo.bindingCount = 1;
        materialInfo.pBindings    = materialBindings;

        VK_CHECK(vkCreateDescriptorSetLayout(device, &frameInfo, nullptr, &frame));
        VK_CHECK(vkCreateDescriptorSetLayout(device, &materialInfo, nullptr, &material));

        VkDescriptorSetLayout setLayouts[] = {frame, material};

        VkPushConstantRange pushRange{};
        pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        pushRange.size       = sizeof(PushConstants);
        pushRange.offset     = 0;

        VkPipelineLayoutCreateInfo pipelineInfo{};
        pipelineInfo.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineInfo.setLayoutCount         = static_cast<uint32_t>(std::size(setLayouts));
        pipelineInfo.pSetLayouts            = setLayouts;
        pipelineInfo.pushConstantRangeCount = 1;
        pipelineInfo.pPushConstantRanges    = &pushRange;

        VK_CHECK(vkCreatePipelineLayout(device, &pipelineInfo, nullptr, &pipeline));
    }

    void GlobalLayouts::Destroy(VkDevice device) noexcept {
        vkDestroyPipelineLayout(device, pipeline, nullptr);
        vkDestroyDescriptorSetLayout(device, frame, nullptr);
        vkDestroyDescriptorSetLayout(device, material, nullptr);

        pipeline = VK_NULL_HANDLE;
        frame    = VK_NULL_HANDLE;
        material = VK_NULL_HANDLE;
    }
} // namespace aeo::gfx
