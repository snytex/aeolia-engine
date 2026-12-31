/*
 * @file DescriptorManager.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Backend/Vulkan/Check.h>
#include <Gfx/Pipeline/DescriptorManager.h>
#include <vector>

namespace aeo::gfx {
    DescriptorSetLayout::DescriptorSetLayout(VkContext& ctx, std::span<const DescriptorBinding> bindings) : ctx_(&ctx) {
        VkDevice device = ctx_->Device();

        std::vector<VkDescriptorSetLayoutBinding> layoutBindings{};
        layoutBindings.reserve(bindings.size());

        for (const auto& binding : bindings) {
            layoutBindings.push_back({
                .binding            = binding.binding,
                .descriptorType     = binding.type,
                .descriptorCount    = binding.descriptorCount,
                .stageFlags         = binding.stages,
                .pImmutableSamplers = nullptr,
            });
        }

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = static_cast<uint32_t>(layoutBindings.size());
        layoutInfo.pBindings    = layoutBindings.data();

        VK_CHECK(vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &layout_));
    }

    DescriptorSetLayout::~DescriptorSetLayout() {
        Destroy();
    }

    void DescriptorSetLayout::Destroy() noexcept {
        VkDevice device = ctx_->Device();

        vkDestroyDescriptorSetLayout(device, layout_, nullptr);
    }

    DescriptorPool::DescriptorPool(VkContext& ctx, const PoolDesc& desc) : ctx_(&ctx) {
        VkDevice device = ctx_->Device();

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.poolSizeCount = static_cast<uint32_t>(desc.sizes.size());
        poolInfo.pPoolSizes    = desc.sizes.data();
        poolInfo.maxSets       = desc.maxSets;

        VK_CHECK(vkCreateDescriptorPool(device, &poolInfo, nullptr, &pool_));
    }

    DescriptorPool::~DescriptorPool() {
        Destroy();
    }

    void DescriptorPool::Destroy() noexcept {
        VkDevice device = ctx_->Device();

        vkDestroyDescriptorPool(device, pool_, nullptr);
    }
} // namespace aeo::gfx
