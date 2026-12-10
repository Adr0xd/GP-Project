#version 410 core

// debug drawing, points are already in world space

layout(location = 0) in vec3 position;

uniform mat4 view;
uniform mat4 projection;
uniform float pointSize;

void main()
{
    gl_Position  = projection * view * vec4(position, 1.0);
    gl_PointSize = pointSize;   // in framebuffer pixels (retina is 2x)
}
