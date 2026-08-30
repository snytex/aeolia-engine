#pragma once

#include "File.h"
#include "FileInfo.h"
#include <filesystem>
#include <vector>
#include <string>
#include <string_view>

// some parts of this core were taken from
// https://github.com/livinamuk/Hell2025/blob/main/Hell2025/Hell2025/src/Hell/File/File.h

namespace vaeron::file
{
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
