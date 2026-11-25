/*
 * @file Grid.vert
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#version 450

layout(location = 0) out vec2 ndc;

const vec2 points[3] = {vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0)};

void main() {
    ndc         = points[gl_VertexIndex];
    gl_Position = vec4(ndc, 0.0, 1.0);
}
