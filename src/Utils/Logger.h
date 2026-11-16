/*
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
#include <array>

namespace vaeron::logger {
    enum class Channel {
        Glfw,
        Engine,
        Renderer,
        Vulkan,
        ShaderRegistry,
        Scene,
        Count,
    };

    inline constexpr std::array<std::string_view, size_t(Channel::Count)> kNames = {
        "Glfw",
        "Engine",
        "Renderer",
        "Vulkan",
        "ShaderRegistry",
        "Scene",
    };

    namespace detail {
        inline std::array<std::shared_ptr<spdlog::logger>, size_t(Channel::Count)> loggers;
    }

    inline void Init() {
        auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        sink->set_pattern("[%T] [%^%l%$] [%n] %v");
        sink->set_level(spdlog::level::debug);

        for (size_t i = 0; i < kNames.size(); ++i) {
            auto log = std::make_shared<spdlog::logger>(std::string(kNames[i]), sink);
            spdlog::register_logger(log);
            detail::loggers[i] = std::move(log);
        }
    }

    inline spdlog::logger& Get(Channel channel) {
        return *detail::loggers[size_t(channel)];
    }

    inline void Shutdown() {
        spdlog::shutdown();
    }

} // namespace vaeron::logger
