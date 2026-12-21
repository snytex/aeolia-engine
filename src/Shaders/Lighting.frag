/*
 * @file Lighting.frag
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#version 450

layout(location = 0) in vec3 normal;
layout(location = 0) out vec4 outColor;

// 1. get the normal => normalize
// 2. get light direction (from UBO) => flip & normalize
// 3. diffuse = max(dot(...), 0.0);
// 4. fin. color = (ambient + diffuse) * light color * surface color;

float diffuse(const vec3 a, const vec3 b) {
    return max(dot(a, b), 0.0);
}

void main() {
    // outColor = vec4((ambient + diffuse) * light color * surface color)
}
