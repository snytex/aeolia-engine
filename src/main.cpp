/**
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Core/Application.h"
#include "Utils/Logger.h"

int main(int argc, char** argv)
{
  spdlog::info("Hello from Vaeron Engine");

  const SwapchainConfig cfg = {};

  Window window(900, 600, "Window");
  VkContext context(window);
  Swapchain swapchain(window, context, cfg);
  Pipeline pipeline(context, swapchain);

  return 0;
}
