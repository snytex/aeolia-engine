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
#include <Gfx/Backend/Vulkan/Context.h>
#include <Gfx/Resources/Buffer.h>
#include <Gfx/Resources/Vertex.h>
#include <glm/mat4x4.hpp>

namespace aeo::gfx {
    enum class MeshID : uint32_t {
    };

    struct MeshDesc {
        std::vector<Vertex>   vertices;
        std::vector<uint32_t> indices;
    };

    class Mesh {
    public:
        Mesh(VkContext& ctx, const MeshDesc& desc);
        ~Mesh();

        Mesh(const Mesh&)            = default;
        Mesh& operator=(const Mesh&) = default;
        Mesh(Mesh&& o) noexcept;
        Mesh& operator=(Mesh&& o) noexcept = default;

        [[nodiscard]] uint32_t IndexCount() const noexcept { return indexCount_; }

        void Bind(VkCommandBuffer commandBuffer) const noexcept;
        void Draw(VkCommandBuffer commandBuffer) const noexcept;

    private:
        Buffer   vertexBuffer_;
        Buffer   indexBuffer_;
        uint32_t indexCount_ = 0;
    };
} // namespace aeo::gfx
