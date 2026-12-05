#version 410 core

// Stessa luce e stesso materiale di phong.frag; cambia solo la normale.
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

in vec3 world_position;

out vec4 fragment_color;

void main()
{
    // Normale piatta dalle derivate in spazio schermo (come shader_flat.frag
    // del laboratorio 07): dFdx e dFdy sono due vettori tangenti al triangolo,
    // perché la posizione varia linearmente al suo interno. Il prodotto
    // vettoriale è quindi perpendicolare al triangolo e uguale in ogni suo
    // frammento. L'ordine (dx, dy) la rivolge verso la camera sulle facce
    // anteriori, con la y della finestra verso l'alto.
    vec3 n = normalize(cross(dFdx(world_position), dFdy(world_position)));
    vec3 l = light.direction;

    vec3 ambient = color * light.ambient;

    float diffuseFactor = max(dot(n, l), 0.0);
    vec3 diffuse = color * diffuseFactor * light.color;

    vec3 specular = vec3(0.0);
    if (diffuseFactor > 0.0) {
        vec3 v = normalize(camera_position - world_position);
        vec3 r = reflect(-l, n);
        specular = kSpecular * pow(max(dot(v, r), 0.0), kShininess) * light.color;
    }

    fragment_color = vec4(ambient + diffuse + specular, 1.0);
}
