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
#include <glm/mat4x4.hpp>

namespace vaeron::gfx {
    class Mesh {
    public:
        explicit Mesh(VkContext& ctx);
        ~Mesh();

        Mesh(const Mesh& o);
        Mesh& operator=(const Mesh& o);
        Mesh(Mesh&& o);
        Mesh& operator=(Mesh&& o);

    private:
        void Create();

        VkContext* ctx_         = nullptr;
        uint32_t   indicesCount = 0;
    };
} // namespace vaeron::gfx
