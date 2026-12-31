/**
 * @file main.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Core/Logger.h>
#include <Engine.h>
#include <exception>
#include <print>

#include <Gfx/Resources/Texture.h>

#include <Services/DiscordPresence.h>

using namespace aeo;

constexpr const char kHeaderArt[] = R"(
                                 ░██ ░██           
                                 ░██               
 ░██████    ░███████   ░███████  ░██ ░██ ░██████   
      ░██  ░██    ░██ ░██    ░██ ░██ ░██      ░██  
 ░███████  ░█████████ ░██    ░██ ░██ ░██ ░███████  
░██   ░██  ░██        ░██    ░██ ░██ ░██░██   ░██  
 ░█████░██  ░███████   ░███████  ░██ ░██ ░█████░██

)";

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    logger::Init();

    std::println("{}", kHeaderArt);

    const EngineDesc desc{
        .windowWidth        = 1920,
        .windowHeight       = 1080,
        .applicationName    = "Aeolia Sandbox",
        .applicationVersion = VK_MAKE_VERSION(0, 1, 0)
    };

    try {
        Engine engine(desc);
        engine.Run();
    } catch (const std::exception& e) {
        logger::Get(logger::Channel::Engine).error("{}", e.what());
    }
    return 0;
}
