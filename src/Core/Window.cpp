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
#include <stdexcept>

Window::Window(uint32_t width, uint32_t height, const char* title)
{
  glfwInit();
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);
  if (m_window == nullptr)
    throw std::runtime_error("Error while creating window!");
  spdlog::info("Window created");
}

Window::~Window()
{
  glfwDestroyWindow(m_window);
}
