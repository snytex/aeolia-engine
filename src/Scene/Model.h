/**
 * @file Model.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Core/Logger.h>
#include <Core/Data/IndexedVector.h>
#include <Gfx/Backend/Vulkan/Context.h>
#include <Gfx/Resources/Mesh.h>
#include <Math/Transform.h>
#include <Math/GLM.h>
#include <Scene/Node.h>
#include <vector>
#include <utility>

namespace aeo::scene {
    enum class ModelID : uint32_t {
    };

    struct ModelDesc {
        std::vector<scene::NodeID> rootNodes;
        std::vector<scene::Node>   nodes;
        std::vector<gfx::MeshDesc> meshes;
        math::Transform            transform;

        ModelDesc() = default;

        ModelDesc(const ModelDesc& o)            = default;
        ModelDesc& operator=(const ModelDesc& o) = default;
        ModelDesc(ModelDesc&& o) noexcept;
        ModelDesc& operator=(ModelDesc&& o) noexcept;
    };

    class Model {
    public:
        Model(ModelDesc& desc);
        Model(const Model&)            = default;
        Model& operator=(const Model&) = default;

        void Translate(const glm::vec3& translation) {
            desc.transform.translation = translation + desc.transform.translation;
        }

        void Rotate(const glm::vec3& axis, float angle) {
            desc.transform.rotation = glm::angleAxis(angle, axis) * desc.transform.rotation;
        }

        void Rotate(const glm::quat rotation) { desc.transform.rotation = rotation * desc.transform.rotation; }

        void Scale(const glm::vec3& scale) { desc.transform.scale = scale * desc.transform.scale; }

        void UpdateWorldMatrices();

        aeo::IndexedVector<gfx::MeshID, gfx::Mesh> meshes;
        ModelDesc                                  desc;

    private:
        void UpdateNode(NodeID node, glm::mat4 parentWorld);
    };

    Model CreateModel(ModelDesc& desc);
} // namespace aeo::scene
