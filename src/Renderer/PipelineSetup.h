/*
 * @file PipelineSetup.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Resources/Vertex.h>
#include <Gfx/Pipeline/DescriptorManager.h>
#include <Gfx/Pipeline/PipelineManager.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <vector>

namespace aeo::renderer {
    namespace {
        constexpr gfx::DescriptorBinding kFrameBindings[] = {
            {.binding            = 0,
                .type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .descriptorCount = 1,
                .stages          = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT},
        };
    }

    inline std::vector<VkDescriptorPoolSize> framePoolSizes;

    inline void InitPipelineBuffers(const uint32_t framesInFlight) {
        const VkDescriptorPoolSize fps[] = {
            {.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = framesInFlight}
        };
        framePoolSizes.push_back(*fps);
    }

    struct PipelineIDs {
        gfx::PipelineID grid;
        gfx::PipelineID mesh;
    };

    inline PipelineIDs CreateAllPipelines(
        gfx::PipelineManager& pipelines,
        gfx::ShaderRegistry&  registry,
        VkFormat              colorFormat,
        VkFormat              depthFormat
    ) {
        // Description sequence
        gfx::PipelineDesc _gridDesc;
        _gridDesc.vertexShader     = registry.Module("Grid.vert.spv");
        _gridDesc.fragmentShader   = registry.Module("Grid.frag.spv");
        _gridDesc.vertexBindings   = {{0, sizeof(gfx::Vertex), VK_VERTEX_INPUT_RATE_VERTEX}};
        _gridDesc.vertexAttributes = {
            {0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0},
            {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(gfx::Vertex, position)},
            {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(gfx::Vertex, uv)},
            {3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(gfx::Vertex, color)}
        };
        _gridDesc.setLayouts   = {frameSetLayout};
        _gridDesc.colorFormats = {colorFormat};
        _gridDesc.depthFormat  = depthFormat;
        _gridDesc.topology     = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        _gridDesc.cullMode     = VK_CULL_MODE_NONE;
        _gridDesc.frontFace    = VK_FRONT_FACE_CLOCKWISE;

        gfx::PipelineDesc _meshDesc;
        _meshDesc.vertexShader     = registry.Module("Mesh.vert.spv");
        _meshDesc.fragmentShader   = registry.Module("Mesh.frag.spv");
        _meshDesc.vertexBindings   = {{0, sizeof(gfx::Vertex), VK_VERTEX_INPUT_RATE_VERTEX}};
        _meshDesc.vertexAttributes = {
            {0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0},
            {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(gfx::Vertex, position)},
            {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(gfx::Vertex, uv)},
            {3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(gfx::Vertex, color)}
        };
        _meshDesc.colorFormats = {colorFormat};
        _meshDesc.depthFormat  = depthFormat;
        _meshDesc.topology     = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        _meshDesc.cullMode     = VK_CULL_MODE_NONE;
        _meshDesc.frontFace    = VK_FRONT_FACE_CLOCKWISE;

        // Creation sequence
        PipelineIDs ids{};

        ids.grid = pipelines.Create(_gridDesc);
        ids.mesh = pipelines.Create(_meshDesc);

        return ids;
    }
} // namespace aeo::renderer
