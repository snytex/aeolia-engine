/**
 * @file File.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "File.h"
#include "FileInfo.h"
#include <filesystem>
#include <vector>

namespace aeo::file {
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
} // namespace aeo::file
