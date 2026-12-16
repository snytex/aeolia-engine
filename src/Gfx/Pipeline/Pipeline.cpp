/*
 * @file Pipeline.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Pipeline/Pipeline.h>
#include <utility>

namespace aeo::gfx {
    Pipeline::Pipeline(VkDevice device, VkPipeline pipeline, VkPipelineLayout layout) :
        device_  (device),
        pipeline_(pipeline),
        layout_  (layout) {}

    Pipeline::~Pipeline() {
        Destroy();
    }

    Pipeline::Pipeline(Pipeline&& o) noexcept :
        device_  (std::exchange(o.device_, VK_NULL_HANDLE)),
        pipeline_(std::exchange(o.pipeline_, VK_NULL_HANDLE)),
        layout_  (std::exchange(o.layout_, VK_NULL_HANDLE)) {}

    Pipeline& Pipeline::operator=(Pipeline&& o) noexcept {
        if (this != &o) {
            Destroy();
            device_   = std::exchange(o.device_, VK_NULL_HANDLE);
            pipeline_ = std::exchange(o.pipeline_, VK_NULL_HANDLE);
            layout_   = std::exchange(o.layout_, VK_NULL_HANDLE);
        }
        return *this;
    }

    void Pipeline::Destroy() noexcept {
        if (device_ == VK_NULL_HANDLE)
            return;

        vkDestroyPipeline(device_, pipeline_, nullptr);
        vkDestroyPipelineLayout(device_, layout_, nullptr);
        pipeline_ = VK_NULL_HANDLE;
        layout_   = VK_NULL_HANDLE;
    }
} // namespace aeo::gfx
