#version 410 core

// Gouraud shading: l'illuminazione si calcola una volta per vertice e il
// rasterizzatore interpola il colore risultante (come shader_gouraud.vert del
// laboratorio 07). Costa meno di Phong, ma un riflesso speculare più piccolo
// di un triangolo si perde o si allarga sui vertici vicini.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normal_matrix;

// Stessa luce e stesso materiale di phong.frag.
struct Light {
    vec3 direction;
    vec3 color;
    vec3 ambient;
};
uniform Light light;

uniform vec3 camera_position;
uniform vec3 color;

const vec3 kSpecular = vec3(0.4);
const float kShininess = 32.0;

out vec3 vertex_color;

void main()
{
    vec4 p = model * vec4(position, 1.0);
    gl_Position = projection * view * p;

    // Qui la normale non è interpolata, ma la matrice normale la allunga o
    // accorcia con la scalatura: va comunque normalizzata.
    vec3 n = normalize(normal_matrix * normal);
    vec3 l = light.direction;

    vec3 ambient = color * light.ambient;

    float diffuseFactor = max(dot(n, l), 0.0);
    vec3 diffuse = color * diffuseFactor * light.color;

    vec3 specular = vec3(0.0);
    if (diffuseFactor > 0.0) {
        vec3 v = normalize(camera_position - p.xyz);
        vec3 r = reflect(-l, n);
        specular = kSpecular * pow(max(dot(v, r), 0.0), kShininess) * light.color;
    }

    vertex_color = ambient + diffuse + specular;
}
