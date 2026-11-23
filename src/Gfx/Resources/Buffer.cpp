/*
 * @file Buffer.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Utils/Logger.h>
#include <Gfx/Core/VulkanContext.h>
#include <Gfx/Resources/Buffer.h>
#include <cassert>

namespace vaeron::gfx {
    Buffer::Buffer(VkContext& ctx, VkDeviceSize allocSize, VkBufferUsageFlags bufferUsage, VmaMemoryUsage memUsage) :
        ctx_ (&ctx),
        size_(allocSize) {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size        = allocSize;
        bufferInfo.usage       = bufferUsage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = memUsage;
        allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VmaAllocationInfo result{};
        VK_CHECK(vmaCreateBuffer(ctx_->Allocator(), &bufferInfo, &allocInfo, &buffer_, &allocation_, &result));
        VK_CHECK(vmaFlushAllocation(ctx_->Allocator(), allocation_, 0, VK_WHOLE_SIZE));
        logger::Get(logger::Channel::Vulkan).debug("{} bytes allocated at {}", allocSize, fmt::ptr(buffer_));

        mapped_ = result.pMappedData;
    }

    Buffer::~Buffer() {
        Destroy();
    }

    Buffer::Buffer(const Buffer& o) noexcept :
        ctx_       (o.ctx_),
        buffer_    (o.buffer_),
        allocation_(o.allocation_),
        size_      (o.size_),
        mapped_    (o.mapped_) {}

    Buffer& Buffer::operator=(const Buffer& o) noexcept {
        ctx_        = o.ctx_;
        buffer_     = o.buffer_;
        allocation_ = o.allocation_;
        size_       = o.size_;
        mapped_     = o.mapped_;

        return *this;
    }

    Buffer::Buffer(Buffer&& o) noexcept :
        ctx_       (o.ctx_),
        buffer_    (std::exchange(o.buffer_, VK_NULL_HANDLE)),
        allocation_(std::exchange(o.allocation_, VK_NULL_HANDLE)),
        size_      (std::exchange(o.size_, 0)),
        mapped_    (std::exchange(o.mapped_, VK_NULL_HANDLE)) {}

    Buffer& Buffer::operator=(Buffer&& o) noexcept {
        if (this != &o) {
            Destroy();
            ctx_        = o.ctx_;
            buffer_     = std::exchange(o.buffer_, VK_NULL_HANDLE);
            allocation_ = std::exchange(o.allocation_, VK_NULL_HANDLE);
            size_       = std::exchange(o.size_, 0);
            mapped_     = std::exchange(o.mapped_, VK_NULL_HANDLE);
        }
        return *this;
    }

    void Buffer::Write(const void* data, const size_t size, const uint32_t offset) {
        if (data == nullptr || size <= 0) {
            logger::Get(logger::Channel::Vulkan).error("Buffer::Write failed; Invalid data");
            return;
        }

        std::memcpy(static_cast<std::byte*>(mapped_) + offset, data, size);
    }

    void Buffer::Destroy() noexcept {
        if (buffer_ != VK_NULL_HANDLE)
            vmaDestroyBuffer(ctx_->Allocator(), buffer_, allocation_);

        buffer_     = VK_NULL_HANDLE;
        allocation_ = VK_NULL_HANDLE;
        size_       = 0;
    }
} // namespace vaeron::gfx
