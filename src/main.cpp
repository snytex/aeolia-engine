/*
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>
#include <Core/Engine.h>

using namespace vaeron;

int main(int argc, char** argv) {
    logger::Init();

    const EngineDesc desc{
        .windowWidth        = 1920,
        .windowHeight       = 1080,
        .applicationName    = "Vaeron Sandbox",
        .applicationVersion = VK_MAKE_VERSION(0, 1, 0)
    };

    Engine engine(desc);
    engine.Run();

    return 0;
}
