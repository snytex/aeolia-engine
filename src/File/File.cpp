/*
 * @file File.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>
#include <File/File.h>
#include <File/FileInfo.h>
#include <fstream>
#include <chrono>
#include <fstream>
#include <algorithm>

namespace vaeron::file {
    bool Exists(const std::filesystem::path& path) {
        return std::filesystem::exists(path);
    }

    bool Delete(const std::filesystem::path& path) {
        try {
            if (std::filesystem::remove(path))
                return true;
            logger::Get(logger::Channel::Engine).error("file::Delete() failed to delete '{}'", path.string());
        } catch (const std::filesystem::filesystem_error& e) {
            logger::Get(logger::Channel::Engine).error("file::Delete() failed: '{}'", e.what());
        }
        return false;
    }

    size_t GetSize(const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            logger::Get(logger::Channel::Engine).error("file::GetSize() failed for '{}'", path.string());
            return 0;
        }
        return static_cast<size_t>(file.tellg());
    }

    bool Rename(const std::filesystem::path& oldPath, const std::filesystem::path& newPath) {
        if (!Exists(oldPath)) {
            logger::Get(logger::Channel::Engine)
                .error("file::Rename() failed; old Path '{}' does not exist", oldPath.string());
        }

        try {
            std::filesystem::rename(oldPath, newPath);
            return true;
        } catch (const std::filesystem::filesystem_error& e) {
            logger::Get(logger::Channel::Engine).error("file::Rename() failed: '{}'", e.what());
        }
        return false;
    }

    uint64_t GetLastModifiedTime(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine)
                .error("file::GetLastModifiedTime() failed; Path '{}' does not exist", path.string());
            return 0;
        }

        try {
            auto ftime      = std::filesystem::last_write_time(path);
            auto systemTime = std::chrono::clock_cast<std::chrono::system_clock>(ftime);
            return std::chrono::duration_cast<std::chrono::seconds>(systemTime.time_since_epoch()).count();
        } catch (const std::filesystem::filesystem_error& e) {
            logger::Get(logger::Channel::Engine).error("file::GetLastModifiedTime() failed: '{}'", e.what());
        }
        return 0;
    }

    std::string Read(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine).error("file::Read() failed; Path '{}' does not exist", path.string());
        }

        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            logger::Get(logger::Channel::Engine).error("file::Read() failed; Could not load file: '{}'", path.string());
        }

        const size_t size = file.tellg();
        file.seekg(0);

        std::vector<char> data;
        file.read(data.data(), size);

        file.close();

        std::string result;
        for (const auto& ch : data) {
            result.push_back(ch);
        }

        return result;
    }

    std::vector<std::string> ReadLines(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine)
                .error("file::ReadLines() failed; Path '{}' does not exist", path.string());
            return {};
        }

        std::ifstream file(path, std::ios::binary);
        if (!file) {
            logger::Get(logger::Channel::Engine)
                .error("file::ReadLines() failed; Could not load file: '{}'", path.string());
            return {};
        }

        std::vector<std::string> result;
        std::string              line;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            // spdlog::info("Pushing line: {}", line);
            result.push_back(line);
        }

        return result;
    }

    std::string GetName(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine)
                .error("file::GetName() failed; Path '{}' does not exist", path.string());
        }

        auto it = path.string().rfind('/') + 1;

        if (it == std::string::npos) {
            logger::Get(logger::Channel::Engine).error("file::GetName() failed; Invalid path: {}", path.string());
            return "";
        }

        return std::string(path.string().substr(it));
    }

    std::string GetExtension(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine)
                .error("file::GetExtension() failed; Path '{}' does not exist", path.string());
        }

        auto it = path.string().rfind('.');
        if (it == std::string::npos) {
            logger::Get(logger::Channel::Engine).error("file::GetExtension() failed; Invalid path: {}", path.string());
            return "";
        }

        return std::string(path.string().substr(it + 1));
    }

    std::filesystem::path GetParentDirectory(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine)
                .error("file::GetParentDirectory() failed; Path '{}' does not exist", path.string());
        }
        return path.parent_path();
    }

    FileInfo GetInfo(const std::filesystem::path& path) {
        return {
            .path = path.string(),
            .name = GetName(path),
            .ext  = GetExtension(path),
            .dir  = GetParentDirectory(path)
        };
    }

    std::string RemoveExtension(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine)
                .error("file::RemoveExtension() failed; Path '{}' does not exist", path.string());
        }

        auto it = path.string().rfind('.');
        if (it == std::string::npos) {
            logger::Get(logger::Channel::Engine)
                .error("file::RemoveExtension() failed; Invalid path: {}", path.string());
            return "";
        }
        return path.string().substr(0, it);
    }

    std::vector<FileInfo> IterateDirectory(
        const std::filesystem::path& directory,
        std::vector<std::string>     extensions
    ) {
        std::vector<FileInfo> result = {};

        std::filesystem::directory_iterator it(directory);
        for (const auto& entry : it) {
            std::string entryExt = GetExtension(entry.path());
            if (std::find(extensions.begin(), extensions.end(), entryExt) != extensions.end()) {
                result.push_back(GetInfo(entry.path()));
            } else {
            }
        }
        return result;
    }

    // --- Read a Spir-V Shader file ---------------------------------
    std::vector<uint32_t> ReadSpirv(const std::filesystem::path& path) {
        if (!Exists(path)) {
            logger::Get(logger::Channel::Engine)
                .error("file::ReadSpirv() failed; Path '{}' does not exist", path.string());
        }
        std::string fileExt = GetExtension(path);
        if (fileExt != "spv")
            logger::Get(logger::Channel::Engine)
                .error("file::ReadSpirv() failed; Not a SPIR-V file: '{}'", path.string());

        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file)
            vaeron::logger::Get(vaeron::logger::Channel::Engine)
                .error("file::ReadSpirv() failed; shader not found: '{}'", path.string());

        const auto size = static_cast<size_t>(file.tellg());
        if (size == 0 || size % 4 != 0)
            vaeron::logger::Get(vaeron::logger::Channel::Engine)
                .error("file::ReadSpirv() failed; Invalid SPIR-V file: '{}'", path.string());

        std::vector<uint32_t> code(size / 4);
        file.seekg(0);
        file.read(reinterpret_cast<char*>(code.data()), size);

        return code;
    }
} // namespace vaeron::file
