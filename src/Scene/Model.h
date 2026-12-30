/*
 * @file Model.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Utils/Logger.h>
#include <Core/Data/IndexedVector.h>
#include <Gfx/Resources/Mesh.h>
#include <Math/Transform.h>
#include <Math/GLM.h>
#include <Scene/Node.h>
#include <vector>

namespace aeo::scene {
    class Model {
    public:
        std::vector<scene::NodeID>                 rootNodes;
        std::vector<scene::Node>                   nodes;
        aeo::IndexedVector<gfx::MeshID, gfx::Mesh> meshes;

        void UpdateWorldMatrices() {
            for (const NodeID root : rootNodes) {
                UpdateNode(root, glm::mat4(1.0f));
            }
        }

    private:
        void UpdateNode(NodeID node, glm::mat4 parentWorld) {
            Node& n       = nodes[(uint32_t)node];
            n.worldMatrix = parentWorld * n.localMatrix;

            for (const NodeID child : n.childNodes)
                UpdateNode(child, n.worldMatrix);
        }
    };
} // namespace aeo::scene
