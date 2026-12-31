/**
 * @file Step.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

namespace aeo::math {
    inline float Step(const float x, const float edge) {
        return (x >= edge) ? 1.0f : 0.0f;
    }

} // namespace aeo::math
