#version 410 core

// debug drawing, just one colour

uniform vec3 color;
uniform bool roundPoints;

out vec4 fColor;

void main()
{
    if (roundPoints) {
        vec2 c = gl_PointCoord - vec2(0.5);   // position in the point square
        if (dot(c, c) > 0.25) {
            discard;                          // make the point round
        }
    }
    fColor = vec4(color, 1.0);
}
