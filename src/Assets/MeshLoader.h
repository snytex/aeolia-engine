/*
 * @file MeshLoader.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <File/File.h>
#include <Gfx/Resources/Mesh.h>
#include <filesystem>
#include <vector>
#include <string_view>

namespace aeo::editor {

    class MeshLoader {
    public:
        MeshLoader();
        ~MeshLoader();

        MeshLoader(const MeshLoader&)                = delete;
        MeshLoader& operator=(const MeshLoader&)     = delete;
        MeshLoader(MeshLoader&&) noexcept            = delete;
        MeshLoader& operator=(MeshLoader&&) noexcept = delete;

        [[nodiscard]] gfx::MeshDesc LoadObj(const std::filesystem::path& file);
        [[nodiscard]] gfx::MeshDesc LoadGlb(const std::filesystem::path& file);

    private:
        std::vector<gfx::Vertex> vertices_;
        std::vector<uint32_t>    indices_;
    };
} // namespace aeo::editor
