/*
 * @file Image.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Logger.h>
#include <Gfx/Backend/Vulkan/Check.h>
#include <Gfx/Backend/Vulkan/Context.h>
#include <vk_mem_alloc.h>
#include <volk.h>

namespace aeo::gfx {
    class Image {
    public:
        explicit Image(VkContext& ctx);
        Image(
            VkContext&         ctx,
            VkExtent2D         extent,
            VkFormat           format,
            VkImageUsageFlags  usage,
            VkImageAspectFlags aspect,
            VkImageCreateFlags flags = 0
        );
        ~Image();

        Image(const Image&)            = delete;
        Image& operator=(const Image&) = delete;
        Image(Image&&) noexcept;
        Image& operator=(Image&&) noexcept;

        [[nodiscard]] VkImage     Handle() const noexcept { return image_; }
        [[nodiscard]] VkImageView View() const noexcept { return imageView_; }
        void                      Recreate(VkExtent2D extent);

    private:
        void Destroy() noexcept;

        VkContext*         ctx_        = nullptr;
        VmaAllocation      allocation_ = VK_NULL_HANDLE;
        VkImage            image_      = VK_NULL_HANDLE;
        VkImageView        imageView_  = VK_NULL_HANDLE;
        VkExtent2D         extent_     = {};
        VkFormat           format_     = {};
        VkImageUsageFlags  usage_;
        VkImageAspectFlags aspect_;
    };
} // namespace aeo::gfx
