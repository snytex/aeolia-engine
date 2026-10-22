/**
 * @file Swapchain.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include "Gfx/VulkanContext.h"
#include "Core/Window.h"

#include <vector>

namespace vaeron::gfx
{
  /**
   * @brief Configuration parameters required to create or recreate a swapchain
   */
  struct SwapchainConfig
  {
    uint32_t width = 0;
    uint32_t height = 0;
    VkSurfaceFormatKHR preferredFormat = {VK_FORMAT_B8G8R8A8_SRGB,
                                          VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    VkPresentModeKHR preferredPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;
    uint32_t minImageCount = 3; // triple buffering
    VkImageUsageFlags imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    VkSwapchainKHR oldSwapchain = VK_NULL_HANDLE;
  };
  /**
   * @brief Manages the vulkan swapchain, presentation images and their
   * lifetimes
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
    explicit Swapchain(Window& window, VkContext& context,
                       SwapchainConfig config);
    virtual ~Swapchain();
    // Delete copy operations to prevent handle duplication
    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;
    // Getters
    [[nodiscard]] VkSwapchainKHR GetSwapchain() const noexcept
    {
      return m_swapchain;
    }
    [[nodiscard]] VkFormat GetFormat() const noexcept
    {
      return m_swapchainFormat;
    }
    [[nodiscard]] VkExtent2D GetExtent() const noexcept
    {
      return m_swapchainExtent;
    }
    [[nodiscard]] uint32_t GetImageCount() const noexcept
    {
      return static_cast<uint32_t>(m_swapchainImages.size());
    }
    [[nodiscard]] VkImageView GetImageView(uint32_t index) const noexcept
    {
      return m_swapchainImageViews[index];
    }
    [[nodiscard]] VkImage GetImage(uint32_t index) const noexcept
    {
      return m_swapchainImages[index];
    }
    [[nodiscard]] VkSemaphore GetRenderFinished(uint32_t index) const noexcept
    {
      return m_renderFinished[index];
    }

    void Recreate();

  private:
    VkExtent2D ChooseSurfaceExtent();
    void CreateSwapchain(SwapchainConfig& config);
    void CreateImageViews();
    void CreateSyncObjects();
    void Cleanup();

    Window& m_window;
    SwapchainConfig m_config;
    VkContext& m_context;
    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
    std::vector<VkImage> m_swapchainImages;
    std::vector<VkImageView> m_swapchainImageViews;
    std::vector<VkSemaphore> m_renderFinished;
    VkExtent2D m_swapchainExtent;
    VkFormat m_swapchainFormat;
  };
} // namespace vaeron::gfx
