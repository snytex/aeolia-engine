/*
 * @file Grid.frag
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#version 450

// For every pixel, shoot a ray from the camera
// find where the ray intersects with the plane (y = 0)
// get the world-space X and Z coords

const float EPSILON          = 0.0000001;
const float THICK_LINE_WIDTH = 1.7;
const float LINE_WIDTH       = 1.5;
const float UNIT             = 1.0;
const float MAX_DISTANCE     = 100.0;
const float BRIGHTNESS       = 0.05;

layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform CameraBuffer {
    mat4  view;
    mat4  proj;
    mat4  viewProj;
    vec3  pos;
    float _pad;
} cam;

bool IntersectGround(vec3 origin, vec3 direction, out vec3 intersection) {
    // ray is approx. parallel to the ground
    if (abs(direction.y) < EPSILON) {
        return false;
    }

    float t = -origin.y / direction.y;

    // ray shot behind the origin
    if (t < EPSILON) {
        return false;
    }

    // Calculate intersection point
    vec3 point   = origin + t * direction;
    intersection = point;

    return true;
}

void main() {
    // clip space -> world space
    vec4 cPos        = vec4(ndc, 0.0, 1.0);
    mat4 invViewProj = inverse(cam.viewProj);

    vec4 wPosH = invViewProj * cPos;
    vec3 wPos  = wPosH.xyz / wPosH.w;

    // ray direction
    vec3 dir = normalize(wPos - cam.pos);

    // register intersection hit
    vec3 hit;
    if (!IntersectGround(wPos, dir, hit)) {
        discard;
    }

    // t = distance along the way
    // r = remainder to a line
    // d = world units per pixel (how far apart neighboring hit points are)
    float t = -wPos.y / dir.y;
    vec2  r = vec2(mod(hit.x, UNIT), mod(hit.z, UNIT));
    vec2  d = fwidth(hit.xz);

    if (t > MAX_DISTANCE)
        discard;

    // distance to each line
    vec2 dL = vec2(r) / d;
    vec2 dR = vec2(UNIT - r) / d;

    float w = LINE_WIDTH / 2;

    vec2 dLine = vec2(min(dL, dR));
    vec2 v     = vec2(step(dLine, vec2(w)));

    float res = max(v.x, v.y) * BRIGHTNESS;

    if (res <= EPSILON)
        discard;

    outColor = vec4(res, res, res, 1.0);

    // world space -> clip space
    vec4  clipHit = cam.viewProj * vec4(hit, 1.0);
    float depth   = clipHit.z / clipHit.w;

    gl_FragDepth = depth;
}
