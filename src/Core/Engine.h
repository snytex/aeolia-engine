/**
 * @file Engine.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include "Gfx/VulkanContext.h"
#include "Core/Window.h"
#include <string>

struct EngineSpecification
{
  std::string name = "Vaeron Engine";
  uint32_t version = VK_MAKE_VERSION(1, 0, 0);
};

class Engine
{
public:
  explicit Engine();
  ~Engine();

private:
  Window m_window;
  vaeron::gfx::VkContext m_context;
};
