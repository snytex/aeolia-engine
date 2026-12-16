/*
 * @file Step.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

namespace aeo::math {
    inline float Step(const float x, const float edge) {
        return (x >= edge) ? 1.0f : 0.0f;
    }

} // namespace aeo::math
