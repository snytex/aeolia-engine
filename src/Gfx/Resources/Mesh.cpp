/*
 * @file Mesh.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Logger.h>
#include <Gfx/Backend/Vulkan/Check.h>
#include <Gfx/Resources/Mesh.h>
#include <Gfx/Resources/Buffer.h>
#include <utility>

namespace aeo::gfx {
    Mesh::Mesh(VkContext& ctx, const MeshDesc& desc) :
        vertexBuffer_(
            ctx,
            desc.vertices.size() * sizeof(gfx::Vertex),
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO
        ),
        indexBuffer_ (
            ctx,
            desc.indices.size() * sizeof(gfx::Vertex),
            VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO
        ),
        indexCount_  (static_cast<uint32_t>(desc.indices.size())) {
        vertexBuffer_.Write(desc.vertices.data(), desc.vertices.size() * sizeof(gfx::Vertex), 0);
        indexBuffer_.Write(desc.indices.data(), desc.indices.size() * sizeof(uint32_t), 0);
    }

    Mesh::Mesh(Mesh&& o) noexcept :
        vertexBuffer_(std::exchange(o.vertexBuffer_, {})),
        indexBuffer_ (std::exchange(o.indexBuffer_, {})),
        indexCount_  (std::exchange(o.indexCount_, 0)) {}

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
} // namespace aeo::gfx
