#include "render/scene.hpp"

#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#include "game/rules.hpp"

namespace render {

namespace {

// Dimensioni in unità di cella (una cella è lunga 1).
constexpr float kFloorThickness = 0.2F;
constexpr float kWallHeight = 0.6F;   // il doppio del raggio della biglia
constexpr float kMarkerHeight = 0.02F;
// I quadrati sporgono appena dal pavimento: se fossero alla stessa quota le
// due facce sovrapposte lotterebbero nello z-buffer (z-fighting).
constexpr float kMarkerLift = 0.005F;

const glm::vec3 kFloorColor(0.75F, 0.60F, 0.40F);
const glm::vec3 kWallColor(0.35F, 0.45F, 0.65F);
const glm::vec3 kHoleColor(0.08F, 0.08F, 0.08F);
const glm::vec3 kGoalColor(0.20F, 0.75F, 0.30F);

// Cubo unitario centrato in `center` e scalato a `size`.
glm::mat4 box(const glm::vec3& center, const glm::vec3& size)
{
    return glm::scale(glm::translate(glm::mat4(1.0F), center), size);
}

} // namespace

void drawObject(const Shader& shader, const Mesh& mesh, const glm::mat4& model,
                const glm::vec3& color)
{
    shader.set("model", model);
    shader.set("normal_matrix", glm::inverseTranspose(glm::mat3(model)));
    shader.set("color", color);
    mesh.draw();
}

glm::mat4 boardToLocal(const game::Level& level)
{
    // La cella (c, r) occupa [c, c+1] x [r, r+1]: traslando di metà
    // larghezza e metà altezza il centro della griglia cade nell'origine.
    return glm::translate(glm::mat4(1.0F),
                          glm::vec3(-0.5F * static_cast<float>(level.width), 0.0F,
                                    -0.5F * static_cast<float>(level.height)));
}

Scene::Scene(const Mesh& cube) : cube_(cube) {}

void Scene::draw(const Shader& shader, const game::Level& level, const glm::mat4& boardTransform) const
{
    // Catena di trasformazioni: mondo <- tavola (inclinazione) <- griglia
    // centrata <- singolo elemento. Ogni elemento ha la propria matrice.
    const glm::mat4 parent = boardTransform * boardToLocal(level);
    const auto width = static_cast<float>(level.width);
    const auto height = static_cast<float>(level.height);

    // Pavimento: una lastra sotto tutta la griglia, con la faccia superiore a quota 0.
    drawObject(shader, cube_,
               parent * box({0.5F * width, -0.5F * kFloorThickness, 0.5F * height},
                            {width, kFloorThickness, height}),
               kFloorColor);

    for (int r = 0; r < level.height; ++r) {
        for (int c = 0; c < level.width; ++c) {
            const float x = static_cast<float>(c) + 0.5F;
            const float z = static_cast<float>(r) + 0.5F;
            switch (level.at(c, r)) {
            case game::Cell::Wall:
                drawObject(shader, cube_,
                           parent * box({x, 0.5F * kWallHeight, z}, {1.0F, kWallHeight, 1.0F}),
                           kWallColor);
                break;
            case game::Cell::Hole:
            case game::Cell::Goal: {
                const bool hole = level.at(c, r) == game::Cell::Hole;
                const glm::vec3& color = hole ? kHoleColor : kGoalColor;
                // Il lato del quadrato è il diametro usato dalle regole: ciò che
                // si vede coincide con la zona in cui la biglia cade o arriva.
                const float size = 2.0F * (hole ? game::kHoleRadius : game::kGoalRadius);
                drawObject(shader, cube_,
                           parent * box({x, kMarkerLift + 0.5F * kMarkerHeight, z},
                                        {size, kMarkerHeight, size}),
                           color);
                break;
            }
            case game::Cell::Floor:
            case game::Cell::Start:
                break; // basta il pavimento; la biglia si disegna a parte
            }
        }
    }
}

} // namespace render
