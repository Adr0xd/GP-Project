#version 410 core

in vec3 textureCoordinates;
out vec4 color;

uniform samplerCube skybox;
uniform samplerCube skyboxNight;
uniform float nightFactor;

uniform float fogDensity;
uniform vec3  fogColor;

void main()
{
    vec3 day   = texture(skybox, textureCoordinates).rgb;
    vec3 night = texture(skyboxNight, textureCoordinates).rgb;
    vec3 sky   = mix(day, night, nightFactor);

    // haze near the horizon, so the fogged ground does not end against a sharp sky
    float up   = normalize(textureCoordinates).y;              // -1 down, 0 horizon, 1 up
    float haze = (1.0 - smoothstep(0.0, 0.35, up)) * clamp(fogDensity * 40.0, 0.0, 1.0);
    color = vec4(mix(sky, fogColor, haze), 1.0);
}