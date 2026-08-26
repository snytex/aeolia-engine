/**
 * @file Application.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#ifndef CORE_APPLICATION_H
#define CORE_APPLICATION_H

#include "gfx/Swapchain.h"
#include "gfx/VulkanContext.h"
#include "core/Window.h"

class Application
{
public:
  Application();
  ~Application();

  auto run() -> void;

private:
  Window window_;
  vaeron::gfx::VkContext context_;
  vaeron::gfx::Swapchain swapchain_;
};

#endif
