/**
 * @file Model.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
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
        math::Transform                            transform;

        Model() {}
        Model(const Model&)            = delete;
        Model& operator=(const Model&) = delete;

        Model(Model&& o) noexcept :
            rootNodes(std::exchange(o.rootNodes, {})),
            nodes    (std::exchange(o.nodes, {})),
            meshes   (std::exchange(o.meshes, {})),
            transform(std::exchange(o.transform, {})) {}

        Model& operator=(Model&& o) noexcept {
            if (this != &o) {
                rootNodes = std::exchange(o.rootNodes, {});
                nodes     = std::exchange(o.nodes, {});
                meshes    = std::exchange(o.meshes, {});
                transform = std::exchange(o.transform, {});
            }
            return *this;
        }

        void Translate(const glm::vec3& translation) { transform.translation = translation + transform.translation; }
        void Rotate(const glm::vec3& axis, float angle) {
            transform.rotation = glm::angleAxis(angle, axis) * transform.rotation;
        }
        void Rotate(const glm::quat rotation) { transform.rotation = rotation * transform.rotation; }
        void Scale(const glm::vec3& scale) { transform.scale = scale * transform.scale; }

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
