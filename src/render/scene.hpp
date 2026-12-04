#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include "game/level.hpp"
#include "render/mesh.hpp"
#include "render/shader.hpp"

namespace render {

// Disegna una mesh con la sua matrice di modello e il suo colore. La matrice
// normale (inversa trasposta della parte 3x3) si calcola qui, una volta per
// oggetto, invece che per ogni vertice nello shader.
void drawObject(const Shader& shader, const Mesh& mesh, const glm::mat4& model,
                const glm::vec3& color);

// Matrice che porta le coordinate della tavola (x = colonna, y = riga, celle
// di lato 1, pavimento a quota 0) nello spazio locale della tavola, centrato
// nell'origine: x tavola -> X, y tavola -> Z, Y verso l'alto.
glm::mat4 boardToLocal(const game::Level& level);

// Il labirinto statico: pavimento, un cubo per ogni muro, un quadrato scuro
// per ogni buca e uno verde per l'arrivo. Tutto è figlio di boardTransform,
// così inclinare la tavola (tappa 06) inclina ogni elemento insieme.
class Scene {
public:
    // Il cubo OFF di lato 1 centrato nell'origine è l'unica mesh del labirinto:
    // ogni elemento è lo stesso cubo, scalato e traslato.
    explicit Scene(const Mesh& cube);

    void draw(const Shader& shader, const game::Level& level, const glm::mat4& boardTransform) const;

private:
    const Mesh& cube_;
};

} // namespace render
