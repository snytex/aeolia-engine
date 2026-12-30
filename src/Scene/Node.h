/*
 * @file Node.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Resources/Mesh.h>
#include <Scene/Camera.h>
#include <Math/GLM.h>
#include <Math/Transform.h>
#include <vector>
#include <optional>

namespace aeo::scene {
    enum class NodeID : uint32_t {
    };

    struct Node {
        std::vector<NodeID>        childNodes;
        std::optional<gfx::MeshID> meshID;

        math::Transform localTransform;
        math::Transform worldTransform;

        glm::mat4 LocalMatrix() const {
            glm::mat4 t = glm::mat4(1.0f);
            glm::mat4 r = glm::mat4(0.0f);
            glm::mat4 s = glm::mat4(1.0f);
            t           = glm::translate(t, localTransform.translation);
            r           = glm::mat4_cast(localTransform.rotation);
            s           = glm::scale(s, localTransform.scale);

            return t * r * s;
        }

        glm::mat4 localMatrix = glm::mat4(1.0f);
        glm::mat4 worldMatrix = glm::mat4(1.0f);
    };
} // namespace aeo::scene
