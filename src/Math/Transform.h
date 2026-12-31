/**
 * @file Transform.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Math/GLM.h>
#include <glm/gtc/quaternion.hpp>

namespace aeo::math {
    // M = T * R * S
    struct Transform {
        glm::vec3 translation = glm::vec3(0.0f);
        glm::quat rotation    = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 scale       = glm::vec3(1.0f);
    };
} // namespace aeo::math
