/**
 * @file Pipeline.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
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
        pipeline_ = VK_NULL_HANDLE;
    }
} // namespace aeo::gfx
