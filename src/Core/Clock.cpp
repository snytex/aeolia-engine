/**
 * @file Clock.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Core/Clock.h>

namespace aeo::core {
    float Clock::Tick() {
        auto thisFrame = std::chrono::steady_clock::now();
        auto duration  = std::chrono::duration<float>(thisFrame - lastFrame_);

        lastFrame_ = thisFrame;
        return duration.count();
    }
} // namespace aeo::core
