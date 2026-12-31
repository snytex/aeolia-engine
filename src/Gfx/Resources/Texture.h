/*
 * @file Texture.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Backend/Vulkan/Context.h>
#include <Gfx/Backend/Vulkan/Immediate.h>
#include <Gfx/Resources/Buffer.h>
#include <Gfx/Resources/Image.h>
#include <File/File.h>
#include <filesystem>
#include <stb_image.h>

namespace aeo::gfx {
    struct TextureDesc {
        int width              = INT32_MAX;
        int height             = INT32_MAX;
        int channelCount       = 4;
        int actualChannelCount = INT32_MAX;

        [[nodiscard]] bool Invalid() const noexcept {
            return width == INT32_MAX && height == INT32_MAX && channelCount == INT32_MAX;
        }
    };

    class Texture {
    public:
        Texture(VkImage image, VkImageView imageView);

        [[nodiscard]] VkImage     Image() const noexcept { return image_; }
        [[nodiscard]] VkImageView ImageView() const noexcept { return imageView_; }

    private:
        VkImage     image_     = VK_NULL_HANDLE;
        VkImageView imageView_ = VK_NULL_HANDLE;
    };

    Texture LoadTexture(VkContext& ctx, ImSubmitter& submitter, const std::filesystem::path& file);
} // namespace aeo::gfx
