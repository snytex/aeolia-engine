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

#include "Gfx/Pipeline.h"
#include "Gfx/Swapchain.h"
#include "Gfx/VulkanContext.h"
#include "Core/Window.h"

using namespace vaeron::gfx;

class Application
{
public:
  Application() = delete;
  Application(Window& window, VkContext& context, Swapchain& swapchain,
              Pipeline& pipeline);
  ~Application();

  auto run() -> void;

private:
  Window& window_;
  VkContext& context_;
  Swapchain& swapchain_;
  Pipeline& pipeline_;
};

#endif
