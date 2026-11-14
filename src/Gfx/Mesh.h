/*
 * @file Mesh.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <volk.h>
#include <Gfx/VulkanContext.h>
#include <Gfx/Buffer.h>
#include <Gfx/Vertex.h>
#include <glm/mat4x4.hpp>

namespace vaeron::gfx {
    class Mesh {
    public:
        explicit Mesh(VkContext& ctx, std::span<const Vertex> vertices, std::span<const uint32_t> indices);
        ~Mesh();

        Mesh(const Mesh& o);
        Mesh& operator=(const Mesh& o);
        Mesh(Mesh&& o) noexcept;
        Mesh& operator=(Mesh&& o) noexcept;

        [[nodiscard]] uint32_t IndexCount() const noexcept { return indexCount_; }

        void Bind(VkCommandBuffer commandBuffer) const noexcept;
        void Draw(VkCommandBuffer commandBuffer) const noexcept;

    private:
        VkContext* ctx_ = nullptr;
        Buffer     vertexBuffer_;
        Buffer     indexBuffer_;
        uint32_t   indexCount_ = 0;
    };
} // namespace vaeron::gfx
