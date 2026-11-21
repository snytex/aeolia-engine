/*
 * @file Buffer.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <volk.h>
#include <vk_mem_alloc.h>

namespace vaeron::gfx {
    class Buffer {
    public:
        Buffer(
            VkContext&         ctx,
            const void*        data,
            VkDeviceSize       allocSize,
            VkBufferUsageFlags bufferUsage,
            VmaMemoryUsage     memUsage
        );
        ~Buffer();

        Buffer(const Buffer&)            = delete;
        Buffer& operator=(const Buffer&) = delete;
        Buffer(Buffer&& other) noexcept;
        Buffer& operator=(Buffer&& other) noexcept;

        [[nodiscard]] VkBuffer     Handle() const noexcept { return buffer_; }
        [[nodiscard]] VkDeviceSize Size() const noexcept { return size_; }

    private:
        void Destroy() noexcept;

        VkContext*    ctx_        = nullptr;
        VkBuffer      buffer_     = VK_NULL_HANDLE;
        VmaAllocation allocation_ = VK_NULL_HANDLE;
        VkDeviceSize  size_       = 0;
    };
} // namespace vaeron::gfx
