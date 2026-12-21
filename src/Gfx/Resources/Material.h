/*
 * @file Material.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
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
