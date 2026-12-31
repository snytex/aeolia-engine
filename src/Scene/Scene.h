/*
 * @file Scene.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Data/IndexedVector.h>
#include <Math/GLM.h>
#include <Scene/Camera.h>
#include <Scene/Model.h>

namespace aeo::scene {
    class SceneManager;

    enum class SceneID : uint32_t {
    };

    class Scene {
        friend SceneManager;

    public:
        Scene();

        // Scene(const Scene& o);
        // Scene& operator=(const Scene& o);

        [[nodiscard]] std::string Name() const noexcept { return name_; }
        [[nodiscard]] size_t      CameraCount() const noexcept { return cameras_.Size(); }
        [[nodiscard]] size_t      ModelCount() const noexcept { return models_.Size(); }
        [[nodiscard]] const auto& Models() const noexcept { return models_; }

        ModelID Add(Model model, const glm::mat4& transform = glm::mat4(1.0f));

    private:
        bool                                 loaded_ = false;
        std::string                          name_;
        aeo::IndexedVector<CameraID, Camera> cameras_;
        aeo::IndexedVector<ModelID, Model>   models_;
    };

} // namespace aeo::scene
