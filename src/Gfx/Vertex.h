#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace vaeron::gfx {
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
        glm::vec3 color;
    };
} // namespace vaeron::gfx
