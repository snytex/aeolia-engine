/**
 * @file Application.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#ifndef CORE_APPLICATION_H
#define CORE_APPLICATION_H
#include "gfx/VulkanContext.h"
#include "gfx/Swapchain.h"
#include "core/Window.h"

class Application
{
public:
  Application();
  ~Application();

  auto run() -> void;

private:
  Window window_;
  gfx::VkContext context_;
  gfx::Swapchain swapchain_;
};

#endif
