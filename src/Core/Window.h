/**
 * @file Window.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#define GLFW_INCLUDE_VULKAN

#include <GLFW/glfw3.h>
#include <string>

class Window
{
public:
  explicit Window(uint32_t width, uint32_t height, std::string title);
  ~Window();

  [[deprecated("Use 'GetWindow()' instead")]] [[nodiscard]] GLFWwindow*
  Get() const noexcept
  {
    return m_window;
  }
  [[nodiscard]] GLFWwindow* GetWindow() const noexcept
  {
    return m_window;
  }
  [[nodiscard]] bool ShouldClose() const noexcept
  {
    return glfwWindowShouldClose(m_window);
  }
  void PollEvents() const
  {
    glfwPollEvents();
  }

  void Run();

private:
  GLFWwindow* m_window = nullptr;
};
