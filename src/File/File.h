/*
 * @file File.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include "File.h"
#include "FileInfo.h"
#include <filesystem>
#include <vector>

namespace vaeron::file {
    bool     Exists(const std::filesystem::path& path);
    bool     Delete(const std::filesystem::path& path);
    size_t   GetSize(const std::filesystem::path& path);
    bool     Rename(const std::filesystem::path& oldPath, const std::filesystem::path& newPath);
    uint64_t GetLastModifiedTime(const std::filesystem::path& path);

    std::vector<std::string> ReadLines(const std::filesystem::path& path);
    std::string              Read(const std::filesystem::path& path);
    std::string              GetName(const std::filesystem::path& path);
    std::string              GetExtension(const std::filesystem::path& path);
    std::filesystem::path    GetParentDirectory(const std::filesystem::path& path);
    std::string              RemoveExtension(const std::filesystem::path& path);
    FileInfo                 GetInfo(const std::filesystem::path& path);
    std::vector<FileInfo>    IterateDirectory(
        const std::filesystem::path& directory,
        std::vector<std::string>     extensions = {}
    );

    std::vector<uint32_t> ReadSpirv(const std::filesystem::path& path);
} // namespace vaeron::file
