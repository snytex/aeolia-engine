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
#include "Gfx/Swapchain.h"
#include "Gfx/Pipeline.h"
#include "Gfx/Renderer.h"

#include "Core/Window.h"
#include "Utils/Logger.h"

#include <string>
#include <string_view>

#include <string_view>

static constexpr std::string_view kVaeronArt = R"(
  _   __                         ____          _         
 | | / /__ ____ _______  ___    / __/__  ___ _(_)__  ___ 
 | |/ / _ `/ -_) __/ _ \/ _ \  / _// _ \/ _ `/ / _ \/ -_)
 |___/\_,_/\__/_/  \___/_//_/ /___/_//_/\_, /_/_//_/\__/ 
                                       /___/             )";

namespace vaeron::core
{
  struct EngineSpecification
  {
    std::string name = "Vaeron Engine";
    uint32_t version = VK_MAKE_VERSION(1, 0, 0);
  };

  class Engine
  {
  public:
    explicit Engine(const EngineSpecification& specs);
    ~Engine();

    void Init();
    void Run();

  private:
    vaeron::gfx::ShaderModuleInfo vs = {.path = "./shaders/Main.vert.spv",
                                        .stage = VK_SHADER_STAGE_VERTEX_BIT};

    vaeron::gfx::ShaderModuleInfo fs = {.path = "./shaders/Main.frag.spv",
                                        .stage = VK_SHADER_STAGE_FRAGMENT_BIT};

    vaeron::gfx::PipelineConfig m_pipelineConfig = {
        .shaders = std::vector<vaeron::gfx::ShaderModuleInfo>{vs, fs}};

    Window m_window;
    vaeron::gfx::VkContext m_context;
    vaeron::gfx::Swapchain m_swapchain;
    vaeron::gfx::SwapchainConfig m_swapchainConfig;
    vaeron::gfx::Pipeline m_pipeline;
    vaeron::gfx::Renderer m_renderer;
  };
} // namespace vaeron::core
