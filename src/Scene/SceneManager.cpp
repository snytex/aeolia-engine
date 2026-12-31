/**
 * @file SceneManager.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Core/Logger.h>
#include <Scene/SceneManager.h>
#include <Scene/Scene.h>

namespace aeo::scene {
    SceneManager::SceneManager() {}

    SceneID SceneManager::CreateScene(std::string_view name) {
        scenes_.PushBack({});

        SceneID scene        = static_cast<SceneID>(scenes_.Size() - 1);
        scenes_[scene].name_ = name;

        return scene;
    }

    void SceneManager::SetActiveScene(SceneID scene) {
        if (static_cast<size_t>(scene) > scenes_.Size())
            logger::Get(logger::Channel::SceneManager)
                .error("SceneManager::Load() failed; A scene with ID: '{}' does not exist");

        // Unload current scene
        // Unload(activeScene_);
        // vkDeviceWaitIdle(device_);

        // Load(scene);

        // everything loaded successfully
        activeScene_          = scene;
        const Scene& instance = scenes_[scene];
        logger::Get(logger::Channel::SceneManager).info("Loaded '{}'", instance.Name());
    }

    void SceneManager::Load(const SceneID scene) {
        SetActiveScene(scene);
        Scene& instance = scenes_[scene];
    }

    void SceneManager::Unload() {
        Scene& instance = scenes_[activeScene_];
    }
} // namespace aeo::scene
