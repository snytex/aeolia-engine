/**
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Core/Application.h"
#include "Core/Engine.h"
#include "Utils/Logger.h"
#include "Math/Interpolation.h"

int main(int argc, char** argv)
{
  vaeron::logger::Init();

  vaeron::core::EngineSpecification specs = {"Vaeron Engine",
                                             VK_MAKE_VERSION(1, 0, 0)};
  Application app(specs);
  app.Run();
  return 0;
}
