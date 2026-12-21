/*
 * @file MeshLoader.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>
#include <Assets/MeshLoader.h>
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

        std::vector<gfx::Vertex> vertices;
        std::vector<uint32_t>    indices;

        fastgltf::Parser  parser;
        fastgltf::Options options = fastgltf::Options::LoadExternalBuffers;
        auto              asset   = parser.loadGltf(buffer.get(), file.parent_path(), options);

        if (asset.error() != fastgltf::Error::None) {
            logger::Get(logger::Channel::Renderer)
                .error("MeshLoader::LoadGlb() failed; '{}'", fastgltf::getErrorMessage(asset.error()));
        }

        for (const auto& mesh : asset->meshes) {
            for (const auto& primitive : mesh.primitives) {
                size_t size = vertices.size();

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

                        vertices.push_back(v);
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

                            vertices[static_cast<uint32_t>(size) + index].normal = normal;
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
                        indices.push_back(static_cast<uint32_t>(size) + index);
                    });
                }
            }
        }

        return gfx::MeshDesc{.vertices = vertices, .indices = indices};
    }

} // namespace aeo::editor

// redundant code!!!! obj files suck and are losers among all object file
// formats. i should not let these inside of my codebase ever again. legit just
// bunch of manual parsing. never doing this ever again
