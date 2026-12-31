/*
 * @file Model.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Logger.h>
#include <Core/Data/IndexedVector.h>
#include <Gfx/Resources/Mesh.h>
#include <Math/Transform.h>
#include <Math/GLM.h>
#include <Scene/Node.h>
#include <vector>
#include <utility>

namespace aeo::scene {
    enum class ModelID : uint32_t {
    };

    class Model {
    public:
        std::vector<scene::NodeID>                 rootNodes;
        std::vector<scene::Node>                   nodes;
        aeo::IndexedVector<gfx::MeshID, gfx::Mesh> meshes;
        glm::mat4                                  modelMatrix;

        Model() {}
        Model(const Model&)            = delete;
        Model& operator=(const Model&) = delete;

        Model(Model&& o) noexcept :
            rootNodes  (std::exchange(o.rootNodes, {})),
            nodes      (std::exchange(o.nodes, {})),
            meshes     (std::exchange(o.meshes, {})),
            modelMatrix(std::exchange(o.modelMatrix, {})) {}

        Model& operator=(Model&& o) noexcept {
            if (this != &o) {
                rootNodes   = std::exchange(o.rootNodes, {});
                nodes       = std::exchange(o.nodes, {});
                meshes      = std::exchange(o.meshes, {});
                modelMatrix = std::exchange(o.modelMatrix, {});
            }
            return *this;
        }

        // void Translate(const glm::vec3& translation, float delta = 1.0f) {
        //     modelMatrix = glm::translate(modelMatrix, translation) * delta;
        // }
        // void Rotate(const glm::vec3& axis, float angle, const float delta = 1.0f) {
        //     modelMatrix = glm::rotate(modelMatrix, glm::radians(angle) * delta, axis);
        // }
        // void Rotate(const glm::quat rotation, const float delta = 1.0f) {
        //     modelMatrix = glm::mat4_cast(rotation) * modelMatrix;
        // }
        // void Scale(const glm::vec3& scale) { modelMatrix = glm::scale(modelMatrix, scale); }

        void Translate(const glm::vec3& translation, float delta = 1.0f) {}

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
