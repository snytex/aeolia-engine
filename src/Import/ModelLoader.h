/**
 * @file ModelLoader.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <File/File.h>
#include <Gfx/Resources/Mesh.h>
#include <Scene/Model.h>
#include <filesystem>

namespace aeo::import {
    class ModelLoader {
    public:
        ModelLoader();
        ~ModelLoader();

        ModelLoader(const ModelLoader&)                = delete;
        ModelLoader& operator=(const ModelLoader&)     = delete;
        ModelLoader(ModelLoader&&) noexcept            = delete;
        ModelLoader& operator=(ModelLoader&&) noexcept = delete;

        [[nodiscard]] gfx::MeshDesc    LoadObj(const std::filesystem::path& file);
        [[nodiscard]] scene::ModelDesc Load(const std::filesystem::path& file);
    };
} // namespace aeo::import
