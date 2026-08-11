/**
 * @file VulkanContext.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#include "VulkanContext.h"
#include "core/Window.h"
#include "core/VulkanCheck.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <sn/io/log.hpp>
#include <sn/core/types.hpp>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <string>
#include <set>
#include <optional>

static VKAPI_ATTR auto VKAPI_CALL debugCallback
(
 VkDebugUtilsMessageSeverityFlagBitsEXT severity,
 VkDebugUtilsMessageTypeFlagsEXT type,
 const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
 void* pUserData
 )-> VkBool32
{
  if (severity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
    sn::warn("[vulkan] {}", pCallbackData->pMessage);
  else if (severity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    sn::err("[vulkan] {}", pCallbackData->pMessage);

  return VK_FALSE;
}

#if DEBUG
constexpr bool kEnableValidation = true;
#else
constexpr bool kEnableValidation = false;
#endif

const std::vector<const char*> kDeviceExtensions =
{
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME,
    VK_EXT_DEBUG_UTILS_EXTENSION_NAME
};

const std::vector<const char*> kValidationLayers =
{
  "VK_LAYER_KHRONOS_validation"
};

namespace gfx
{

struct QueueIndices
{
  std::optional<sn::u32> graphics;
  std::optional<sn::u32> present;
  bool complete() const { return graphics.has_value() && present.has_value(); }
};

static auto findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) -> QueueIndices
{
  QueueIndices idx;
  sn::u32 count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
  std::vector<VkQueueFamilyProperties> families(count);
  vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

  for (sn::u32 i = 0; i < count; ++i)
  {
    if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
      idx.graphics = i;

    VkBool32 present = VK_FALSE;
    vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &present);

    if (idx.present.has_value() && idx.graphics == idx.present)
    {
      idx.present = i;
      break;
    }
  }
  return idx;
}

static auto validationLayersAvailable() -> bool
{
  sn::u32 count = 0;
  vkEnumerateInstanceLayerProperties(&count, nullptr);
  std::vector<VkLayerProperties> available(count);
  vkEnumerateInstanceLayerProperties(&count, available.data());
  for (const char* wanted : kValidationLayers)
  {
    bool found = false;

    for (const auto& props : available)
    {
        if (strcmp(wanted, props.layerName) == 0)
        {
            found = true;
            break;
        }
    }

    if (!found)
    {
        sn::err("Validation layers not installed. Continuing without.");
        return false;
    }
  }
  return true;
}

static auto debugMessengerCreateInfo() -> VkDebugUtilsMessengerCreateInfoEXT
{
  VkDebugUtilsMessengerCreateInfoEXT ci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
  ci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
  ci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                   VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  ci.pfnUserCallback = debugCallback;
  return ci;
}

static auto deviceSuitable(VkPhysicalDevice device, VkSurfaceKHR surface) -> bool
{
  VkPhysicalDeviceProperties props{};
  vkGetPhysicalDeviceProperties(device, &props);
  if (props.apiVersion < VK_API_VERSION_1_3) return false;
  if (!findQueueFamilies(device, surface).complete()) return false;

  sn::u32 extCount = 0;
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, nullptr);
  std::vector<VkExtensionProperties> exts(extCount);
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, exts.data());
  std::set<std::string> required(kDeviceExtensions.begin(), kDeviceExtensions.end());

  for (const auto& e : exts) required.erase(e.extensionName);
  if (!required.empty()) return false;

  sn::u32 fmtCount = 0, modeCount = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &fmtCount, nullptr);
  vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &modeCount, nullptr);
  if (fmtCount == 0 || modeCount == 0) return false;

  VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
  VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
  f2.pNext = &f13;
  vkGetPhysicalDeviceFeatures2(device, &f2);
  return f13.dynamicRendering && f13.synchronization2;
}

// Class methods
VkContext::VkContext(Window& window, Engine& engine) : window_(window.getWindow()) { initVulkan(); }

auto VkContext::initVulkan() -> void
{
  if (volkInitialize() != VK_SUCCESS)
    throw std::runtime_error("Failed to initialize volk");

  createInstance();
  setupDebugMessenger();
  createSurface();
  pickPhysicalDevice();
  createDevice();
}

auto VkContext::createInstance() -> void
{
  // Check whether the device supports Vulkan 1.3
  sn::u32 apiVersion = 0;
  vkEnumerateInstanceVersion(&apiVersion);
  if (apiVersion < VK_API_VERSION_1_3)
    throw std::runtime_error("Vulkan 1.3 not supported on this machine");

  VkApplicationInfo info{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  info.pNext = nullptr;
  info.pApplicationName = "AlloyEngine Test";
  info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);

  // TODO: get these from the Engine class itself
  info.pEngineName = "Alloy Engine";
  info.engineVersion = VK_MAKE_VERSION(1, 0, 0);

  info.apiVersion = VK_API_VERSION_1_3;

  // enumerate device extensions
  sn::u32 glfwExtCount = 0;
  const char** glfwExts = glfwGetRequiredInstanceExtensions(&glfwExtCount);
  std::vector<const char*> extensions(glfwExts, glfwExts + glfwExtCount);

  VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ci.pNext = nullptr;
  ci.pApplicationInfo = &info;
  ci.enabledExtensionCount = static_cast<sn::u32>(extensions.size());
  ci.ppEnabledExtensionNames = extensions.data();

  ci.enabledLayerCount = static_cast<sn::u32>(kValidationLayers.size());
  ci.ppEnabledLayerNames = kValidationLayers.data();

  VK_CHECK(vkCreateInstance(&ci, nullptr, &instance_));
  sn::debug("Instance created at {}", instance_);
  volkLoadInstance(instance_);
}

auto VkContext::setupDebugMessenger() -> void
{
  if (!kEnableValidation) return;
  VkDebugUtilsMessengerCreateInfoEXT ci = debugMessengerCreateInfo();
  VK_CHECK(vkCreateDebugUtilsMessengerEXT(instance_, &ci, nullptr, &debugMessenger_));
  sn::debug("Debug Messenger created at {}", debugMessenger_);
}

auto VkContext::createSurface() -> void
{
  VK_CHECK(glfwCreateWindowSurface(instance_, window_, nullptr, &surface_));
  sn::debug("Surface created at {}", surface_);
}

auto VkContext::pickPhysicalDevice() -> void
{
  sn::u32 count = 0;
  vkEnumeratePhysicalDevices(instance_, &count, nullptr);
  std::vector<VkPhysicalDevice> devices(count);
  vkEnumeratePhysicalDevices(instance_, &count, devices.data());

  for (const auto& device : devices)
  {
    if (!deviceSuitable(device, surface_)) continue;
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(device, &props);
    if (device == VK_NULL_HANDLE || props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
    {
      physicalDevice_ = device;
      if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) break;
    }
  }

  if (physicalDevice_ == VK_NULL_HANDLE) throw std::runtime_error("couldn't find any GPU compatible with dynamic rendering + synchronization2");

  VkPhysicalDeviceProperties props{};
  vkGetPhysicalDeviceProperties(physicalDevice_, &props);
  sn::log("selected gpu: {}", props.deviceName);
}

auto VkContext::createDevice() -> void
{
  std::set<sn::u32> uniqueFamilies{graphicsFamily, presentFamily};
  std::vector<VkDeviceQueueCreateInfo> queueInfos;
  sn::f32 priority = 1.0f;
  for (sn::u32 fam : uniqueFamilies)
  {
    VkDeviceQueueCreateInfo deviceQueueCI{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    deviceQueueCI.pNext = nullptr;
    deviceQueueCI.queueCount = 1;
    deviceQueueCI.pQueuePriorities = &priority;
    deviceQueueCI.queueFamilyIndex = fam;
    queueInfos.push_back(deviceQueueCI);
  }

  VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
  f13.dynamicRendering = VK_TRUE;
  f13.synchronization2 = VK_TRUE;

  VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
  f2.pNext = &f13;

  VkDeviceCreateInfo ci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  ci.pNext = &f2;
  ci.queueCreateInfoCount = static_cast<sn::u32>(queueInfos.size());
  ci.pQueueCreateInfos = queueInfos.data();
  ci.enabledExtensionCount = static_cast<sn::u32>(kDeviceExtensions.size());
  ci.ppEnabledExtensionNames = kDeviceExtensions.data();
  
  VK_CHECK(vkCreateDevice(physicalDevice_, &ci, nullptr, &device_));
  sn::debug("Device created at {}", device_);
  volkLoadDevice(device_);
  vkGetDeviceQueue(device_, graphicsFamily, 0, &graphicsQueue);
  vkGetDeviceQueue(device_, presentFamily, 0, &presentQueue);
}

} // namespace gfx
