/*
 * @file VulkanContext.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <volk.h> // VK_NO_PROTOTYPES / GLFW_INCLUDE_NONE are set in CMake
#include <vk_mem_alloc.h>
#include <cstdint>
#include <functional>
#include <span>
#include <string>

namespace vaeron::gfx {
    struct QueueFamilies {
        static constexpr uint32_t kInvalid = UINT32_MAX;

        uint32_t graphics = kInvalid;
        uint32_t present  = kInvalid;

        [[nodiscard]] bool Complete() const noexcept { return graphics != kInvalid && present != kInvalid; }
    };

    struct VkContextDesc {
        const std::string&                      applicationName;
        const uint32_t                          applicationVersion;
        std::vector<const char*>                instanceExtensions;
        std::function<VkSurfaceKHR(VkInstance)> createSurface;

#ifdef NDEBUG
        bool enableValidation = false;
#else
        bool enableValidation = true;
#endif
    };

    class VkContext {
    public:
        explicit VkContext(const VkContextDesc& desc);
        ~VkContext();

        VkContext(const VkContext&)            = delete;
        VkContext& operator=(const VkContext&) = delete;
        VkContext(VkContext&& o) noexcept;
        VkContext& operator=(VkContext&& o) noexcept;

        [[nodiscard]] VkInstance           Instance() const noexcept { return instance_; }
        [[nodiscard]] VkSurfaceKHR         Surface() const noexcept { return surface_; }
        [[nodiscard]] VkPhysicalDevice     PhysicalDevice() const noexcept { return physicalDevice_; }
        [[nodiscard]] VkDevice             Device() const noexcept { return device_; }
        [[nodiscard]] VmaAllocator         Allocator() const noexcept { return allocator_; }
        [[nodiscard]] VkQueue              GraphicsQueue() const noexcept { return graphicsQueue_; }
        [[nodiscard]] VkQueue              PresentQueue() const noexcept { return presentQueue_; }
        [[nodiscard]] const QueueFamilies& Families() const noexcept { return families_; }
        [[nodiscard]] VkPipelineCache      PipelineCache() const noexcept { return pipelineCache_; }
        [[nodiscard]] VkFormat             DepthFormat() const noexcept { return depthFormat_; }

    private:
        void CreateInstance();
        void CreateDebugMessenger();
        void PickPhysicalDevice();
        void CreateDevice();
        void CreateAllocator();
        void InitPipelineCache();
        void SavePipelineCache();
        void Destroy() noexcept;

        [[nodiscard]] VkFormat      FindDepthFormat() const;
        [[nodiscard]] QueueFamilies FindQueueFamilies(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) const;
        [[nodiscard]] bool          DeviceSuitable(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) const;

        std::string                  applicationName_;
        uint32_t                     applicationVersion_ = 0;
        std::span<const char* const> instanceExtensions_;
        VkInstance                   instance_       = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT     debugMessenger_ = VK_NULL_HANDLE;
        VkSurfaceKHR                 surface_        = VK_NULL_HANDLE;
        VkPhysicalDevice             physicalDevice_ = VK_NULL_HANDLE; // not owned, no destroy
        VkDevice                     device_         = VK_NULL_HANDLE;
        VmaAllocator                 allocator_      = VK_NULL_HANDLE;
        VkQueue                      graphicsQueue_  = VK_NULL_HANDLE; // owned by device_
        VkQueue                      presentQueue_   = VK_NULL_HANDLE; // owned by device_
        QueueFamilies                families_{};
        VkPipelineCache              pipelineCache_ = VK_NULL_HANDLE;
        VkFormat                     depthFormat_   = {};

        const uint32_t apiVersion_ = VK_API_VERSION_1_3;
    };

} // namespace vaeron::gfx
