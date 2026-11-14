#version 450

layout(push_constant) uniform PushConstants
{
  mat4 model;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 3) in vec3 inColor;

layout(location = 0) out vec3 outColor;

void main()
{
    // gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
    gl_Position = pc.model * vec4(inPosition, 1.0);
    outColor = inColor;
}
