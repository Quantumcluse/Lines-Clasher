#version 330 core

layout(location = 0) in vec2 position;   // Position of the vertex
layout(location = 1) in vec3 inColor;    // Color of the vertex

out vec3 fragColor;  // Output color to fragment shader

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    fragColor = inColor;  // Pass color to fragment shader
    gl_Position = projection * view * model * vec4(position, 0.0, 1.0);  // Apply transformations
}
