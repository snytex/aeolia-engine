/**
 * @file Swapchain.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#ifndef GFX_SWAPCHAIN_H
#define GFX_SWAPCHAIN_H

#include "gfx/VulkanContext.h"
#include "core/Window.h"
#include <sn/core/types.hpp>
#include <vector>

constexpr sn::u32 kFramesInFlight = 2;

namespace gfx
{

/**
 * @brief Configuration parameters required to create or recreate a swapchain
 */
struct SwapchainConfig
{
  sn::u32 width = 0;
  sn::u32 height = 0;

  VkSurfaceFormatKHR preferredFormat = {VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
  VkPresentModeKHR preferredPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;

  sn::u32 minImageCount = 3; // triple buffering
  VkImageUsageFlags imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  VkSwapchainKHR oldSwapchain = VK_NULL_HANDLE;
};

/**
 * @brief Manages the vulkan swapchain, presentation images and their lifetimes
 *
 * The Swapchain handles image acquisation, presentation, and automatic
 * recreation when the application window is resized or minimized.
 */
class Swapchain
{
public:
  /**
   * @brief Construct a new swapchain object and initialize vulkan resources
   * @param window Reference the OS window wrapper
   * @param context Reference to the core vulkan context wrapper
   * @param config Initial swapchain creation configuration
   */
  Swapchain(Window& window, VkContext& context, const SwapchainConfig& config);
  ~Swapchain();

  // Delete copy operations to prevent handle duplication
  Swapchain(const Swapchain&) = delete;
  auto operator=(const Swapchain&) -> Swapchain& = delete;

  // Getters
  [[nodiscard]] auto getSwapchain() const -> VkSwapchainKHR { return swapchain_; }
  [[nodiscard]] auto getFormat() const -> VkFormat { return swapchainFormat_; }
  [[nodiscard]] auto getExtent() const -> VkExtent2D { return swapchainExtent_; }
  [[nodiscard]] auto getImageCount() const -> sn::u32 { return static_cast<sn::u32>(swapchainImages_.size()); }

private:
  auto chooseSurfaceExtent() -> VkExtent2D;
  auto createSwapchain(SwapchainConfig& config) -> void;
  auto cleanup() -> void;

  Window& window_;
  VkContext& context_;

  VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;

  std::vector<VkImage> swapchainImages_;
  std::vector<VkImageView> swapchainImageViews_;

  VkExtent2D swapchainExtent_;
  VkFormat swapchainFormat_;
};

} // namespace gfx

#endif
