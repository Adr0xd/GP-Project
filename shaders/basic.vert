#version 410 core

// Per-pixel lighting (Phong shading): this shader only transforms the vertex
// and passes the eye-space position and normal on. The lighting itself is
// computed per pixel in basic.frag.

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;

out vec3 fPosEye;      // position in eye space (camera at the origin)
out vec3 fNormalEye;   // normal in eye space (normalized in the fragment shader)
out vec2 fTexCoords;
out vec4 fPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;   // mat3(inverseTranspose(view * model))
uniform mat4 lightSpaceTrMatrix;

void main()
{
    vec4 posEye = view * model * vec4(vPosition, 1.0);

    fPosEye     = posEye.xyz;
    fNormalEye  = normalMatrix * vNormal;
    fTexCoords  = vTexCoords;
    fPosLightSpace = lightSpaceTrMatrix * model * vec4(vPosition, 1.0);

    gl_Position = projection * posEye;
    gl_PointSize = 2.0;
}
