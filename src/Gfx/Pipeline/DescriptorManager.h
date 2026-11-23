/*
 * @file DescriptorManager.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <volk.h>
#include <span>

namespace vaeron::gfx {
    struct DescriptorBinding {
        uint32_t           binding;
        VkDescriptorType   type;
        uint32_t           descriptorCount;
        VkShaderStageFlags stages;
    };

    struct PoolDesc {
        std::span<const VkDescriptorPoolSize> sizes;
        uint32_t                              maxSets = 100;
    };

    class DescriptorSetLayout {
    public:
        DescriptorSetLayout(VkContext& ctx, std::span<const DescriptorBinding> bindings);
        ~DescriptorSetLayout();

        DescriptorSetLayout(const DescriptorSetLayout&)                = default;
        DescriptorSetLayout& operator=(const DescriptorSetLayout&)     = default;
        DescriptorSetLayout(DescriptorSetLayout&&) noexcept            = default;
        DescriptorSetLayout& operator=(DescriptorSetLayout&&) noexcept = default;

        [[nodiscard]] VkDescriptorSetLayout Handle() const noexcept { return layout_; }

    private:
        void Destroy() noexcept;

        VkContext*            ctx_    = nullptr;
        VkDescriptorSetLayout layout_ = VK_NULL_HANDLE;
    };

    class DescriptorPool {
    public:
        DescriptorPool(VkContext& ctx, const PoolDesc& desc);
        ~DescriptorPool();

        DescriptorPool(const DescriptorPool&)                = default;
        DescriptorPool& operator=(const DescriptorPool&)     = default;
        DescriptorPool(DescriptorPool&&) noexcept            = default;
        DescriptorPool& operator=(DescriptorPool&&) noexcept = default;

        [[nodiscard]] VkDescriptorPool Handle() const noexcept { return pool_; }

    private:
        void Destroy() noexcept;

        VkContext*       ctx_  = nullptr;
        VkDescriptorPool pool_ = VK_NULL_HANDLE;
    };
} // namespace vaeron::gfx
