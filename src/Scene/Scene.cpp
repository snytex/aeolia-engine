/**
 * @file Scene.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Scene/Scene.h>

namespace aeo::scene {
    Scene::Scene() {}

    ModelID Scene::Add(Model model, const glm::mat4& transform) {
        model.modelMatrix = transform * model.modelMatrix;
        models_.PushBack(std::move(model));

        return static_cast<ModelID>(models_.Size() - 1);
    }

} // namespace aeo::scene
