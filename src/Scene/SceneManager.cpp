/**
 * @file SceneManager.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Gfx/Backend/Vulkan/Context.h>
#include <Core/Logger.h>
#include <File/File.h>
#include <Scene/SceneManager.h>
#include <Scene/Scene.h>
#include <fstream>
#include <stdexcept>
#include <string>
#include <format>

namespace aeo::scene {
    SceneManager::SceneManager() {}

    void SceneManager::InitScenes() {}

    SceneID SceneManager::CreateScene(std::string_view name) {
        std::string           fileLocation = std::format("/scenes/{}.aeoscene", name);
        std::filesystem::path filePath(AEOLIA_ASSET_DIR + fileLocation);
        if (file::Exists(filePath)) {
            logger::Get(logger::Channel::SceneManager)
                .error("scene::SceneManager::CreateScene() failed; a scene with the name '{}' already exists", name);

            return {};
        }

        std::ofstream file(filePath, std::ios::binary);
        if (!file) {
            throw std::runtime_error("scene::SceneManager::CreateScene() failed; file stream could not be established");
        }

        std::string base = std::format(R"({{"aeo_version": {}, "name": "{}"}})", AEOLIA_SCENE_VERSION, name);
        file.write(base.c_str(), base.size());
        file.close();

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
