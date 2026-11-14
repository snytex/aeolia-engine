#version 450

layout(location = 0) in vec2 inPos;
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec4 inColor;

layout(push_constant) uniform PushConstants {
    vec2 scale;
    vec2 translate;
    uint srgbTarget;
} pc;

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outColor;

vec3 toLinear(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}

void main() {
    outUV = inUV;
    // Colours are authored in sRGB; an sRGB attachment expects linear output.
    outColor = pc.srgbTarget != 0u ? vec4(toLinear(inColor.rgb), inColor.a) : inColor;
    gl_Position = vec4(inPos * pc.scale + pc.translate, 0.0, 1.0);
}
