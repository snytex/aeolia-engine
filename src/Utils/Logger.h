/**
 * @file Logger.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>
#include <string>
#include <string_view>
#include <memory>

namespace vaeron::logger {
    inline void Init() {
        auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

        consoleSink->set_pattern("[%T] [%^%l%$] [%n] %v");

        auto glfw           = std::make_shared<spdlog::logger>("Glfw", consoleSink);
        auto engine         = std::make_shared<spdlog::logger>("Engine", consoleSink);
        auto renderer       = std::make_shared<spdlog::logger>("Renderer", consoleSink);
        auto vulkan         = std::make_shared<spdlog::logger>("Vulkan", consoleSink);
        auto shaderRegistry = std::make_shared<spdlog::logger>("ShaderRegistry", consoleSink);

        spdlog::register_logger(glfw);
        spdlog::register_logger(engine);
        spdlog::register_logger(renderer);
        spdlog::register_logger(vulkan);
        spdlog::register_logger(shaderRegistry);
    }

    inline void Shutdown() {
        spdlog::shutdown();
    }

    inline std::shared_ptr<spdlog::logger> Get(const char* name) {
        return spdlog::get(name);
    }
} // namespace vaeron::logger
