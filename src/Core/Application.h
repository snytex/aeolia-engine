/**
 * @file Application.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once
#include "Core/Engine.h"

using namespace vaeron::gfx;

class Application
{
public:
  Application() = delete;
  explicit Application(vaeron::core::EngineSpecification& engineSpecs);
  ~Application();

  void Run();

private:
  vaeron::core::Engine m_engine;
};
