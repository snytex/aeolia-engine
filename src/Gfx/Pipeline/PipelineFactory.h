/*
 * @file PipelineFactory.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>

namespace vaeron::gfx {
    namespace {
        struct GraphicsPipelineDesc {
            VkShaderModule vertexModule;
            VkShaderModule fragmentModule;

            VkFormat           colorFormat;
            VkCullModeFlagBits cullMode = VK_CULL_MODE_NONE;

            std::vector<VkPushConstantRange>   ranges;
            std::vector<VkDescriptorSetLayout> setLayouts;
        };
    } // namespace

    class Pipeline {
    public:
        Pipeline();
        ~Pipeline();

        Pipeline(const Pipeline&)            = delete;
        Pipeline& operator=(const Pipeline&) = delete;
        Pipeline(Pipeline&&) noexcept;
        Pipeline& operator=(Pipeline&&) noexcept;

        [[nodiscard]] VkPipeline       Handle() const noexcept { return pipeline_; }
        [[nodiscard]] VkPipelineLayout Layout() const noexcept { return layout_; }

    private:
        VkPipeline       pipeline_ = VK_NULL_HANDLE;
        VkPipelineLayout layout_   = VK_NULL_HANDLE;
    };

    class PipelineBuilder {
    public:
        PipelineBuilder();
        ~PipelineBuilder();

        PipelineBuilder(const PipelineBuilder&)                = delete;
        PipelineBuilder& operator=(const PipelineBuilder&)     = delete;
        PipelineBuilder(PipelineBuilder&&) noexcept            = delete;
        PipelineBuilder& operator=(PipelineBuilder&&) noexcept = delete;

        void BuildGraphicsPipeline(const GraphicsPipelineDesc& desc);

    private:
        std::vector<VkPipeline> pipelines_;
        VkPipelineCache         pipelineCache_ = VK_NULL_HANDLE;
    };
} // namespace vaeron::gfx
