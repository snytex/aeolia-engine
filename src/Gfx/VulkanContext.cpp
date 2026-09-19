/**
 * @file VulkanContext.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#define VOLK_IMPLEMENTATION
#define GLFW_INCLUDE_VULKAN

#include "VulkanContext.h"
#include "Core/Window.h"
#include "Core/VulkanCheck.h"
#include "Utils/Logger.h"

#include <GLFW/glfw3.h>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <string>
#include <set>
#include <optional>

using f32 = float;
using f64 = double;

static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT type,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData)
{
  switch (severity)
  {
  case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
    vaeron::logger::Get("Vulkan")->warn("{}", pCallbackData->pMessage);
    break;

  case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
    vaeron::logger::Get("Vulkan")->error("{}", pCallbackData->pMessage);
    break;

  default:
    break;
  }

  return VK_FALSE;
}

#if DEBUG
constexpr bool kEnableValidation = true;
#else
constexpr bool kEnableValidation = false;
#endif

const std::vector<const char*> kDeviceExtensions = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME,
};

const std::vector<const char*> kValidationLayers = {
    "VK_LAYER_KHRONOS_validation"};

namespace vaeron::gfx
{
  static bool ValidationLayersAvailable()
  {
    uint32_t count = 0;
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
        vaeron::logger::Get("Vulkan")->error(
            "Validation layers not installed. Continuing without.");
        return false;
      }
    }
    return true;
  }

  static VkDebugUtilsMessengerCreateInfoEXT DebugMessengerCreateInfo()
  {
    VkDebugUtilsMessengerCreateInfoEXT ci{
        VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    ci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    ci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                     VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                     VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    ci.pfnUserCallback = DebugCallback;
    return ci;
  }

  bool VkContext::DeviceSuitable(VkPhysicalDevice device, VkSurfaceKHR surface)
  {

    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(device, &props);
    if (props.apiVersion < VK_API_VERSION_1_3)
      return false;

    if (!VkContext::FindQueueFamilies(device, surface).Complete())
      return false;

    uint32_t extCount = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, nullptr);
    std::vector<VkExtensionProperties> exts(extCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount,
                                         exts.data());
    std::set<std::string> required(kDeviceExtensions.begin(),
                                   kDeviceExtensions.end());

    for (const auto& e : exts)
      required.erase(e.extensionName);
    if (!required.empty())
      return false;

    uint32_t fmtCount = 0, modeCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &fmtCount, nullptr);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &modeCount,
                                              nullptr);
    if (fmtCount == 0 || modeCount == 0)
      return false;

    VkPhysicalDeviceVulkan13Features f13{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &f13;
    vkGetPhysicalDeviceFeatures2(device, &f2);

    return f13.dynamicRendering && f13.synchronization2;
  }

  // Class methods
  VkContext::VkContext(Window& window)
      : m_glfwWindow(window.GetWindow()), m_window(window)
  {
    InitVulkan();
  }
  VkContext::~VkContext() = default;

  void VkContext::InitVulkan()
  {
    if (volkInitialize() != VK_SUCCESS)
      throw std::runtime_error("Failed to initialize volk");

    CreateInstance();
    SetupDebugMessenger();
    CreateSurface();
    PickPhysicalDevice();
    CreateDevice();
  }

  void VkContext::CreateInstance()
  {
    // Check whether the device supports Vulkan 1.3
    uint32_t apiVersion = 0;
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

    // enumerate instance extensions
    uint32_t glfwExtCount = 0;
    const char** glfwExts = glfwGetRequiredInstanceExtensions(&glfwExtCount);
    std::vector<const char*> extensions(glfwExts, glfwExts + glfwExtCount);

#ifdef DEBUG
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif

    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pNext = nullptr;
    ci.pApplicationInfo = &info;
    ci.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    ci.ppEnabledExtensionNames = extensions.data();

    ci.enabledLayerCount = static_cast<uint32_t>(kValidationLayers.size());
    ci.ppEnabledLayerNames = kValidationLayers.data();

    VK_CHECK(vkCreateInstance(&ci, nullptr, &m_instance));
    vaeron::logger::Get("Vulkan")->info("Instance created at {}",
                                        fmt::ptr(m_instance));
    volkLoadInstance(m_instance);
  }

  void VkContext::SetupDebugMessenger()
  {
    if (!kEnableValidation)
      return;
    VkDebugUtilsMessengerCreateInfoEXT ci = DebugMessengerCreateInfo();
    VK_CHECK(vkCreateDebugUtilsMessengerEXT(m_instance, &ci, nullptr,
                                            &m_debugMessenger));
    vaeron::logger::Get("Vulkan")->info("Debug Messenger created at {}",
                                        fmt::ptr(m_debugMessenger));
  }

  void VkContext::CreateSurface()
  {
    VK_CHECK(
        glfwCreateWindowSurface(m_instance, m_glfwWindow, nullptr, &m_surface));
    vaeron::logger::Get("Vulkan")->info("Surface created at {}",
                                        fmt::ptr(m_surface));
  }

  void VkContext::PickPhysicalDevice()
  {
    vaeron::logger::Get("Vulkan")->info("Enumerating physical devices");
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(m_instance, &count, nullptr);
    vaeron::logger::Get("Vulkan")->info("{} devices found", count);
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(m_instance, &count, devices.data());

    for (const auto& device : devices)
    {
      if (!DeviceSuitable(device, m_surface))
        continue;
      VkPhysicalDeviceProperties props{};
      vkGetPhysicalDeviceProperties(device, &props);

      if (m_physicalDevice == VK_NULL_HANDLE ||
          props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
      {
        m_physicalDevice = device;
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
          break;
      }
    }

    if (m_physicalDevice == VK_NULL_HANDLE)
      throw std::runtime_error("couldn't find any GPU compatible with dynamic "
                               "rendering + synchronization2");

    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(m_physicalDevice, &props);
    vaeron::logger::Get("Vulkan")->info("Selected GPU: {}", props.deviceName);
  }

  void VkContext::CreateDevice()
  {
    std::set<uint32_t> uniqueFamilies{m_graphicsFamily, m_presentFamily};
    std::vector<VkDeviceQueueCreateInfo> queueInfos;
    f32 priority = 1.0f;
    for (uint32_t fam : uniqueFamilies)
    {
      VkDeviceQueueCreateInfo deviceQueueCI{
          VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
      deviceQueueCI.pNext = nullptr;
      deviceQueueCI.queueCount = 1;
      deviceQueueCI.pQueuePriorities = &priority;
      deviceQueueCI.queueFamilyIndex = fam;
      queueInfos.push_back(deviceQueueCI);
    }

    VkPhysicalDeviceVulkan13Features f13{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.dynamicRendering = VK_TRUE;
    f13.synchronization2 = VK_TRUE;

    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &f13;

    VkDeviceCreateInfo ci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    ci.pNext = &f2;
    ci.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
    ci.pQueueCreateInfos = queueInfos.data();
    ci.enabledExtensionCount = static_cast<uint32_t>(kDeviceExtensions.size());
    ci.ppEnabledExtensionNames = kDeviceExtensions.data();

    VK_CHECK(vkCreateDevice(m_physicalDevice, &ci, nullptr, &m_device));
    vaeron::logger::Get("Vulkan")->info("Device created at {}",
                                        fmt::ptr(m_device));
    volkLoadDevice(m_device);
    vkGetDeviceQueue(m_device, m_graphicsFamily, 0, &m_graphicsQueue);
    vkGetDeviceQueue(m_device, m_presentFamily, 0, &m_presentQueue);
  }

  VkContext::QueueIndices VkContext::FindQueueFamilies(VkPhysicalDevice device,
                                                       VkSurfaceKHR surface)
  {
    QueueIndices idx;
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

    for (uint32_t i = 0; i < count; ++i)
    {
      if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
      {
        idx.graphics = i;
      }

      VkBool32 present = VK_FALSE;
      vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &present);

      if (present == VK_TRUE)
      {
        idx.present = i;
      }
    }

    return idx;
  }

  void VkContext::Cleanup()
  {
    vkDestroyDevice(m_device, nullptr);
    vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    vkDestroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger, nullptr);
    vkDestroyInstance(m_instance, nullptr);
  }
} // namespace vaeron::gfx
