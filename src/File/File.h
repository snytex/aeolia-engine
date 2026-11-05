/**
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
#include <string>
#include <string_view>

namespace vaeron::file {
    // bool Exists(const std::string_view path);
    // bool Delete(const std::string& path);
    // bool GetSize(const std::string& path, size_t* outSize);
    // bool Rename(const std::string& oldPath, const std::string& newPath);
    // uint64_t GetLastModifiedTime(const std::string& path);
    //
    // std::string Read(const std::string& path);
    // std::string GetName(const std::string& path);
    // std::string GetExtension(const std::string& path);
    // std::string RemoveExtension(const std::string& path);
    // FileInfo GetInfo(const std::string& path);
    // std::vector<FileInfo>
    // IterateDirectory(const std::string& directory,
    //                  std::vector<std::string> extensions = {});
} // namespace vaeron::file
