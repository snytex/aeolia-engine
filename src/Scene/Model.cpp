/**
 * @file Model.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Scene/Model.h>
#include <utility>

namespace aeo::scene {
    ModelDesc::ModelDesc(ModelDesc&& o) noexcept :
        rootNodes(std::exchange(o.rootNodes, {})),
        nodes    (std::exchange(o.nodes, {})),
        meshes   (std::exchange(o.meshes, {})),
        transform(std::exchange(o.transform, {})) {}

    ModelDesc& ModelDesc::operator=(ModelDesc&& o) noexcept {
        if (this != &o) {
            rootNodes = std::exchange(o.rootNodes, {});
            nodes     = std::exchange(o.nodes, {});
            meshes    = std::exchange(o.meshes, {});
            transform = std::exchange(o.transform, {});
        }
        return *this;
    }

    Model::Model(ModelDesc& desc) : desc(std::move(desc)) {}

    void Model::UpdateWorldMatrices() {
        for (const NodeID root : desc.rootNodes) {
            UpdateNode(root, glm::mat4(1.0f));
        }
    }

    void Model::UpdateNode(NodeID node, glm::mat4 parentWorld) {
        Node& n       = desc.nodes[(uint32_t)node];
        n.worldMatrix = parentWorld * n.localMatrix;

        for (const NodeID child : n.childNodes)
            UpdateNode(child, n.worldMatrix);
    }

    Model CreateModel(ModelDesc& desc) {
        Model model(desc);

        model.Translate(desc.transform.translation);
        model.Rotate(desc.transform.rotation);
        model.Scale(desc.transform.scale);

        model.UpdateWorldMatrices();
        return model;
    }

} // namespace aeo::scene
