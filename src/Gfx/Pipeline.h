/**
 * @file Pipeline.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/VulkanContext.h>
#include <volk.h>
#include <filesystem>
#include <vector>
#include <fstream>

namespace {
    std::vector<uint32_t> ReadSpirv(const std::filesystem::path& path);
}

namespace vaeron::gfx {
    struct GraphicsPipelineDesc {
        std::filesystem::path vertShader;
        std::filesystem::path fragShader;
        VkFormat              colorFormat;

        VkPushConstantRange pushConstantRange{};
    };

    class Pipeline {
    public:
        explicit Pipeline(const VkContext& ctx, const GraphicsPipelineDesc& desc);
        virtual ~Pipeline();

        Pipeline(const Pipeline&) noexcept            = delete;
        Pipeline& operator=(const Pipeline&) noexcept = delete;
        Pipeline(Pipeline&& o) noexcept;
        Pipeline& operator=(Pipeline&& o) noexcept;

        [[nodiscard]] VkPipeline       Handle() const noexcept { return pipeline_; }
        [[nodiscard]] VkPipelineLayout Layout() const noexcept { return layout_; }

    private:
        void Create(const GraphicsPipelineDesc& desc);
        void Destroy();

        VkPipeline       pipeline_ = VK_NULL_HANDLE;
        VkPipelineLayout layout_   = VK_NULL_HANDLE;

        const VkContext* ctx_ = nullptr;
    };
} // namespace vaeron::gfx
