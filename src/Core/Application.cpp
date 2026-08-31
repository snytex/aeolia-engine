/**
 * @file Application.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Application.h"

Application::Application(Window& window, VkContext& context,
                         Swapchain& swapchain, Pipeline& pipeline,
                         CommandBuffer& commandBuffer)
    : m_window(window), m_context(context), m_swapchain(swapchain),
      m_pipeline(pipeline), m_commandBuffer(commandBuffer)
{
}

void Application::Run()
{
  m_context.InitVulkan();
}
