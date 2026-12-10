// depth.vert
#version 410 core
layout(location = 0) in vec3 vPosition;

uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;

uniform float time;
uniform float windStrength;
uniform float sway;

vec4 applyWind(vec4 worldPos) {
    float height = max(vPosition.y, 0.0f);
    float phase = time * 1.7 + worldPos.x * 0.35 + worldPos.z * 0.25;
    float gust = 0.6 + 0.4 * sin(phase);

    worldPos.x += sway * windStrength * gust * 0.02 * height * height;

    return worldPos;
}

void main()
{
    gl_Position = lightSpaceTrMatrix * applyWind((model * vec4(vPosition, 1.0)));
}