/*
 * @file Pipeline.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Pipeline/ShaderRegistry.h>
#include <filesystem>
#include <vector>
#include <volk.h>

namespace aeo::gfx {
    struct PipelineDesc {
        VkShaderModule vertexShader;
        VkShaderModule fragmentShader;

        std::vector<VkVertexInputBindingDescription>   vertexBindings;
        std::vector<VkVertexInputAttributeDescription> vertexAttributes;

        std::vector<VkFormat> colorFormats;
        VkFormat              depthFormat = VK_FORMAT_UNDEFINED;

        VkPrimitiveTopology topology;
        VkPolygonMode       polygonMode;
        VkCullModeFlags     cullMode;
        VkFrontFace         frontFace;
        bool                depthTest  = true;
        bool                depthWrite = true;
        bool                alphaBlend = false;
    };

    struct Pipeline {
        Pipeline() = default;
        Pipeline(VkDevice device, VkPipeline pipeline, VkPipelineLayout layout);
        ~Pipeline();

        Pipeline(const Pipeline&)            = delete;
        Pipeline& operator=(const Pipeline&) = delete;
        Pipeline(Pipeline&&) noexcept;
        Pipeline& operator=(Pipeline&&) noexcept;

        [[nodiscard]] VkPipeline       Handle() const noexcept { return pipeline_; }
        [[nodiscard]] VkPipelineLayout Layout() const noexcept { return layout_; }

    private:
        void Destroy() noexcept;

        VkDevice               device_   = VK_NULL_HANDLE;
        VkPipeline             pipeline_ = VK_NULL_HANDLE;
        VkPipelineLayout       layout_   = VK_NULL_HANDLE;
        VkPushConstantRange&   pushConstants_;
        VkDescriptorSetLayout& setLayout_;
    };
} // namespace aeo::gfx
