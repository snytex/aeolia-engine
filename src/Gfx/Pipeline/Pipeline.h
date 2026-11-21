/*
 * @file Pipeline.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <spdlog/spdlog.h>

#include <Gfx/Core/VulkanContext.h>
#include <glm/mat4x4.hpp>
#include <volk.h>
#include <cassert>
#include <vector>
#include <span>

namespace vaeron::gfx {
    struct GraphicsPipelineDesc {
        VkShaderModule vertexModule;
        VkShaderModule fragmentModule;
        VkFormat       colorFormat;

        std::vector<VkPushConstantRange>   ranges;
        std::vector<VkDescriptorSetLayout> setLayouts;
    };

    class Pipeline {
    public:
        Pipeline(const VkContext& ctx, const GraphicsPipelineDesc& desc);
        virtual ~Pipeline();

        Pipeline(const Pipeline&)            = delete;
        Pipeline& operator=(const Pipeline&) = delete;
        Pipeline(Pipeline&& o) noexcept;
        Pipeline& operator=(Pipeline&& o) noexcept;

        [[nodiscard]] VkPipeline       Handle() const noexcept { return pipeline_; }
        [[nodiscard]] VkPipelineLayout Layout() const noexcept { return layout_; }

        template <typename T> void PushConstants(VkCommandBuffer commandBuffer, const T& data, uint32_t offset = 0) {
            static_assert(std::is_trivially_copyable_v<T>);
            static_assert(sizeof(T) % 4 == 0);

            const uint32_t dataSize = static_cast<uint32_t>(sizeof(T));
            const uint32_t end      = offset + dataSize;

            VkShaderStageFlags stageFlags = 0;
            for (const VkPushConstantRange& r : ranges_) {
                if (offset < r.offset + r.size && r.offset < end)
                    stageFlags |= r.stageFlags;
            }
            assert(stageFlags != 0 && "No push constant range covers this data");

            vkCmdPushConstants(commandBuffer, layout_, stageFlags, offset, dataSize, &data);
        }

    private:
        void Create(const GraphicsPipelineDesc& desc);
        void Destroy();

        VkPipeline                         pipeline_   = VK_NULL_HANDLE;
        VkPipelineLayout                   layout_     = VK_NULL_HANDLE;
        std::vector<VkPushConstantRange>   ranges_     = {};
        std::vector<VkDescriptorSetLayout> setLayouts_ = {};

        const VkContext* ctx_ = nullptr;
    };
} // namespace vaeron::gfx
