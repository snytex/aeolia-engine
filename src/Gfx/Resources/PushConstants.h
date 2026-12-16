/*
 * @file PushConstants.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Math/GLM.h>

namespace aeo::gfx {
    struct PushConstants {
        glm::mat4 model;
    };
    static_assert(sizeof(PushConstants) <= 128);
} // namespace aeo::gfx
