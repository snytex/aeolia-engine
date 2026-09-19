/**
 * @file Window.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Window.h"
#include "Utils/Logger.h"
#include <cstdio>

Window::Window(uint32_t width, uint32_t height, std::string title)

{
  glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);

  if (!glfwInit())
  {
    fprintf(stderr, "glfwInit() failed!");
    exit(EXIT_FAILURE);
  }

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);

  m_window = glfwCreateWindow((int)width, (int)height, title.c_str(), nullptr,
                              nullptr);
  if (m_window == nullptr)
  {
    fprintf(stderr, "glfwCreateWindow() failed");
    exit(EXIT_FAILURE);
  }

  spdlog::info("Window created at {}", fmt::ptr(m_window));
}

Window::~Window()
{
  glfwDestroyWindow(m_window);
  glfwTerminate();
}

void Window::Run()
{
  glfwShowWindow(m_window);

  spdlog::info("Entering window loop");
  while (!glfwWindowShouldClose(m_window))
  {
    glfwPollEvents();
  }
}
