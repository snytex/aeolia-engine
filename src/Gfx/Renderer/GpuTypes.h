/**
 * @file GpuTypes.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Math/GLM.h>

namespace aeo::gfx::renderer {
    struct CameraBuffer {
        glm::mat4 view;
        glm::mat4 proj;
        glm::mat4 viewProj;
        glm::vec3 pos;
        float     _pad;
    };
    static_assert(sizeof(CameraBuffer) == 208);
} // namespace aeo::gfx::renderer
