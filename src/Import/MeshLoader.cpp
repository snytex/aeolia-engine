/*
 * @file MeshLoader.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Data/Format.h>
#include <Utils/Logger.h>
#include <Import/MeshLoader.h>
#include <Gfx/Resources/Vertex.h>
#include <Scene/Model.h>
#include <Math/GLM.h>
#include <vector>

#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/glm_element_traits.hpp>

namespace aeo::scene {
    MeshLoader::MeshLoader(gfx::VkContext& ctx) : ctx_(&ctx) {}
    MeshLoader::~MeshLoader() {}

    // TODO: Clean this up and seperate it into subfunctions!!!!!!!!!!!!
    scene::Model MeshLoader::Load(const std::filesystem::path& file) {
        auto buffer = fastgltf::GltfDataBuffer::FromPath(file);

        if (buffer.error() != fastgltf::Error::None) {
            logger::Get(logger::Channel::Renderer)
                .error("MeshLoader::LoadGlb() failed; '{}'", fastgltf::getErrorMessage(buffer.error()));
        }

        constexpr auto supportedExtensions = fastgltf::Extensions::KHR_mesh_quantization
            | fastgltf::Extensions::KHR_texture_transform | fastgltf::Extensions::KHR_materials_unlit
            | fastgltf::Extensions::KHR_meshopt_compression | fastgltf::Extensions::EXT_texture_webp;

        fastgltf::Parser  parser(supportedExtensions);
        fastgltf::Options options = fastgltf::Options::LoadExternalBuffers;
        auto              asset   = parser.loadGltf(buffer.get(), file.parent_path(), options);

        if (asset.error() != fastgltf::Error::None) {
            logger::Get(logger::Channel::Renderer)
                .error("MeshLoader::LoadGlb() failed; '{}'", fastgltf::getErrorMessage(asset.error()));
        }

        scene::Model model;

        for (size_t i = 0; i < asset->meshes.size(); ++i) {
            std::vector<gfx::Vertex> vertices;
            std::vector<uint32_t>    indices;

            const auto mesh = asset->meshes[i];

            for (const auto& primitive : mesh.primitives) {
                const auto baseVertex = static_cast<uint32_t>(vertices.size());

                // P O S I T I O N - P A S S
                {
                    const auto& attr = primitive.findAttribute("POSITION");
                    if (attr != primitive.attributes.end()) {
                        size_t      idx      = attr->accessorIndex;
                        const auto& accessor = asset->accessors[idx];

                        vertices.resize(baseVertex + accessor.count);
                        fastgltf::iterateAccessorWithIndex<glm::vec3>(
                            *asset,
                            accessor,
                            [&](glm::vec3 pos, size_t index) { vertices[baseVertex + index].position = pos; }
                        );
                    }
                }

                // N O R M A L - P A S S
                {
                    const auto& attr = primitive.findAttribute("NORMAL");
                    if (attr != primitive.attributes.end()) {
                        size_t      idx      = attr->accessorIndex;
                        const auto& accessor = asset->accessors[idx];

                        fastgltf::iterateAccessorWithIndex<glm::vec3>(
                            *asset,
                            accessor,
                            [&](glm::vec3 normal, size_t index) {
                                vertices[baseVertex + index].normal = normal;
                                // vertices[static_cast<uint32_t>(size) + index].normal = normal;
                            }
                        );
                    }
                }

                // U V - P A S S
                {
                    const auto& attr = primitive.findAttribute("TEXCOORD_0");
                    if (attr != primitive.attributes.end()) {
                        size_t      idx      = attr->accessorIndex;
                        const auto& accessor = asset->accessors[idx];

                        fastgltf::iterateAccessorWithIndex<glm::vec2>(
                            *asset,
                            accessor,
                            [&](glm::vec2 uv, size_t index) { vertices[baseVertex + index].uv = uv; }
                        );
                    }
                }

                // I N D E X - P A S S
                {
                    if (!primitive.indicesAccessor.has_value())
                        continue;

                    uint32_t    index    = primitive.indicesAccessor.value();
                    const auto& accessor = asset->accessors[index];

                    fastgltf::iterateAccessor<uint32_t>(*asset, accessor, [&](uint32_t index) {
                        // indices.push_back(static_cast<uint32_t>(size) + index);
                        indices.push_back(baseVertex + index);
                    });
                }
            }
            model.meshes.PushBack(gfx::Mesh(*ctx_, {vertices, indices}));
        }

        for (const auto& node : asset->nodes) {
            scene::Node n;

            // get all child nodes
            for (const auto child : node.children) {
                n.childNodes.push_back(static_cast<scene::NodeID>(child));
            }

            // get local transform matrix
            const auto& localTransform = fastgltf::getLocalTransformMatrix(node);
            n.localMatrix              = glm::make_mat4(localTransform.data());

            // add mesh ids
            if (node.meshIndex.has_value()) {
                n.meshID.emplace(static_cast<gfx::MeshID>(node.meshIndex.value()));
            }

            model.nodes.push_back(n);
        }

        if (!asset->scenes.empty()) {
            const size_t sceneIndex = asset->defaultScene.value_or(0);

            for (const auto root : asset->scenes[sceneIndex].nodeIndices)
                model.rootNodes.push_back(static_cast<scene::NodeID>(root));
        }

        model.modelMatrix = glm::mat4(1.0f);
        model.UpdateWorldMatrices();

        return model;
    }
} // namespace aeo::scene

// redundant code!!!! obj files suck and are losers among all object file
// formats. i should not let these inside of my codebase ever again. legit just
// bunch of manual parsing. never doing this ever again
