/*
 * @file Shader.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <cstdint>
#include <limits>

namespace aeo::gfx {
    enum class ShaderID : uint32_t {
    };

    inline constexpr ShaderID kShaderIDMax = static_cast<ShaderID>(std::numeric_limits<uint32_t>::max());

    struct ShaderHandle {
        ShaderID           id = kShaderIDMax;
        [[nodiscard]] bool IsValid() const noexcept { return id != kShaderIDMax; }
    };
} // namespace aeo::gfx
