/*
 * @file GpuTypes.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Math/GLM.h>

namespace vaeron::renderer {
    struct CameraUBO {
        glm::mat4 view;
        glm::mat4 proj;
        glm::mat4 viewProj;
    };
} // namespace vaeron::renderer
