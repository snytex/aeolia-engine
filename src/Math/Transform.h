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

        Transform& operator+=(const Transform& o) {
            translation = translation + o.translation;
            rotation    = glm::normalize(o.rotation * rotation);
            scale       = o.scale * scale;

            return *this;
        }

        glm::mat4 Matrix() const {
            glm::mat4 t(1.0f), r(1.0f), s(1.0f);

            t = glm::translate(t, translation);
            r = glm::mat4_cast(rotation);
            s = glm::scale(s, scale);

            return t * r * s;
        }
    };
} // namespace aeo::math
