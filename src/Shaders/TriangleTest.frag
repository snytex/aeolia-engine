/*
 * @file TriangleTest.frag
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#version 450

layout(location = 0) in vec3 color;
layout(location = 0) out vec4 outColor;

void main() {
    outColor = vec4(color, 1.0);
}
