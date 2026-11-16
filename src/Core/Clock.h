/*
 * @file Clock.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <chrono>

namespace vaeron::core {
    class Clock {
    public:
        explicit Clock() = default;

        Clock(const Clock&)                = delete;
        Clock& operator=(const Clock&)     = delete;
        Clock(Clock&&) noexcept            = delete;
        Clock& operator=(Clock&&) noexcept = delete;

        float Tick();

    private:
        std::chrono::steady_clock::time_point lastFrame_ = std::chrono::steady_clock::now();
    };
} // namespace vaeron::core
