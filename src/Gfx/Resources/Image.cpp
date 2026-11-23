/*
 * @file Image.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Utils/Logger.h>
#include <Gfx/Resources/Image.h>
#include <vk_mem_alloc.h>
#include <vector>
#include <utility>

namespace vaeron::gfx {
    Image::Image(
        VkContext&         ctx,
        VkExtent2D         extent,
        VkFormat           format,
        VkImageUsageFlags  usage,
        VkImageAspectFlags aspect
    ) :
        ctx_(&ctx) {
        VkDevice     device    = ctx_->Device();
        VmaAllocator allocator = ctx_->Allocator();

        VkImageCreateInfo imageInfo{};
        imageInfo.sType                 = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType             = VK_IMAGE_TYPE_2D;
        imageInfo.extent                = {extent.width, extent.height, 1};
        imageInfo.format                = format;
        imageInfo.usage                 = usage;
        imageInfo.arrayLayers           = 1;
        imageInfo.sharingMode           = VK_SHARING_MODE_EXCLUSIVE;
        imageInfo.queueFamilyIndexCount = VK_QUEUE_FAMILY_IGNORED;
        imageInfo.mipLevels             = 1;
        imageInfo.samples               = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.tiling                = VK_IMAGE_TILING_OPTIMAL;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_AUTO;

        VK_CHECK(vmaCreateImage(allocator, &imageInfo, &allocInfo, &image_, &allocation_, nullptr));
        logger::Get(logger::Channel::Vulkan).debug("Image created at {}", fmt::ptr(image_));

        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format                          = format;
        viewInfo.image                           = image_;
        viewInfo.subresourceRange.aspectMask     = aspect;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount     = 1;
        viewInfo.subresourceRange.baseMipLevel   = 0;
        viewInfo.subresourceRange.levelCount     = 1;

        VK_CHECK(vkCreateImageView(device, &viewInfo, nullptr, &imageView_));
        logger::Get(logger::Channel::Vulkan).debug("Image view created at {}", fmt::ptr(imageView_));
    }

    Image::~Image() {
        Destroy();
    }

    // VkContext*    ctx_        = nullptr;
    // VmaAllocation allocation_ = VK_NULL_HANDLE;
    // VkImage       image_      = VK_NULL_HANDLE;
    // VkImageView   imageView_  = VK_NULL_HANDLE;
    // VkExtent2D    extent_     = {};
    // VkFormat      format_     = {};
    Image::Image(Image&& o) noexcept :
        ctx_       (std::exchange(o.ctx_, nullptr)),
        allocation_(std::exchange(o.allocation_, VK_NULL_HANDLE)),
        image_     (std::exchange(o.image_, VK_NULL_HANDLE)),
        imageView_ (std::exchange(o.imageView_, VK_NULL_HANDLE)),
        extent_    (std::exchange(o.extent_, {})),
        format_    (std::exchange(o.format_, {})) {}

    Image& Image::operator=(Image&& o) noexcept {
        if (this != &o) {
            ctx_        = (std::exchange(o.ctx_, nullptr));
            allocation_ = (std::exchange(o.allocation_, VK_NULL_HANDLE));
            image_      = (std::exchange(o.image_, VK_NULL_HANDLE));
            imageView_  = (std::exchange(o.imageView_, VK_NULL_HANDLE));
            extent_     = (std::exchange(o.extent_, {}));
            format_     = (std::exchange(o.format_, {}));
        }
        return *this;
    }

    void Image::Destroy() noexcept {
        VkDevice     device    = ctx_->Device();
        VmaAllocator allocator = ctx_->Allocator();

        if (image_) {
            vmaDestroyImage(allocator, image_, allocation_);
            logger::Get(logger::Channel::Vulkan).debug("Image destroyed");
        }

        if (imageView_) {
            vkDestroyImageView(device, imageView_, nullptr);
            logger::Get(logger::Channel::Vulkan).debug("Image view destroyed");
        }
    }
} // namespace vaeron::gfx
