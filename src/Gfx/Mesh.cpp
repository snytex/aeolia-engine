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
#include <Gfx/Mesh.h>
#include <Gfx/Buffer.h>

namespace vaeron::gfx {
    Mesh::Mesh(VkContext& ctx, std::span<const Vertex> vertices, std::span<const uint32_t> indices) :
        ctx_         (&ctx),
        vertexBuffer_(ctx, vertices.data(), vertices.size_bytes(), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT),
        indexBuffer_ (ctx, indices.data(), indices.size_bytes(), VK_BUFFER_USAGE_INDEX_BUFFER_BIT) {}

    Mesh::~Mesh() {}

} // namespace vaeron::gfx
