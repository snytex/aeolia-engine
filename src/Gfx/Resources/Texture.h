/*
 * @file Texture.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <Gfx/Resources/Buffer.h>
#include <Gfx/Resources/Image.h>
#include <File/File.h>
#include <filesystem>
#include <stb_image.h>

namespace aeo::gfx {
    struct TextureDesc {
        int width         = INT32_MAX;
        int height        = INT32_MAX;
        int channelCount_ = INT32_MAX;

        [[nodiscard]] bool Invalid() const noexcept {
            return width == INT32_MAX && height == INT32_MAX && channelCount_ == INT32_MAX;
        }
    };

    class Texture {
    public:
        Texture(VkContext& ctx, const std::filesystem::path& file, TextureDesc& desc);
        ~Texture();

        [[nodiscard]] VkImage     Image() const noexcept { return image_.Handle(); }
        [[nodiscard]] VkImageView ImageView() const noexcept { return image_.View(); }

        void Stage(VkCommandBuffer cmd);

    private:
        void Destroy() noexcept;

        VkContext*  ctx_ = nullptr;
        TextureDesc desc_;
        gfx::Buffer buffer_;
        gfx::Image  image_;
    };
} // namespace aeo::gfx
