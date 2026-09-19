/**
 * @file VulkanContext.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include "Utils/Logger.h"

#include <volk.h>
#include <GLFW/glfw3.h>
#include <vector>

#define GRAPHICS_FAMILY 0
#define PRESENT_FAMILY 1

class Window;
class Engine;

namespace vaeron::gfx
{
  /**
   * @brief Manages the vulkan core objects and their lifetimes
   *
   * The VkContext handles the instance, debug messenger, surface, physical
   * device selection and the logical device
   */
  class VkContext
  {
  public:
    /**
     * @brief Construct a new context object and initialize the vulkan core
     * resources
     * @param window Reference to the OS window wrappre
     * @param engine Reference to the engine wrapper
     */
    explicit VkContext(Window& window);
    ~VkContext();

    VkContext(const VkContext&) = delete;
    VkContext& operator=(const VkContext&) = delete;

    [[nodiscard]] VkInstance GetInstance() const
    {
      return m_instance;
    }
    [[nodiscard]] VkDebugUtilsMessengerEXT GetDebugMessenger() const
    {
      return m_debugMessenger;
    }
    [[nodiscard]] VkSurfaceKHR GetSurface() const
    {
      return m_surface;
    }
    [[nodiscard]] VkPhysicalDevice GetPhysicalDevice() const
    {
      return m_physicalDevice;
    }
    [[nodiscard]] VkDevice GetDevice() const
    {
      return m_device;
    }
    [[nodiscard]] std::vector<uint32_t> GetFamilies() const
    {
      if (m_graphicsFamily == m_presentFamily)
        return {m_graphicsFamily};
      return {m_graphicsFamily, m_presentFamily};
    }
    [[nodiscard]] VkQueue GetGraphicsQueue() const
    {
      return m_graphicsQueue;
    }
    [[nodiscard]] VkQueue GetPresentQueue() const
    {
      return m_presentQueue;
    }
    [[nodiscard]] uint32_t GetGraphicsFamily() const
    {
      return m_graphicsFamily;
    }
    [[nodiscard]] uint32_t GetPresentFamily() const
    {
      return m_presentFamily;
    }

    struct QueueIndices
    {
      std::optional<uint32_t> graphics;
      std::optional<uint32_t> present;
      bool Complete() const
      {
        return graphics.has_value() && present.has_value();
      }
    };

    void InitVulkan();
    bool DeviceSuitable(VkPhysicalDevice device, VkSurfaceKHR surface);
    QueueIndices FindQueueFamilies(VkPhysicalDevice device,
                                   VkSurfaceKHR surface);

  private:
    void CreateInstance();
    void SetupDebugMessenger();
    void CreateSurface();
    void PickPhysicalDevice();
    void CreateDevice();
    void Cleanup();

    GLFWwindow* m_glfwWindow = nullptr;
    Window& m_window;
    VkInstance m_instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT m_debugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    uint32_t m_graphicsFamily = 0, m_presentFamily = 0;
    VkQueue m_graphicsQueue = VK_NULL_HANDLE;
    VkQueue m_presentQueue = VK_NULL_HANDLE;
  };
} // namespace vaeron::gfx
