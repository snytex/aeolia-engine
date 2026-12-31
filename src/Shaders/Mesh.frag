/**
 * @file Mesh.frag
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#version 450

layout(location = 0) in vec3 vColor;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vUv;

layout(location = 0) out vec4 FragColor;

void main() {
    FragColor = vec4(vNormal, 1.0);
}
