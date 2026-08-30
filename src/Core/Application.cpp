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
                         Swapchain& swapchain, Pipeline& pipeline)
    : window_(window), context_(context), swapchain_(swapchain),
      pipeline_(pipeline)
{
}

void Application::run()
{
  context_.InitVulkan();
}
