/**
 * @file Application.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include "Gfx/CommandBuffer.h"
#include "Gfx/Pipeline.h"
#include "Gfx/Swapchain.h"
#include "Gfx/VulkanContext.h"
#include "Core/Window.h"

using namespace vaeron::gfx;

class Application
{
public:
  Application() = delete;
  explicit Application(Window& window, VkContext& context, Swapchain& swapchain,
                       Pipeline& pipeline, CommandBuffer& commandBuffer);
  ~Application();

  auto Run() -> void;

private:
  Window& m_window;
  VkContext& m_context;
  Swapchain& m_swapchain;
  Pipeline& m_pipeline;
  CommandBuffer& m_commandBuffer;
};
