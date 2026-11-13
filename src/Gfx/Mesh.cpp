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

namespace vaeron::gfx {
    Mesh::Mesh(VkContext& ctx) : ctx_(&ctx) {}

    Mesh::~Mesh() {}

    void Mesh::Create() {
        VkDevice     device    = ctx_->Device();
        VmaAllocator allocator = ctx_->Allocator();
    }
} // namespace vaeron::gfx
