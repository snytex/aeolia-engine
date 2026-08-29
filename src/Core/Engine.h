/**
 * @file Engine.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

// clang-format off
#ifndef CORE_ENGINE_H
#define CORE_ENGINE_H

#include "Gfx/VulkanContext.h"
#include "Core/Window.h"
#include <string>

struct EngineSpecification
{
  std::string name = "Alloy Engine";
  uint32_t version = VK_MAKE_VERSION(1, 0, 0);
};

class Engine
{
public:
  Engine();
  ~Engine();

private:
  Window window;
  vaeron::gfx::VkContext context;
};

#endif
