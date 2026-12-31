/**
 * @file Material.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Gfx/Resources/Texture.h>
#include <Gfx/Resources/Shader.h>

namespace aeo::gfx {
    struct Material {
        ShaderHandle vertexShader;
        ShaderHandle fragmentShader;

        Texture texture;
    };
} // namespace aeo::gfx
