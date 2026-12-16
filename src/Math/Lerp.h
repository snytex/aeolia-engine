/*
 * @file Lerp.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

namespace aeo::math {
    inline float Lerp(float start, float end, float factor) {
        return start + factor * (end - start);
    }

} // namespace aeo::math
