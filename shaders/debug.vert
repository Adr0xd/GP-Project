#version 410 core

// Debug drawing: points / lines already in world space (no model matrix)

layout(location = 0) in vec3 position;

uniform mat4 view;
uniform mat4 projection;
uniform float pointSize;

void main()
{
    gl_Position  = projection * view * vec4(position, 1.0);
    gl_PointSize = pointSize;   // in framebuffer pixels (Retina: 2x the window's points)
}
