/*
 * @file Immediate.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <functional>

namespace vaeron::gfx {
    class ImSubmitter {
    public:
        explicit ImSubmitter(VkContext& ctx);
        ~ImSubmitter();

        ImSubmitter(const ImSubmitter&)                = delete;
        ImSubmitter& operator=(const ImSubmitter&)     = delete;
        ImSubmitter(ImSubmitter&&) noexcept            = delete;
        ImSubmitter& operator=(ImSubmitter&&) noexcept = delete;

        void Submit(std::function<void(VkCommandBuffer cmd)>&& function);

    private:
        VkContext&      ctx_;
        VkCommandPool   imPool_          = VK_NULL_HANDLE;
        VkCommandBuffer imCommandBuffer_ = VK_NULL_HANDLE;
        VkFence         imFence_         = VK_NULL_HANDLE;
    };
} // namespace vaeron::gfx
