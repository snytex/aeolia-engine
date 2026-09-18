/**
 * @file File.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// #include "File.h"
// #include <algorithm>
// #include <chrono>
// #include <string>
// #include <filesystem>
// #include <string>
// #include <string_view>
// #include <spdlog/spdlog.h>
//
// #ifdef _WIN32
// #define WIN32_LEAN_AND_MEAN
// #define NOMINMAX
// #include <windows.h>
// #else
// #include <cerrno>
// #include <fcntl.h>
// #include <sys/mman.h>
// #include <sys/stat.h>
// #include <unistd.h>
// #endif
//
// namespace vaeron::file
// {
//   bool Exists(const std::string& path)
//   {
//     // iterate through the last directory, scan for file
//     std::vector<FileInfo> files = IterateDirectory(path);
//     bool found = false;
//
//     for (const auto& file : files)
//     {
//       if (GetName(path) == file.name)
//       {
//         found = true;
//       }
//     }
//     return found;
//   }
//
//   bool Delete(const std::string& path)
//   {
//     try
//     {
//       if (std::filesystem::remove(path))
//       {
//         return true;
//       }
//       spdlog::error("File::Delete() failed to delete '{}', file does not
//       exist "
//                     "or could be deleted",
//                     path);
//       return false;
//     }
//     catch (const std::filesystem::filesystem_error& e)
//     {
//       spdlog::error("File::Delete() failed: {}", e.what());
//       return false;
//     }
//   }
// } // namespace vaeron::file
