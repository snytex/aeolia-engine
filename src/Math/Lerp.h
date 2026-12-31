/**
 * @file Lerp.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

namespace aeo::math {
    inline float Lerp(float start, float end, float factor) {
        return start + factor * (end - start);
    }

} // namespace aeo::math
