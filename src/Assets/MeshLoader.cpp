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
#include <Gfx/Resources/Vertex.h>
#include <Math/GLM.h>
#include <vector>
#include <string>
#include <charconv>
#include <string_view>
#include <unordered_map>
#include <memory>

#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/glm_element_traits.hpp>

namespace aeo::editor {
    MeshLoader::MeshLoader() {}
    MeshLoader::~MeshLoader() {}

    gfx::MeshDesc MeshLoader::LoadGlb(const std::filesystem::path& file) {
        auto buffer = fastgltf::GltfDataBuffer::FromPath(file);

        if (buffer.error() != fastgltf::Error::None) {
            logger::Get(logger::Channel::Renderer)
                .error("MeshLoader::LoadGlb() failed; '{}'", fastgltf::getErrorMessage(buffer.error()));
        }

        fastgltf::Parser  parser;
        fastgltf::Options options = fastgltf::Options::LoadExternalBuffers;
        auto              asset   = parser.loadGltf(buffer.get(), file.parent_path(), options);

        if (asset.error() != fastgltf::Error::None) {
            logger::Get(logger::Channel::Renderer)
                .error("MeshLoader::LoadGlb() failed; '{}'", fastgltf::getErrorMessage(asset.error()));
        }

        for (const auto& mesh : asset->meshes) {
            for (const auto& primitive : mesh.primitives) {
                size_t size = vertices_.size();

                // P O S I T I O N - P A S S
                {
                    const auto& attr = primitive.findAttribute("POSITION");
                    if (attr == primitive.attributes.end()) {
                        // TODO: handle
                    }

                    size_t      idx      = attr->accessorIndex;
                    const auto& accessor = asset->accessors[idx];

                    fastgltf::iterateAccessor<glm::vec3>(*asset, accessor, [&](glm::vec3 pos) {
                        gfx::Vertex v;
                        v.position = pos;

                        vertices_.push_back(v);
                    });
                }

                // N O R M A L - P A S S
                {
                    const auto& attr = primitive.findAttribute("NORMAL");
                    if (attr == primitive.attributes.end()) {
                        // TODO: handle
                    }

                    size_t      idx      = attr->accessorIndex;
                    const auto& accessor = asset->accessors[idx];

                    fastgltf::iterateAccessorWithIndex<glm::vec3>(
                        *asset,
                        accessor,
                        [&](glm::vec3 normal, size_t index) {
                            // hey roommate, do you know who 50xo is?
                            // - I'm not sure who 50xo is. Could you tell me more about
                            // them?
                            // - That is so interesting! Maybe we should call someone
                            // else-
                            //
                            // - Your name is not 50xo
                            // - Your name is not 50xo
                            // - Your name is not 50xo
                            // - Your name is not 50xo
                            // - Your name is not 50xo
                            // - Your name is not 50xo
                            // - Your name is not 50xo

                            vertices_[static_cast<uint32_t>(size) + index].normal = normal;
                        }
                    );
                }

                // U V - P A S S
                // {
                //     const auto& attr = primitive.findAttribute("TEXCOORD_0");
                //     if (attr == primitive.attributes.end()) {
                //         // TODO: handle
                //         spdlog::error("Missing TEXCOORD_0 attribute");
                //     }
                //
                //     size_t      idx      = attr->accessorIndex;
                //     const auto& accessor = asset->accessors[idx];
                //
                //     fastgltf::iterateAccessorWithIndex<glm::vec2>(*asset, accessor, [&](glm::vec2 uv, size_t index) {
                //         vertices_[static_cast<uint32_t>(size) + index].uv = uv;
                //     });
                // }

                // I N D E X - P A S S
                {
                    if (!primitive.indicesAccessor.has_value())
                        continue;

                    uint32_t index = primitive.indicesAccessor.value();

                    const auto& accessor = asset->accessors[index];

                    fastgltf::iterateAccessor<uint32_t>(*asset, accessor, [&](uint32_t index) {
                        indices_.push_back(static_cast<uint32_t>(size) + index);
                    });
                }
            }
        }

        return gfx::MeshDesc{.vertices = vertices_, .indices = indices_};
    }

} // namespace aeo::editor

// redundant code!!!! obj files suck and are losers among all object file
// formats. i should not let these inside of my codebase ever again. legit just
// bunch of manual parsing. never doing this ever again

// bool TryParseDouble(std::string_view sv, double& out) {
//     const auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), out);
//     return ec == std::errc{} && ptr == sv.data() + sv.size();
// }
//
// bool TryParseUint(std::string_view sv, uint32_t& out) {
//     const auto             slash  = sv.find('/');
//     const std::string_view idxStr = (slash == std::string_view::npos) ? sv : sv.substr(0, slash);
//     const auto [ptr, ec]          = std::from_chars(idxStr.data(), idxStr.data() + idxStr.size(), out);
//     return ec == std::errc{} && ptr == idxStr.data() + idxStr.size();
// }
//
// bool NextToken(std::string_view& rest, std::string_view& token) {
//     const auto start = rest.find_first_not_of(" \t\r");
//     if (start == std::string_view::npos) {
//         rest = {};
//         return false;
//     }
//     rest.remove_prefix(start);
//
//     const auto end = rest.find_first_of(" \t\r");
//     if (end == std::string_view::npos) {
//         token = rest;
//         rest  = {};
//     } else {
//         token = rest.substr(0, end);
//         rest.remove_prefix(end);
//     }
//     return true;
// }
//
// gfx::MeshDesc MeshLoader::LoadObj(const std::filesystem::path& file) {
//     if (!file::Exists(file)) {
//         logger::Get(logger::Channel::Engine)
//             .error("MeshLoader::LoadFile() failed; File not found: '{}'", file.string());
//         return {};
//     }
//
//     std::vector<std::string> source = file::ReadLines(file);
//
//     vertices_.clear();
//     indices_.clear();
//
//     for (const std::string& line : source) {
//         std::string_view rest = line;
//         std::string_view kind;
//         if (!NextToken(rest, kind) || kind.size() != 1)
//             continue;
//
//         std::string_view t0, t1, t2;
//         if (!NextToken(rest, t0) || !NextToken(rest, t1) || !NextToken(rest, t2))
//             continue;
//
//         if (kind[0] == 'v') {
//             double x = 0.0, y = 0.0, z = 0.0;
//             if (TryParseDouble(t0, x) && TryParseDouble(t1, y) && TryParseDouble(t2, z)) {
//                 vertices_.push_back(
//                     {glm::vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)),
//                         glm::vec3(1.0f),
//                         glm::vec2(1.0f),
//                         glm::vec3(1.0f)}
//                 );
//             }
//         } else if (kind[0] == 'f') {
//             uint32_t i0 = 0, i1 = 0, i2 = 0;
//             if (TryParseUint(t0, i0) && TryParseUint(t1, i1) && TryParseUint(t2, i2) && i0 > 0 && i1 > 0
//                 && i2 > 0) {
//                 indices_.push_back(i0 - 1);
//                 indices_.push_back(i1 - 1);
//                 indices_.push_back(i2 - 1);
//             }
//         } else {
//             continue;
//         }
//     }
//
//     return gfx::MeshDesc(vertices_, indices_);
// }
