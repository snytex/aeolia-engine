/*
 * @file Vertex.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace aeo::gfx {
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
        glm::vec3 color = glm::vec3(1.0f);
    };
} // namespace aeo::gfx
