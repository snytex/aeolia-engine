/*
 * @file Clock.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Clock.h>

namespace vaeron::core {
    float Clock::Tick() {
        auto thisFrame = std::chrono::steady_clock::now();
        auto duration  = std::chrono::duration<float>(thisFrame - lastFrame_);

        lastFrame_ = thisFrame;
        return duration.count();
    }
} // namespace vaeron::core
