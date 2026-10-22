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
#include "Gfx/ShaderRegistry.h"

#include "Core/Window.h"
#include "Utils/Logger.h"

#include <string>
#include <string_view>

#include <optional>

static constexpr std::string_view kVaeronArt = R"(
  _   __                         ____          _         
 | | / /__ ____ _______  ___    / __/__  ___ _(_)__  ___ 
 | |/ / _ `/ -_) __/ _ \/ _ \  / _// _ \/ _ `/ / _ \/ -_)
 |___/\_,_/\__/_/  \___/_//_/ /___/_//_/\_, /_/_//_/\__/ 
                                       /___/             )";

namespace vaeron::core
{

} // namespace vaeron::core
