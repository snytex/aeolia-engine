#version 450
precision mediump float;

out vec4 FragColor;
in vec2 vUv;

uniform sampler2D uTexture;
uniform vec2 uTexelSize;
uniform vec2 uDirection;

float weight[3] = float[](0.227027, 0.316216, 0.070270);

void main()
{
  vec3 result = texture(uTexture, vUv).rgb * weight[0];

  for (int i = 1; i < 3; i++)
  {
    vec2 offset = float(i) * uTexelSize * uDirection;
    result += texture(uTexture, vUv + offset).rgb * weight[i];
    result += texture(uTexture, vUv - offset).rgb * weight[i];
  }

  FragColor = vec4(result, 1.0);
}
