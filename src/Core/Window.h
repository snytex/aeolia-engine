/**
 * @file Window.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#ifndef CORE_WINDOW_H
#define CORE_WINDOW_H
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

class Window
{
public:
  Window(uint32_t width, uint32_t height, const char* title);
  ~Window();

  [[nodiscard]] auto Get() const -> GLFWwindow*
  {
    return m_window;
  }

private:
  GLFWwindow* m_window = nullptr;
};

#endif
