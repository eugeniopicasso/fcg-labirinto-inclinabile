#version 410 core

// Posizione e normale nello spazio dell'oggetto (attributi del VAO).
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 model;
uniform mat4 view_projection;

out vec3 world_normal;

void main()
{
    gl_Position = view_projection * model * vec4(position, 1.0);
    // Le normali si trasformano con l'inversa trasposta della parte 3x3
    // della matrice di modello, così restano perpendicolari anche con
    // scalature non uniformi.
    world_normal = transpose(inverse(mat3(model))) * normal;
}
