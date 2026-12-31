/*
 * @file Mesh.vert
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#version 450

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 3) in vec3 aColor;

layout(location = 0) out vec3 vColor;
layout(location = 1) out vec3 vNormal;
layout(location = 2) out vec2 vUv;

layout(push_constant) uniform PushConstants {
    mat4 model;
} pc;

layout(set = 0, binding = 0) uniform CameraBuffer {
    mat4  view;
    mat4  proj;
    mat4  viewProj;
    vec3  pos;
    float _pad;
} cam;

void main() {
    gl_Position = cam.proj * cam.view * pc.model * vec4(aPosition, 1.0);

    vUv     = aUv;
    vNormal = aNormal;
}
