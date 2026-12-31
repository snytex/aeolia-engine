/**
 * @file PushConstants.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Math/GLM.h>

namespace aeo::gfx {
    struct PushConstants {
        glm::mat4 model;
    };
    static_assert(sizeof(PushConstants) <= 128);
} // namespace aeo::gfx
