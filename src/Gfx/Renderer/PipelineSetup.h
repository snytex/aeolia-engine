/**
 * @file PipelineSetup.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Gfx/Resources/Vertex.h>
#include <Gfx/Pipeline/DescriptorManager.h>
#include <Gfx/Pipeline/PipelineManager.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <Gfx/Resources/Vertex.h>
#include <vector>

namespace aeo::gfx::renderer {
    namespace {
        struct PipelineIDs {
            gfx::PipelineID test;
            gfx::PipelineID grid;
            gfx::PipelineID mesh;
            gfx::PipelineID sky;
        };

        inline PipelineIDs CreateAllPipelines(
            gfx::PipelineManager& pipelines,
            gfx::ShaderRegistry&  registry,
            VkFormat              colorFormat,
            VkFormat              depthFormat
        ) {
            // Description sequence
            gfx::PipelineDesc _testDesc;
            _testDesc.vertexShader     = registry.Module("TriangleTest.vert.spv");
            _testDesc.fragmentShader   = registry.Module("TriangleTest.frag.spv");
            _testDesc.vertexBindings   = {};
            _testDesc.vertexAttributes = {};
            _testDesc.colorFormats     = {colorFormat};
            _testDesc.depthFormat      = depthFormat;
            _testDesc.compareOp        = VK_COMPARE_OP_ALWAYS;
            _testDesc.depthWrite       = false;
            _testDesc.depthTest        = false;
            _testDesc.alphaBlend       = false;
            _testDesc.polygonMode      = VK_POLYGON_MODE_FILL;
            _testDesc.topology         = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
            _testDesc.cullMode         = VK_CULL_MODE_NONE;
            _testDesc.frontFace        = VK_FRONT_FACE_CLOCKWISE;

            gfx::PipelineDesc _gridDesc;
            _gridDesc.vertexShader     = registry.Module("Grid.vert.spv");
            _gridDesc.fragmentShader   = registry.Module("Grid.frag.spv");
            _gridDesc.vertexBindings   = {};
            _gridDesc.vertexAttributes = {};
            _gridDesc.colorFormats     = {colorFormat};
            _gridDesc.depthFormat      = depthFormat;
            _gridDesc.compareOp        = VK_COMPARE_OP_LESS;
            _gridDesc.depthWrite       = true;
            _gridDesc.depthTest        = true;
            _gridDesc.alphaBlend       = true;
            _gridDesc.polygonMode      = VK_POLYGON_MODE_FILL;
            _gridDesc.topology         = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            _gridDesc.cullMode         = VK_CULL_MODE_NONE;
            _gridDesc.frontFace        = VK_FRONT_FACE_CLOCKWISE;

            gfx::PipelineDesc _meshDesc;
            _meshDesc.vertexShader     = registry.Module("Mesh.vert.spv");
            _meshDesc.fragmentShader   = registry.Module("Mesh.frag.spv");
            _meshDesc.vertexBindings   = {{0, static_cast<uint32_t>(sizeof(gfx::Vertex)), VK_VERTEX_INPUT_RATE_VERTEX}};
            _meshDesc.vertexAttributes = {
                {0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0},
                {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(gfx::Vertex, normal)},
                {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(gfx::Vertex, uv)},
                {3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(gfx::Vertex, color)}
            };
            _meshDesc.colorFormats = {colorFormat};
            _meshDesc.depthFormat  = depthFormat;
            _meshDesc.compareOp    = VK_COMPARE_OP_LESS;
            _meshDesc.depthWrite   = true;
            _meshDesc.depthTest    = true;
            _meshDesc.polygonMode  = VK_POLYGON_MODE_FILL;
            _meshDesc.topology     = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            _meshDesc.cullMode     = VK_CULL_MODE_NONE;
            _meshDesc.frontFace    = VK_FRONT_FACE_CLOCKWISE;

            gfx::PipelineDesc _skyDesc;
            _skyDesc.vertexShader     = registry.Module("Sky.vert.spv");
            _skyDesc.fragmentShader   = registry.Module("Sky.frag.spv");
            _skyDesc.vertexBindings   = {};
            _skyDesc.vertexAttributes = {};
            _skyDesc.colorFormats     = {colorFormat};
            _skyDesc.depthFormat      = depthFormat;
            _skyDesc.compareOp        = VK_COMPARE_OP_LESS;
            _skyDesc.depthWrite       = true;
            _skyDesc.depthTest        = true;
            _skyDesc.alphaBlend       = true;
            _skyDesc.polygonMode      = VK_POLYGON_MODE_FILL;
            _skyDesc.topology         = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            _skyDesc.cullMode         = VK_CULL_MODE_NONE;
            _skyDesc.frontFace        = VK_FRONT_FACE_CLOCKWISE;

            // Creation sequence
            PipelineIDs ids{};

            ids.test = pipelines.Create(_testDesc);
            ids.grid = pipelines.Create(_gridDesc);
            ids.mesh = pipelines.Create(_meshDesc);
            ids.sky  = pipelines.Create(_skyDesc);

            return ids;
        }
    } // namespace
} // namespace aeo::gfx::renderer
