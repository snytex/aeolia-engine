/*
 * @file Context.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Backend/Vulkan/Context.h>
#include <Gfx/Backend/Vulkan/Check.h>
#include <Core/Logger.h>
#include <vulkan/vk_enum_string_helper.h>
#include <GLFW/glfw3.h>
#include <iterator>
#include <set>
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>

const std::vector<const char*> kInstanceExtensions = {
    VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
};

const std::vector<const char*> kDeviceExtensions = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

std::vector<const char*> validationLayers;

static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT      severity,
    VkDebugUtilsMessageTypeFlagsEXT             type,
    const VkDebugUtilsMessengerCallbackDataEXT* data,
    void*                                       userData
) {
    switch (severity) {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
            aeo::logger::Get(aeo::logger::Channel::Vulkan).warn("{}", data->pMessage);
            break;

        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
            aeo::logger::Get(aeo::logger::Channel::Vulkan).error("{}", data->pMessage);
            break;

        default:
            break;
    }
    return VK_FALSE;
}

namespace aeo::gfx {
    VkContext::VkContext(const VkContextDesc& desc) :
        applicationName_   (desc.applicationName),
        applicationVersion_(desc.applicationVersion),
        instanceExtensions_(desc.instanceExtensions) {
        VK_CHECK(volkInitialize());

        bool v = desc.enableValidation;

        if (v) {
            validationLayers.push_back("VK_LAYER_KHRONOS_validation");
        }
        logger::Get(logger::Channel::Vulkan).info("1.3, validation {}", v ? "on" : "off");

        CreateInstance();

        if (v)
            CreateDebugMessenger();

        surface_ = desc.createSurface(instance_);
        CreateDevice();
        CreateAllocator();

        depthFormat_ = FindDepthFormat();
        if (depthFormat_ == VK_FORMAT_UNDEFINED)
            logger::Get(logger::Channel::Vulkan).error("No supported depth format found");
    }
    VkContext::~VkContext() {
        Destroy();
    }

    VkContext::VkContext(VkContext&& o) noexcept :
        instance_      (std::exchange(o.instance_, VK_NULL_HANDLE)),
        debugMessenger_(std::exchange(o.debugMessenger_, VK_NULL_HANDLE)),
        surface_       (std::exchange(o.surface_, VK_NULL_HANDLE)),
        physicalDevice_(std::exchange(o.physicalDevice_, VK_NULL_HANDLE)),
        device_        (std::exchange(o.device_, VK_NULL_HANDLE)),
        allocator_     (std::exchange(o.allocator_, VK_NULL_HANDLE)),
        graphicsQueue_ (std::exchange(o.graphicsQueue_, VK_NULL_HANDLE)),
        presentQueue_  (std::exchange(o.presentQueue_, VK_NULL_HANDLE)),
        families_      (std::exchange(o.families_, {})) {}

    VkContext& VkContext::operator=(VkContext&& o) noexcept {
        if (this != &o) {
            std::swap(instance_, o.instance_);
            std::swap(debugMessenger_, o.debugMessenger_);
            std::swap(surface_, o.surface_);
            std::swap(physicalDevice_, o.physicalDevice_);
            std::swap(device_, o.device_);
            std::swap(allocator_, o.allocator_);
            std::swap(graphicsQueue_, o.graphicsQueue_);
            std::swap(presentQueue_, o.presentQueue_);
            std::swap(families_, o.families_);
        }
        return *this;
    }

    void VkContext::CreateInstance() {
        constexpr uint32_t kTargetApiVersion = VK_API_VERSION_1_3;
        uint32_t           apiVersion        = VK_API_VERSION_1_0;
        vkEnumerateInstanceVersion(&apiVersion);

        if (apiVersion < kTargetApiVersion) {
            logger::Get(logger::Channel::Vulkan)
                .error("Vulkan API version 1.3 required, but only version {} was found", apiVersion);
        }

        VkApplicationInfo applicationInfo{};
        applicationInfo.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        applicationInfo.pApplicationName   = applicationName_.c_str();
        applicationInfo.applicationVersion = applicationVersion_;
        applicationInfo.pEngineName        = "Aeolia Engine";
        applicationInfo.engineVersion      = VK_MAKE_VERSION(0, 1, 0);
        applicationInfo.apiVersion         = kTargetApiVersion;

        VkInstanceCreateInfo instanceCreateInfo{};
        instanceCreateInfo.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceCreateInfo.pApplicationInfo        = &applicationInfo;
        instanceCreateInfo.enabledExtensionCount   = static_cast<uint32_t>(instanceExtensions_.size());
        instanceCreateInfo.ppEnabledExtensionNames = instanceExtensions_.data();
        instanceCreateInfo.ppEnabledLayerNames     = validationLayers.data();
        instanceCreateInfo.enabledLayerCount       = static_cast<uint32_t>(validationLayers.size());

        VK_CHECK(vkCreateInstance(&instanceCreateInfo, nullptr, &instance_));
        logger::Get(logger::Channel::Vulkan).debug("Instance created", fmt::ptr(instance_));

        volkLoadInstance(instance_);
    }

    void VkContext::CreateDebugMessenger() {
        VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{};
        debugUtilsMessengerCreateInfoEXT.sType       = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        debugUtilsMessengerCreateInfoEXT.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
            | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        debugUtilsMessengerCreateInfoEXT.messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        debugUtilsMessengerCreateInfoEXT.pfnUserCallback = DebugCallback;

        VK_CHECK(
            vkCreateDebugUtilsMessengerEXT(instance_, &debugUtilsMessengerCreateInfoEXT, nullptr, &debugMessenger_)
        );
        logger::Get(logger::Channel::Vulkan).debug("Debug messenger created", fmt::ptr(debugMessenger_));
    }

    VkFormat VkContext::FindDepthFormat() const {
        std::vector<VkFormat> candidates =
            {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};

        for (const auto& format : candidates) {
            VkFormatProperties formatProperties{};
            vkGetPhysicalDeviceFormatProperties(physicalDevice_, format, &formatProperties);

            if (formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
                return format;
                logger::Get(logger::Channel::Vulkan).debug("Chosen depth format: {}", string_VkFormat(format));
            }
        }

        return VK_FORMAT_UNDEFINED;
    }

    QueueFamilies VkContext::FindQueueFamilies(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) const {
        if (surface == VK_NULL_HANDLE) {
            logger::Get(logger::Channel::Vulkan).error("Tried to access surface, but it was never created");
            return {};
        }

        QueueFamilies queueFamilies{};

        uint32_t familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, families.data());

        for (uint32_t i = 0; i < familyCount; ++i) {
            if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                queueFamilies.graphics = i;

            VkBool32 canPresent = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &canPresent);

            if (canPresent == VK_TRUE)
                queueFamilies.present = i;
        }
        return queueFamilies;
    }

    bool VkContext::DeviceSuitable(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) const {
        VkPhysicalDeviceProperties physicalDeviceProperties{};
        vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);

        if (physicalDeviceProperties.apiVersion < VK_API_VERSION_1_3)
            return false;

        QueueFamilies queueFamilies = FindQueueFamilies(physicalDevice, surface);
        if (!queueFamilies.Complete())
            return false;

        uint32_t extensionCount = 0;
        vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);
        std::vector<VkExtensionProperties> extensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, extensions.data());

        std::set<std::string> required(kDeviceExtensions.begin(), kDeviceExtensions.end());

        for (const auto& e : extensions)
            required.erase(e.extensionName);

        if (!required.empty())
            return false;

        uint32_t formatCount, presentModeCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr);

        if (formatCount == 0 || presentModeCount == 0)
            return false;

        VkPhysicalDeviceVulkan13Features vulkanFeatures13{};
        vulkanFeatures13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

        VkPhysicalDeviceFeatures2 features2{};
        features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features2.pNext = &vulkanFeatures13;

        vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);

        return vulkanFeatures13.dynamicRendering && vulkanFeatures13.synchronization2;
    }

    void VkContext::PickPhysicalDevice() {
        uint32_t physicalDeviceCount = 0;
        vkEnumeratePhysicalDevices(instance_, &physicalDeviceCount, nullptr);
        logger::Get(logger::Channel::Vulkan).debug("{} GPU(s) found", physicalDeviceCount);

        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        vkEnumeratePhysicalDevices(instance_, &physicalDeviceCount, physicalDevices.data());

        for (const auto& physicalDevice : physicalDevices) {
            if (!DeviceSuitable(physicalDevice, surface_))
                continue;
            VkPhysicalDeviceProperties physicalDeviceProperties{};
            vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);

            if (physicalDevice_ == VK_NULL_HANDLE
                || physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                physicalDevice_ = physicalDevice;
                if (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
                    break;
            }
        }

        if (physicalDevice_ == VK_NULL_HANDLE) {
            throw std::runtime_error(
                "VkContext::PickPhysicalDevice() failed; could not find any gpu compatible with dynamic rendering + synchronization2"
            );
        }

        VkPhysicalDeviceProperties physicalDeviceProperties{};
        vkGetPhysicalDeviceProperties(physicalDevice_, &physicalDeviceProperties);
        aeo::logger::Get(logger::Channel::Vulkan).info("GPU: {}", physicalDeviceProperties.deviceName);
    }

    void VkContext::CreateDevice() {
        PickPhysicalDevice();
        families_ = FindQueueFamilies(physicalDevice_, surface_);

        std::set<uint32_t>                   uniqueFamilies{families_.graphics, families_.present};
        std::vector<VkDeviceQueueCreateInfo> queueInfos;

        float priority = 1.0f;
        for (uint32_t family : uniqueFamilies) {
            VkDeviceQueueCreateInfo deviceQueueCI{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
            deviceQueueCI.pNext            = nullptr;
            deviceQueueCI.queueCount       = 1;
            deviceQueueCI.pQueuePriorities = &priority;
            deviceQueueCI.queueFamilyIndex = family;
            queueInfos.push_back(deviceQueueCI);
        }

        VkPhysicalDeviceVulkan13Features vulkanFeatures13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        vulkanFeatures13.dynamicRendering = VK_TRUE;
        vulkanFeatures13.synchronization2 = VK_TRUE;

        VkPhysicalDeviceFeatures2 features2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        features2.pNext = &vulkanFeatures13;

        VkDeviceCreateInfo deviceCreateInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        deviceCreateInfo.pNext                   = &features2;
        deviceCreateInfo.queueCreateInfoCount    = static_cast<uint32_t>(queueInfos.size());
        deviceCreateInfo.pQueueCreateInfos       = queueInfos.data();
        deviceCreateInfo.enabledExtensionCount   = static_cast<uint32_t>(kDeviceExtensions.size());
        deviceCreateInfo.ppEnabledExtensionNames = kDeviceExtensions.data();

        VK_CHECK(vkCreateDevice(physicalDevice_, &deviceCreateInfo, nullptr, &device_));
        aeo::logger::Get(logger::Channel::Vulkan).debug("Device created", fmt::ptr(device_));
        volkLoadDevice(device_);
        vkGetDeviceQueue(device_, families_.graphics, 0, &graphicsQueue_);
        vkGetDeviceQueue(device_, families_.present, 0, &presentQueue_);
    }

    void VkContext::CreateAllocator() {
        VmaAllocatorCreateInfo allocatorInfo{};
        allocatorInfo.vulkanApiVersion = apiVersion_;
        allocatorInfo.instance         = instance_;
        allocatorInfo.physicalDevice   = physicalDevice_;
        allocatorInfo.device           = device_;

        // pass the func pointers volk provides to VMA
        VmaVulkanFunctions functions{};
        VK_CHECK(vmaImportVulkanFunctionsFromVolk(&allocatorInfo, &functions));

        allocatorInfo.pVulkanFunctions = &functions;

        VK_CHECK(vmaCreateAllocator(&allocatorInfo, &allocator_));
        logger::Get(logger::Channel::Vulkan).debug("Allocator created", fmt::ptr(allocator_));
    }

    void VkContext::InitPipelineCache() {}

    void VkContext::Destroy() noexcept {
        if (allocator_) {
            vmaDestroyAllocator(allocator_);
            logger::Get(logger::Channel::Vulkan).debug("Allocator destroyed");
        }

        if (device_) {
            vkDestroyDevice(device_, nullptr);
            logger::Get(logger::Channel::Vulkan).debug("Device destroyed");
        }

        if (surface_) {
            vkDestroySurfaceKHR(instance_, surface_, nullptr);
            logger::Get(logger::Channel::Vulkan).debug("Surface destroyed");
        }

        if (debugMessenger_) {
            vkDestroyDebugUtilsMessengerEXT(instance_, debugMessenger_, nullptr);
            logger::Get(logger::Channel::Vulkan).debug("Debug messenger destroyed");
        }
        if (instance_) {
            vkDestroyInstance(instance_, nullptr);
            logger::Get(logger::Channel::Vulkan).debug("Instance destroyed");
        }
    }
} // namespace aeo::gfx
