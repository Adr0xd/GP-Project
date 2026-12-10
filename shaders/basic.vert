#version 410 core

// only transforms, lighting is per pixel in basic.frag

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;

out vec3 fPosEye;      // eye space position
out vec3 fNormalEye;   // eye space normal
out vec2 fTexCoords;
out vec4 fPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;   // inverse transpose of view * model
uniform mat4 lightSpaceTrMatrix;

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
    vec4 worldPos = applyWind(model * vec4(vPosition, 1.0));
    vec4 posEye = view * worldPos;

    fPosEye     = posEye.xyz;
    fNormalEye  = normalMatrix * vNormal;
    fTexCoords  = vTexCoords;
    fPosLightSpace = lightSpaceTrMatrix * worldPos;


    gl_Position = projection * posEye;
    gl_PointSize = 2.0;
}
