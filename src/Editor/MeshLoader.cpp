/*
 * @file MeshLoader.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>
#include <Editor/MeshLoader.h>
#include <Math/GLM.h>
#include <vector>
#include <string>
#include <regex>
#include <charconv>
#include <string_view>

namespace vaeron::editor {
    MeshLoader::MeshLoader() {}
    MeshLoader::~MeshLoader() {}

    bool TryParseDouble(std::string_view sv, double& out) {
        const auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), out);
        return ec == std::errc{} && ptr == sv.data() + sv.size();
    }

    bool TryParseUint(std::string_view sv, uint32_t& out) {
        const auto             slash  = sv.find('/');
        const std::string_view idxStr = (slash == std::string_view::npos) ? sv : sv.substr(0, slash);
        const auto [ptr, ec]          = std::from_chars(idxStr.data(), idxStr.data() + idxStr.size(), out);
        return ec == std::errc{} && ptr == idxStr.data() + idxStr.size();
    }

    bool NextToken(std::string_view& rest, std::string_view& token) {
        const auto start = rest.find_first_not_of(" \t\r");
        if (start == std::string_view::npos) {
            rest = {};
            return false;
        }
        rest.remove_prefix(start);

        const auto end = rest.find_first_of(" \t\r");
        if (end == std::string_view::npos) {
            token = rest;
            rest  = {};
        } else {
            token = rest.substr(0, end);
            rest.remove_prefix(end);
        }
        return true;
    }

    gfx::MeshDesc MeshLoader::LoadFile(const std::filesystem::path& file) {
        if (!file::Exists(file)) {
            logger::Get(logger::Channel::Engine)
                .error("MeshLoader::LoadFile() failed; File not found: '{}'", file.string());
            return {};
        }

        std::vector<std::string> source = file::ReadLines(file);

        vertices_.clear();
        indices_.clear();

        for (const std::string& line : source) {
            std::string_view rest = line;
            std::string_view kind;
            if (!NextToken(rest, kind) || kind.size() != 1)
                continue;

            std::string_view t0, t1, t2;
            if (!NextToken(rest, t0) || !NextToken(rest, t1) || !NextToken(rest, t2))
                continue;

            if (kind[0] == 'v') {
                double x = 0.0, y = 0.0, z = 0.0;
                if (TryParseDouble(t0, x) && TryParseDouble(t1, y) && TryParseDouble(t2, z)) {
                    vertices_.push_back(
                        {glm::vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)),
                            glm::vec3(1.0f),
                            glm::vec2(1.0f),
                            glm::vec3(1.0f)}
                    );

                    spdlog::info("Pushed vertices: ({} {} {})", t0, t1, t2);
                }
            } else if (kind[0] == 'f') {
                uint32_t i0 = 0, i1 = 0, i2 = 0;
                if (TryParseUint(t0, i0) && TryParseUint(t1, i1) && TryParseUint(t2, i2) && i0 > 0 && i1 > 0
                    && i2 > 0) {
                    indices_.push_back(i0 - 1);
                    indices_.push_back(i1 - 1);
                    indices_.push_back(i2 - 1);

                    spdlog::info("Pushed indices: ({} {} {})", i0, i1, i2);
                }
            } else {
                continue;
            }
        }

        return gfx::MeshDesc(vertices_, indices_);
    }

} // namespace vaeron::editor
