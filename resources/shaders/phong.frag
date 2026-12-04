#version 410 core

// Luce direzionale fissa nel mondo: direction punta verso la luce ed è
// normalizzata dal programma. Come il Sole, ha la stessa direzione in ogni
// punto della scena.
struct Light {
    vec3 direction;
    vec3 color;
    vec3 ambient;
};
uniform Light light;

uniform vec3 camera_position;
// Colore dell'oggetto: coefficiente ambientale e diffusivo del materiale.
uniform vec3 color;

// Riflesso speculare bianco, uguale per tutti gli oggetti.
const vec3 kSpecular = vec3(0.4);
const float kShininess = 32.0;

in vec3 world_position;
in vec3 world_normal;

out vec4 fragment_color;

void main()
{
    // L'interpolazione accorcia le normali: vanno rinormalizzate per frammento.
    vec3 n = normalize(world_normal);
    vec3 l = light.direction;

    vec3 ambient = color * light.ambient;

    // Lambert: proporzionale al coseno tra normale e direzione della luce.
    float diffuseFactor = max(dot(n, l), 0.0);
    vec3 diffuse = color * diffuseFactor * light.color;

    // Phong: riflesso della luce confrontato con la direzione di vista.
    // Solo sulle facce rivolte verso la luce, altrimenti una faccia in ombra
    // potrebbe mostrare un riflesso.
    vec3 specular = vec3(0.0);
    if (diffuseFactor > 0.0) {
        vec3 v = normalize(camera_position - world_position);
        vec3 r = reflect(-l, n);
        specular = kSpecular * pow(max(dot(v, r), 0.0), kShininess) * light.color;
    }

    fragment_color = vec4(ambient + diffuse + specular, 1.0);
}
