/**
 * @file MeshLoader.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <File/File.h>
#include <Gfx/Resources/Mesh.h>
#include <Scene/Model.h>
#include <filesystem>

namespace aeo::scene {
    class MeshLoader {
    public:
        MeshLoader(gfx::VkContext& ctx);
        ~MeshLoader();

        MeshLoader(const MeshLoader&)                = delete;
        MeshLoader& operator=(const MeshLoader&)     = delete;
        MeshLoader(MeshLoader&&) noexcept            = delete;
        MeshLoader& operator=(MeshLoader&&) noexcept = delete;

        [[nodiscard]] gfx::MeshDesc LoadObj(const std::filesystem::path& file);
        [[nodiscard]] scene::Model  Load(const std::filesystem::path& file);

    private:
        gfx::VkContext* ctx_ = nullptr;
    };
} // namespace aeo::scene
