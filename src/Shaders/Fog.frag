/*
 * @file Fog.frag
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#version 450

layout(location = 0) in vec2 ndc;
layout(location = 0) out vec3 outColor;

layout(set = 0, binding = 0) uniform CameraBuffer {
    mat4  view;
    mat4  proj;
    mat4  viewProj;
    vec3  pos;
    float _pad;
} cam;

void main() {}
