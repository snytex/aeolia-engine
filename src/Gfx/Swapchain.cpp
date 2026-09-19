/**
 * @file Swapchain.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Core/VulkanCheck.h"
#include "Gfx/Swapchain.h"
#include "Utils/Logger.h"

#include <algorithm>
#include <limits>

constexpr int kMaxFramesInFlight = 2;

namespace
{
  VkSurfaceFormatKHR
  ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats,
                      const vaeron::gfx::SwapchainConfig& config)
  {
    for (const auto& format : availableFormats)
    {
      if (format.format == config.preferredFormat.format &&
          format.colorSpace == config.preferredFormat.colorSpace)
      {
        return format;
      }
    }
    return availableFormats[0];
  }

  VkPresentModeKHR
  ChoosePresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes,
                    VkPresentModeKHR preferredMode)
  {
    for (const auto& mode : availablePresentModes)
    {
      if (mode == preferredMode)
      {
        return mode;
      }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
  }
} // namespace

namespace vaeron::gfx
{
  Swapchain::Swapchain(Window& window, VkContext& context,
                       SwapchainConfig config)
      : m_window(window), m_context(context), m_config(config)
  {
    CreateSwapchain(m_config);
    CreateImageViews();
    CreateSyncObjects();
  }

  Swapchain::~Swapchain()
  {
    Cleanup();
  }

  VkExtent2D Swapchain::ChooseSurfaceExtent()
  {
    VkPhysicalDevice physicalDevice = m_context.GetPhysicalDevice();
    VkSurfaceKHR surface = m_context.GetSurface();
    GLFWwindow* window = m_window.GetWindow();

    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface,
                                              &capabilities);

    VkExtent2D extent = capabilities.currentExtent;
    if (extent.width == std::numeric_limits<uint32_t>::max())
    {
      int32_t width = 0, height = 0;
      glfwGetFramebufferSize(window, &width, &height);
      extent.width = std::clamp(static_cast<uint32_t>(width),
                                capabilities.minImageExtent.width,
                                capabilities.maxImageExtent.width);
      extent.height = std::clamp(static_cast<uint32_t>(height),
                                 capabilities.minImageExtent.height,
                                 capabilities.maxImageExtent.height);
    }
    return extent;
  }

  void Swapchain::CreateSwapchain(SwapchainConfig& config)
  {
    // Local variables
    VkPhysicalDevice physicalDevice = m_context.GetPhysicalDevice();
    VkSurfaceKHR surface = m_context.GetSurface();
    VkDevice device = m_context.GetDevice();

    // Format & Present mode
    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount,
                                         nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount,
                                         formats.data());

    uint32_t modeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface,
                                              &modeCount, nullptr);
    std::vector<VkPresentModeKHR> presentModes(modeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface,
                                              &modeCount, presentModes.data());

    // Choose Surface Format
    VkSurfaceFormatKHR surfaceFormat = ChooseSurfaceFormat(formats, config);
    m_swapchainFormat = surfaceFormat.format;

    // Choose Present Mode
    VkPresentModeKHR presentMode =
        ChoosePresentMode(presentModes, config.preferredPresentMode);

    VkExtent2D surfaceExtent = ChooseSurfaceExtent();
    m_swapchainExtent = surfaceExtent;

    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface,
                                              &capabilities);

    // Image Count
    uint32_t imageCount = config.minImageCount;
    if (imageCount < capabilities.minImageCount)
      imageCount = capabilities.minImageCount;
    if (capabilities.maxImageCount > 0 &&
        imageCount > capabilities.maxImageCount)
      imageCount = capabilities.maxImageCount;

    VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    ci.surface = surface;
    ci.oldSwapchain = config.oldSwapchain;
    ci.clipped = VK_TRUE;
    ci.minImageCount = imageCount;
    ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    ci.imageArrayLayers = 1;
    ci.imageColorSpace = surfaceFormat.colorSpace;
    ci.imageFormat = surfaceFormat.format;
    ci.imageExtent = m_swapchainExtent;
    ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    ci.preTransform = capabilities.currentTransform;
    ci.presentMode = presentMode;

    std::vector<uint32_t> families = m_context.GetFamilies();
    if (m_context.GetFamilies().size() == 2)
    {
      ci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
      ci.queueFamilyIndexCount = 2;
      ci.pQueueFamilyIndices = families.data();
    }

    VK_CHECK(vkCreateSwapchainKHR(device, &ci, nullptr, &m_swapchain));
    vaeron::logger::Get("Vulkan")->info("Swapchain created at {}",
                                        fmt::ptr(m_swapchain));

    uint32_t actual = 0;
    vkGetSwapchainImagesKHR(device, m_swapchain, &actual, nullptr);
    m_swapchainImages.resize(actual);
    vkGetSwapchainImagesKHR(device, m_swapchain, &actual,
                            m_swapchainImages.data());
  }

  void Swapchain::CreateImageViews()
  {
    uint32_t imageCount = m_swapchainImages.size();
    m_swapchainImageViews.resize(imageCount);

    for (size_t i = 0; i < m_swapchainImageViews.size(); ++i)
    {
      VkImageViewCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
      ci.image = m_swapchainImages[i];
      ci.viewType = VK_IMAGE_VIEW_TYPE_2D;
      ci.format = m_swapchainFormat;
      ci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      ci.subresourceRange.levelCount = 1;
      ci.subresourceRange.layerCount = 1;
      VK_CHECK(vkCreateImageView(m_context.GetDevice(), &ci, nullptr,
                                 &m_swapchainImageViews[i]));
    }
    for (uint32_t i = 0; i < m_swapchainImageViews.size(); ++i)
    {
      vaeron::logger::Get("Vulkan")->info("Image view {} created at {}", i,
                                          fmt::ptr(m_swapchainImageViews[i]));
    }
  }

  void Swapchain::CreateSyncObjects()
  {
    VkDevice device = m_context.GetDevice();

    uint32_t imageCount = m_swapchainImages.size();
    m_renderFinished.resize(imageCount);

    VkSemaphoreCreateInfo semInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};

    for (uint32_t i = 0; i < imageCount; ++i)
    {
      VK_CHECK(
          vkCreateSemaphore(device, &semInfo, nullptr, &m_renderFinished[i]));
    }
  }

  void Swapchain::Recreate()
  {
    VkDevice device = m_context.GetDevice();
    vkDeviceWaitIdle(device);

    Cleanup();

    CreateSwapchain(m_config);
    CreateImageViews();
    CreateSyncObjects();
  }

  void Swapchain::Cleanup()
  {
    VkDevice device = m_context.GetDevice();
    vkDeviceWaitIdle(device);

    for (auto& sem : m_renderFinished)
    {
      vkDestroySemaphore(device, sem, nullptr);
    }

    for (auto& iv : m_swapchainImageViews)
    {
      vkDestroyImageView(device, iv, nullptr);
    }

    vkDestroySwapchainKHR(device, m_swapchain, nullptr);
  }
} // namespace vaeron::gfx
