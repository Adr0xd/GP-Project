#version 410 core

// Debug drawing: unlit, one solid colour

uniform vec3 color;
uniform bool roundPoints;

out vec4 fColor;

void main()
{
    if (roundPoints) {
        vec2 c = gl_PointCoord - vec2(0.5);   // position inside the point's square, centred
        if (dot(c, c) > 0.25) {
            discard;                          // cut the square into a circle
        }
    }
    fColor = vec4(color, 1.0);
}
