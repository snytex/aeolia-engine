/*
 * @file Texture.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Logger.h>
#include <Gfx/Backend/Vulkan/Check.h>
#include <Gfx/Backend/Vulkan/Sync.h>
#include <Gfx/Backend/Vulkan/Immediate.h>
#include <Gfx/Resources/Texture.h>
#include <cassert>

namespace aeo::gfx {
    Texture::Texture(VkImage image, VkImageView imageView) : image_(image), imageView_(imageView) {}

    Texture LoadTexture(VkContext& ctx, ImSubmitter& submitter, const std::filesystem::path& file) {
        if (!file::Exists(file))
            logger::Get(logger::Channel::Engine)
                .error("Texture::Texture() failed; Texture not found: {}", file.string());

        // Load pixels through stb
        TextureDesc desc;
        stbi_uc* data = stbi_load(file.c_str(), &desc.width, &desc.height, &desc.actualChannelCount, desc.channelCount);
        if (desc.Invalid()) {
            logger::Get(logger::Channel::Engine)
                .error("Texture::Texture() failed; Invalid image file: '{}'", file.string());
        }

        VkExtent2D   extent = {static_cast<uint32_t>(desc.width), static_cast<uint32_t>(desc.height)};
        VkDeviceSize size   = (desc.width * desc.height) * desc.channelCount;

        // create staging buffer
        gfx::Buffer buffer = gfx::Buffer(ctx, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO);
        buffer.Write(data, size, 0);

        gfx::Image image(
            ctx,
            extent,
            VK_FORMAT_B8G8R8A8_SRGB,
            VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT
        );

        // Upload to GPU
        assert(buffer.Size() > 0 && buffer.Mapped() != nullptr);
        VkBufferImageCopy copy{};
        copy.bufferOffset      = 0;
        copy.bufferRowLength   = 0;
        copy.bufferImageHeight = 0;

        copy.imageSubresource.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        copy.imageSubresource.baseArrayLayer = 0;
        copy.imageSubresource.layerCount     = 1;
        copy.imageSubresource.mipLevel       = 0;
        copy.imageExtent = {static_cast<uint32_t>(desc.width), static_cast<uint32_t>(desc.height), 1};

        submitter.Submit([&](VkCommandBuffer cmd) {
            BarrierTransition(
                VK_PIPELINE_STAGE_2_NONE,
                VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_NONE,
                VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_IMAGE_LAYOUT_UNDEFINED,
                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                VK_IMAGE_ASPECT_COLOR_BIT,
                image.Handle(),
                cmd
            );

            vkCmdCopyBufferToImage(
                cmd,
                buffer.Handle(),
                image.Handle(),
                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                1,
                &copy
            );

            BarrierTransition(
                VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_IMAGE_ASPECT_COLOR_BIT,
                image.Handle(),
                cmd
            );
        });
        return Texture(image.Handle(), image.View());
    }
} // namespace aeo::gfx
