/*
 * @file Texture.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Utils/Logger.h>
#include <Gfx/Core/Sync.h>
#include <Gfx/Resources/Texture.h>
#include <cassert>

namespace vaeron::gfx {
    Texture::Texture(VkContext& ctx, const std::filesystem::path& file) : ctx_(&ctx), image_(ctx) {
        if (!file::Exists(file))
            logger::Get(logger::Channel::Engine)
                .error("Texture::Texture() failed; Texture not found: {}", file.string());

        TextureDesc desc = {};
        stbi_uc*    data = stbi_load(file.c_str(), &desc.width, &desc.height, &desc.channelCount_, 4);
        if (desc.Invalid()) {
            logger::Get(logger::Channel::Engine)
                .error("Texture::Texture() failed; Invalid image file: '{}'", file.string());
        }

        VkDeviceSize size = (desc.width * desc.height) * desc.channelCount_;

        buffer_ = gfx::Buffer(ctx, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO);
        buffer_.Write(data, size, 0);

        VkExtent2D extent = {static_cast<uint32_t>(desc.width), static_cast<uint32_t>(desc.height)};

        gfx::Image image(
            ctx,
            extent,
            VK_FORMAT_B8G8R8A8_SRGB,
            VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT
        );
        image_ = std::move(image);
    }

    Texture::~Texture() {
        spdlog::info("Device at: {}", fmt::ptr(ctx_->Device()));
        Destroy();
    }

    void Texture::Stage(VkCommandBuffer cmd) {
        assert(buffer_.Size() > 0 && buffer_.Mapped() != nullptr);

        VkBufferImageCopy copy{};
        copy.bufferOffset      = 0;
        copy.bufferRowLength   = 0;
        copy.bufferImageHeight = 0;

        copy.imageSubresource.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        copy.imageSubresource.baseArrayLayer = 0;
        copy.imageSubresource.layerCount     = 1;
        copy.imageSubresource.mipLevel       = 0;
        copy.imageExtent = {static_cast<uint32_t>(desc_.width), static_cast<uint32_t>(desc_.height), 1};

        vkCmdCopyBufferToImage(cmd, buffer_.Handle(), image_.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);

        logger::Get(logger::Channel::Engine).info("{}", fmt::ptr(image_.Handle()));
    }

    void Texture::Destroy() noexcept {
        VkDevice device = ctx_->Device();

        vkDestroyBuffer(device, buffer_.Handle(), nullptr);
    }
} // namespace vaeron::gfx
