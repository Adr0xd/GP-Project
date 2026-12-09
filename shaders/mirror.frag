#version 410 core

// The reflection texture was rendered from the same camera, with the world mirrored
// across the glass. So the colour this pixel of the glass must show is in that
// texture at exactly the same screen position.

out vec4 fColor;

uniform sampler2D reflection;
uniform vec2 screenSize;     // framebuffer size in pixels

void main()
{
    vec2 uv = gl_FragCoord.xy / screenSize;            // pixel position -> [0, 1]
    vec3 reflected = texture(reflection, uv).rgb;
    fColor = vec4(reflected * 0.9 + vec3(0.02, 0.025, 0.03), 1.0);   // real mirrors are a bit darker and bluish
}
