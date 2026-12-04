#pragma once

#include <glm/vec2.hpp>

#include "game/tilt.hpp"

namespace game {

// Costanti fisiche della biglia (da tarare giocando), in unità di cella e secondi.
inline constexpr float kBallRadius = 0.3F;
inline constexpr float kGravity = 20.0F; // accelerazione con la tavola in verticale
inline constexpr float kFriction = 1.5F; // smorzamento della velocità al secondo

// Stato della biglia in coordinate della tavola (x = colonna, y = riga).
struct Ball {
    glm::vec2 position{0.0F};
    glm::vec2 velocity{0.0F};
};

// Avanza la biglia di dt secondi: l'inclinazione la accelera verso il lato
// abbassato, l'attrito ne riduce la velocità. Non controlla i muri: per
// questo il gioco chiama advance (collision.hpp), che alterna moto e collisioni.
void stepBall(Ball& ball, const Tilt& tilt, float dt);

} // namespace game
