/**
 * @file Engine.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#ifndef CORE_ENGINE_H
#define CORE_ENGINE_H

#include "gfx/VulkanContext.h"
#include "core/Window.h"
#include <string>

struct EngineSpecification
{
  std::string name = "Alloy Engine";
  sn::u32 version = VK_MAKE_VERSION(1, 0, 0);
};

class Engine
{
public:
  Engine();
  ~Engine();

private:
  Window window;
  gfx::VkContext context;
};

#endif
