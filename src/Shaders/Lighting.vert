/*
 * @file Lighting.vert
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#version 450

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

layout(location = 0) out vec3 normal;

layout(set = 0, binding = 0) uniform CameraBuffer {
    mat4  view;
    mat4  proj;
    mat4  viewProj;
    vec3  pos;
    float _pad;
} cam;

layout(push_constant) uniform PushConstants {
    mat4 model;
} pc;

void main() {
    mat4 invViewProj = inverse(cam.viewProj);
    normal           = invViewProj * normal;

    gl_Position = cam.viewProj * model * aPosition;
}
