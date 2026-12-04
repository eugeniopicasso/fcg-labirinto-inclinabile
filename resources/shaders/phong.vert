#version 410 core

// Posizione e normale nello spazio dell'oggetto (attributi del VAO).
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
// Inversa trasposta della parte 3x3 di model, calcolata una volta per oggetto
// sulla CPU (come tr_inv_model del laboratorio): con la scalatura non
// uniforme dei muri, model da sola inclinerebbe le normali.
uniform mat3 normal_matrix;

out vec3 world_position;
out vec3 world_normal;

void main()
{
    vec4 p = model * vec4(position, 1.0);
    gl_Position = projection * view * p;

    // L'illuminazione si calcola nello spazio del mondo, dove sono definite
    // la luce e la posizione della camera.
    world_position = p.xyz;
    world_normal = normal_matrix * normal;
}
