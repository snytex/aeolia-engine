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
#include <exception>
#include <print>

using namespace vaeron;

constexpr const char kHeaderArt[] = R"(
 █████   █████                                                 
▒▒███   ▒▒███                                                  
 ▒███    ▒███   ██████    ██████  ████████   ██████  ████████  
 ▒███    ▒███  ▒▒▒▒▒███  ███▒▒███▒▒███▒▒███ ███▒▒███▒▒███▒▒███ 
 ▒▒███   ███    ███████ ▒███████  ▒███ ▒▒▒ ▒███ ▒███ ▒███ ▒███ 
  ▒▒▒█████▒    ███▒▒███ ▒███▒▒▒   ▒███     ▒███ ▒███ ▒███ ▒███ 
    ▒▒███     ▒▒████████▒▒██████  █████    ▒▒██████  ████ █████
     ▒▒▒       ▒▒▒▒▒▒▒▒  ▒▒▒▒▒▒  ▒▒▒▒▒      ▒▒▒▒▒▒  ▒▒▒▒ ▒▒▒▒▒ 
                     tokyospliff is the goat.
)";

int main(int argc, char** argv) {
    logger::Init();

    std::println("{}", kHeaderArt);

    const EngineDesc desc{
        .windowWidth        = 1920,
        .windowHeight       = 1080,
        .applicationName    = "Vaeron Sandbox",
        .applicationVersion = VK_MAKE_VERSION(0, 1, 0)
    };

    Engine engine(desc);
    try {
        engine.Run();
    } catch (const std::exception& e) {
        logger::Get(logger::Channel::Engine).error("{}", e.what());
    }
    return 0;
}
