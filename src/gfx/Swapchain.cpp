/**
 * @file Swapchain.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#include "core/VulkanCheck.h"
#include "gfx/Swapchain.h"
#include <sn/io/log.hpp>
#include <algorithm>
#include <limits>

namespace 
{

auto chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats,
                         const gfx::SwapchainConfig& config) -> VkSurfaceFormatKHR
{
  for (const auto& format : availableFormats)
  {
    if (format.format == config.preferredFormat.format
        && format.colorSpace == config.preferredFormat.colorSpace)
    {
      return format;
    }
  }
  return availableFormats[0];
}

auto choosePresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes,
                           VkPresentModeKHR preferredMode) -> VkPresentModeKHR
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

namespace gfx
{

auto Swapchain::chooseSurfaceExtent() -> VkExtent2D
{
  VkPhysicalDevice physicalDevice = context_.getPhysicalDevice();
  VkSurfaceKHR surface = context_.getSurface();
  GLFWwindow* window = window_.getWindow();

  VkSurfaceCapabilitiesKHR capabilities{};
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &capabilities);

  VkExtent2D extent = capabilities.currentExtent;
  if (extent.width == std::numeric_limits<sn::u32>::max())
  {
    sn::i32 width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    extent.width = std::clamp(static_cast<sn::u32>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    extent.height = std::clamp(static_cast<sn::u32>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
  }
  return extent;
}

auto Swapchain::createSwapchain(SwapchainConfig& config) -> void
{
  // Local variables
  VkPhysicalDevice physicalDevice = context_.getPhysicalDevice();
  VkSurfaceKHR surface = context_.getSurface();
  VkDevice device = context_.getDevice();

  // Format & Present mode
  sn::u32 formatCount = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
  std::vector<VkSurfaceFormatKHR> formats(formatCount);
  vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, formats.data());

  sn::u32 modeCount = 0;
  vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, nullptr);
  std::vector<VkPresentModeKHR> presentModes(modeCount);
  vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, presentModes.data());

  // Choose Surface Format
  VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFormat(formats, config);
  swapchainFormat_ = surfaceFormat.format;

  // Choose Present Mode
  VkPresentModeKHR presentMode = choosePresentMode(presentModes, config.preferredPresentMode);

  VkExtent2D surfaceExtent = chooseSurfaceExtent();
  swapchainExtent_ = surfaceExtent;

  VkSurfaceCapabilitiesKHR capabilities{};
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &capabilities);

  // Image Count
  sn::u32 imageCount = config.minImageCount;
  if (imageCount < capabilities.minImageCount) imageCount = capabilities.minImageCount;
  if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) imageCount = capabilities.maxImageCount;
  
  VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  ci.surface = surface;
  ci.oldSwapchain = config.oldSwapchain;
  ci.clipped = VK_TRUE;
  ci.minImageCount = imageCount;
  ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  ci.imageArrayLayers = 1;
  ci.imageColorSpace = surfaceFormat.colorSpace;
  ci.imageFormat = surfaceFormat.format;
  ci.imageExtent = swapchainExtent_;
  ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  ci.preTransform = capabilities.currentTransform;
  ci.presentMode = presentMode;

  std::vector<sn::u32> families = context_.getFamilies();
  if (context_.getFamilies().size() == 2)
  {
    ci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    ci.queueFamilyIndexCount = 2;
    ci.pQueueFamilyIndices = families.data();
  }

  VK_CHECK(vkCreateSwapchainKHR(device, &ci, nullptr, &swapchain_));
  sn::debug("Swapchain created: {}", swapchain_);
}

} // namespace gfx
