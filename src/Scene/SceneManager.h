/*
 * @file SceneManager.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <Scene/Scene.h>
#include <Scene/Camera.h>

namespace aeo::scene {
    class SceneManager {
    public:
        SceneManager();

        SceneManager(const SceneManager&)                = delete;
        SceneManager& operator=(const SceneManager&)     = delete;
        SceneManager(SceneManager&&) noexcept            = delete;
        SceneManager& operator=(SceneManager&&) noexcept = delete;

        [[nodiscard]] const Scene& ActiveScene() const noexcept { return scenes_[activeScene_]; }
        [[nodiscard]] Scene&       ActiveScene() noexcept { return scenes_[activeScene_]; }
        [[nodiscard]] CameraID     ActiveCamera() const noexcept { return activeCamera_; }

        [[nodiscard]] SceneID CreateScene(std::string_view name);
        void                  SetActiveScene(SceneID scene);

    private:
        void Load(const SceneID scene);
        void Unload(const SceneID scene);

        VkDevice                           device_;
        aeo::IndexedVector<SceneID, Scene> scenes_;
        SceneID                            activeScene_  = static_cast<SceneID>(0);
        CameraID                           activeCamera_ = static_cast<CameraID>(0);
    };
} // namespace aeo::scene
