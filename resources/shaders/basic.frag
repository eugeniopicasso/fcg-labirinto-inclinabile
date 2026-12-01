#version 410 core

in vec3 world_normal;
out vec4 fragment_color;

void main()
{
    // Colore dalla normale (come shader_normals del laboratorio): serve a
    // controllare mesh e normali prima dell'illuminazione (tappa 04).
    fragment_color = vec4(normalize(world_normal) * 0.5 + 0.5, 1.0);
}
