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
#include <format>
#include <unordered_map>

namespace {
    constexpr const char* kWhite     = "\033[38;2;255;255;255m";
    constexpr const char* kDarkGrey  = "\033[38;2;120;120;120m";
    constexpr const char* kLightGrey = "\033[38;2;150;150;150m";
} // namespace

namespace aeo::logger {
    enum class Channel {
        Window,
        Discord,
        Engine,
        Renderer,
        Vulkan,
        Swapchain,
        Shaders,
        Scene,
        Tick,
        Count,
    };

    inline constexpr std::array<std::string_view, size_t(Channel::Count)> kNames = {
        "Window",
        "Discord",
        "Engine",
        "Renderer",
        "Vulkan",
        "Swapchain",
        "Shaders",
        "Scene",
        "Tick",
    };

    namespace detail {
        inline std::array<std::shared_ptr<spdlog::logger>, size_t(Channel::Count)> loggers;

        inline std::unordered_map<Channel, std::string_view> colors = {
            {Channel::Window, "\033[38;2;206;170;0m"},
            {Channel::Discord, "\033[38;2;128;0;128m"},
            {Channel::Engine, "\033[38;2;0;200;206m"},
            {Channel::Renderer, "\033[38;2;81;194;126m"},
            {Channel::Vulkan, "\033[38;2;194;81;81m"},
            {Channel::Swapchain, "\33[38;2;127;201;247m"},
            {Channel::Shaders, "\033[38;2;148;81;208m"},
            {Channel::Scene, "\033[38;2;194;81;126m"},
            {Channel::Tick, "\033[38;2;208;81;163m"}
        };
    } // namespace detail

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
        auto             it    = detail::colors.find(channel);
        std::string_view color = it != detail::colors.end() ? it->second : kLightGrey;

        detail::loggers[size_t(channel)]->set_pattern(
            std::format("[{}%T{}] [%^%l%$] [{}%n\033[0m] %v", kDarkGrey, kWhite, color)
        );

        return *detail::loggers[size_t(channel)];
    }

    inline void Shutdown() {
        spdlog::shutdown();
    }

} // namespace aeo::logger
