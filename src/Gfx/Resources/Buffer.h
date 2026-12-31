/*
 * @file Buffer.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Backend/Vulkan/Context.h>
#include <volk.h>
#include <vk_mem_alloc.h>

// this is the only file, in which you'll see me add signature help to my
// methods

namespace aeo::gfx {
    class Buffer {
    public:
        /*
         * @brief Creates a buffer and maps its memory for CPU writes
         *
         * @param ctx         Vulkan context; owns the allocator
         * @param allocSize   Size of the buffer in bytes
         * @param bufferUsage How the buffer will be used (uniform, vertex, ...)
         * @param memUsage    VMA memory usage hint
         */
        Buffer() = default;
        Buffer(VkContext& ctx, VkDeviceSize allocSize, VkBufferUsageFlags bufferUsage, VmaMemoryUsage memUsage);
        ~Buffer();

        Buffer(const Buffer&) noexcept;
        Buffer& operator=(const Buffer&) noexcept;
        Buffer(Buffer&& other) noexcept;
        Buffer& operator=(Buffer&& other) noexcept;

        [[nodiscard]] VkBuffer     Handle() const noexcept { return buffer_; }
        [[nodiscard]] VkDeviceSize Size() const noexcept { return size_; }
        [[nodiscard]] void*        Mapped() const noexcept { return mapped_; }

        /*
         * @brief Copies data into the buffers mapped memory
         *
         * @param data Pointer to the source data on the CPU
         * @param size Number of bytes to copy
         * @param Byte offset into the buffer where writing starts
         */
        void Write(const void* data, const size_t size, const uint32_t offset);

    private:
        void Destroy() noexcept;

        VkContext*    ctx_        = nullptr;
        VkBuffer      buffer_     = VK_NULL_HANDLE;
        VmaAllocation allocation_ = VK_NULL_HANDLE;
        VkDeviceSize  size_       = 0;
        void*         mapped_     = nullptr;
    };
} // namespace aeo::gfx
