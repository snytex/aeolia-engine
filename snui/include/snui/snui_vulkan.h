// snUI - Vulkan renderer backend.
//
// Built for apps that use dynamic rendering (Vulkan 1.3 or
// VK_KHR_dynamic_rendering): the renderer never begins a pass of its own, it
// records its draws into whatever vkCmdBeginRendering scope you have open.
#pragma once

#include "snui.h"

#include <vulkan/vulkan.h>

#include <memory>

namespace snui {

struct VulkanInitInfo {
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    // Used once, during construction, to upload the font atlas.
    VkQueue queue = VK_NULL_HANDLE;
    std::uint32_t queueFamily = 0;

    // Attachment formats of the rendering scope render() is called in. Leave
    // depth/stencil undefined when the scope has no such attachment.
    VkFormat colorFormat = VK_FORMAT_UNDEFINED;
    VkFormat depthFormat = VK_FORMAT_UNDEFINED;
    VkFormat stencilFormat = VK_FORMAT_UNDEFINED;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;

    // Upper bound on frames that can be in flight at once; geometry buffers
    // are cycled across this many render() calls.
    std::uint32_t framesInFlight = 2;
};

class VulkanRenderer {
public:
    // Throws std::runtime_error if a Vulkan object cannot be created.
    VulkanRenderer(const VulkanInitInfo& info, Context& context);
    // The device must be idle (no submitted frame still using the renderer).
    ~VulkanRenderer();
    VulkanRenderer(const VulkanRenderer&) = delete;
    VulkanRenderer& operator=(const VulkanRenderer&) = delete;

    // Records the overlay. Call once per frame, after Context::endFrame(),
    // between vkCmdBeginRendering and vkCmdEndRendering. Changes the bound
    // graphics pipeline, descriptor set 0, vertex/index buffers, viewport and
    // scissor.
    void render(VkCommandBuffer commandBuffer);

    // Rebuilds the pipeline, e.g. after the swapchain format changed. The
    // device must be idle.
    void setFormats(VkFormat colorFormat, VkFormat depthFormat = VK_FORMAT_UNDEFINED,
                    VkFormat stencilFormat = VK_FORMAT_UNDEFINED);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace snui
