/*
 * @file Immediate.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Backend/Vulkan/Context.h>
#include <functional>

namespace aeo::gfx {
    class ImSubmitter {
    public:
        explicit ImSubmitter(VkContext& ctx);
        ~ImSubmitter();

        [[nodiscard]] VkCommandPool   CommandPool() const noexcept { return imPool_; }
        [[nodiscard]] VkCommandBuffer CommandBuffer() const noexcept { return imCommandBuffer_; }
        [[nodiscard]] VkFence         Fence() const noexcept { return imFence_; }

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
} // namespace aeo::gfx
