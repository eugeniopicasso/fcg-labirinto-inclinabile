#version 410 core

// Flat shading: una sola normale per triangolo. Non serve l'attributo normal
// dei vertici: la normale si ricava nel fragment shader dalla posizione.
layout(location = 0) in vec3 position;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 world_position;

void main()
{
    vec4 p = model * vec4(position, 1.0);
    gl_Position = projection * view * p;
    world_position = p.xyz;
}
