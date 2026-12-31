/**
 * @file Clock.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <chrono>

namespace aeo::core {
    class Clock {
    public:
        explicit Clock() = default;

        Clock(const Clock&)                = delete;
        Clock& operator=(const Clock&)     = delete;
        Clock(Clock&&) noexcept            = delete;
        Clock& operator=(Clock&&) noexcept = delete;

        float Tick();

    private:
        std::chrono::steady_clock::time_point initialFrame_ = std::chrono::steady_clock::now();
        std::chrono::steady_clock::time_point lastFrame_    = initialFrame_;
    };
} // namespace aeo::core
