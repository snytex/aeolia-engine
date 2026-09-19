/**
 * @file Engine.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#define SN_DEBUG 1

#include "Core/Engine.h"
#include <iostream>

namespace vaeron::core
{
  Engine::Engine(const EngineSpecification& specs)
      : m_window(900, 600, specs.name), m_context(m_window),
        m_swapchain(m_window, m_context, m_swapchainConfig),
        m_pipeline(m_context, m_swapchain, m_pipelineConfig),
        m_renderer(m_context, m_swapchain, m_pipeline, m_pipelineConfig)
  {
    for (auto& ch : kVaeronArt)
    {
      std::cout << ch;
    }
    std::cout << std::endl << std::endl;
    vaeron::logger::Get("Engine")->info("Initialized successfully");
  }

  Engine::~Engine()
  {
  }

  void Engine::Init()
  {
  }

  void Engine::Run()
  {
    while (!m_window.ShouldClose())
    {
      m_window.PollEvents();
      m_renderer.Run();
    }
  }
} // namespace vaeron::core
