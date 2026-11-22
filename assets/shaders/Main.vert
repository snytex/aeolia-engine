#version 450

layout(set = 0, binding = 0) uniform CameraBuffer {
  mat4 view;
  mat4 proj;
  mat4 viewProj;
} cam;

layout(push_constant) uniform PushConstants
{
  mat4 model;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 3) in vec3 inColor;

layout(location = 0) out vec3 outColor;

void main()
{
    gl_Position = cam.viewProj * pc.model * vec4(inPosition, 1.0);
    outColor = inColor;
}
