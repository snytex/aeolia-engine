/*
 * @file PipelineManager.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Pipeline/Pipeline.h>
#include <unordered_map>
#include <string>

namespace aeo::gfx {
    enum class PipelineID : uint32_t {
    };

    class PipelineManager {
    public:
        PipelineManager(VkDevice device, uint32_t framesInFlight);
        ~PipelineManager() = default;

        PipelineManager(const PipelineManager&)                = delete;
        PipelineManager& operator=(const PipelineManager&)     = delete;
        PipelineManager(PipelineManager&&) noexcept            = delete;
        PipelineManager& operator=(PipelineManager&&) noexcept = delete;

        [[nodiscard]] PipelineID      Create(PipelineDesc desc);
        [[nodiscard]] const Pipeline& GetByID(PipelineID id) const;

        [[nodiscard]] VkPipelineLayout SharedLayout() const { return sharedLayout_; }
        void                           SetSharedLayout(VkPipelineLayout layout) { sharedLayout_ = layout; };

        void                     Bind(VkCommandBuffer cmd, const Pipeline& pipeline) const;
        PipelineID               Rebuild(PipelineID id);
        std::vector<std::string> RebuildAll();

        template <typename T>
        void PushConstants(VkCommandBuffer cmd, const Pipeline& pipeline, T& data, uint32_t offset) {
            vkCmdPushConstants(cmd, pipeline.Layout(), VK_SHADER_STAGE_VERTEX_BIT, offset, sizeof(T), &data);
        }

    private:
        VkDevice       device_         = VK_NULL_HANDLE;
        const uint32_t framesInFlight_ = 0;

        std::unordered_map<PipelineID, VkGraphicsPipelineCreateInfo> pipelineInfos_;
        std::unordered_map<PipelineID, Pipeline>                     pipelines_;
        VkPipelineLayout                                             sharedLayout_ = VK_NULL_HANDLE;

        uint32_t nextId_ = 1;
    };

} // namespace aeo::gfx
