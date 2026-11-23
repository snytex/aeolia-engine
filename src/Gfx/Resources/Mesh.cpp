/*
 * @file Mesh.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/VulkanCheck.h>
#include <Utils/Logger.h>
#include <Gfx/Resources/Mesh.h>
#include <Gfx/Resources/Buffer.h>

namespace vaeron::gfx {
    Mesh::Mesh(VkContext& ctx, std::span<const Vertex> vertices, std::span<const uint32_t> indices) :
        ctx_         (&ctx),
        vertexBuffer_(ctx, vertices.size_bytes(), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO),
        indexBuffer_ (ctx, indices.size_bytes(), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO),
        indexCount_  (static_cast<uint32_t>(indices.size())) {
        vertexBuffer_.Write(vertices.data(), vertices.size() * sizeof(gfx::Vertex), 0);
        indexBuffer_.Write(indices.data(), indices.size() * sizeof(uint32_t), 0);
    }

    Mesh::~Mesh() {}

    void Mesh::Bind(VkCommandBuffer commandBuffer) const noexcept {
        const VkBuffer vertexBuffer = vertexBuffer_.Handle();
        const VkBuffer indexBuffer  = indexBuffer_.Handle();

        VkDeviceSize offset = 0;

        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertexBuffer, &offset);
        vkCmdBindIndexBuffer(commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT32);
    }

    void Mesh::Draw(VkCommandBuffer commandBuffer) const noexcept {
        vkCmdDrawIndexed(commandBuffer, indexCount_, 1, 0, 0, 0);
    }
} // namespace vaeron::gfx
