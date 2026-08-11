/**
 * @file VulkanContext.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#ifndef GFX_VULKAN_CONTEXT_H
#define GFX_VULKAN_CONTEXT_H

#define VOLK_IMPLEMENTATION
#include <volk.h>
#include <sn/core/types.hpp>
#include <GLFW/glfw3.h>
#include <vector>

class Window;
class Engine;

namespace gfx
{

/**
 * @brief Manages the vulkan core objects and their lifetimes
 *
 * The VkContext handles the instance, debug messenger, surface, physical device selection
 * and the logical device
 */
class VkContext
{
public:
  /**
   * @brief Construct a new context object and initialize the vulkan core resources
   * @param window Reference to the OS window wrappre
   * @param engine Reference to the engine wrapper
   */
  VkContext(Window& window, Engine& engine);
  ~VkContext();

  [[nodiscard]] auto getInstance() const -> VkInstance { return instance_; }
  [[nodiscard]] auto getDebugMessenger() const -> VkDebugUtilsMessengerEXT { return debugMessenger_; }
  [[nodiscard]] auto getSurface() const -> VkSurfaceKHR { return surface_; }
  [[nodiscard]] auto getPhysicalDevice() const -> VkPhysicalDevice { return physicalDevice_; }
  [[nodiscard]] auto getDevice() const -> VkDevice { return device_; }
  [[nodiscard]] auto getFamilies() const -> std::vector<sn::u32>
  {
    if (graphicsFamily == presentFamily)
      return {graphicsFamily};
    return {graphicsFamily, presentFamily};
  }

private:
  auto initVulkan() -> void;
  auto createInstance() -> void;
  auto setupDebugMessenger() -> void;
  auto createSurface() -> void;
  auto pickPhysicalDevice() -> void;
  auto createDevice() -> void;

  GLFWwindow* window_ = nullptr;

  VkInstance instance_ = VK_NULL_HANDLE;
  VkDebugUtilsMessengerEXT debugMessenger_ = VK_NULL_HANDLE;
  VkSurfaceKHR surface_ = VK_NULL_HANDLE;
  VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
  VkDevice device_ = VK_NULL_HANDLE;
  sn::u32 graphicsFamily = 0, presentFamily = 0;
  VkQueue graphicsQueue = VK_NULL_HANDLE;
  VkQueue presentQueue = VK_NULL_HANDLE;
};
} // namespace gfx

#endif
