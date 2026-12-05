#pragma once

#include <cstddef>
#include <vector>

#include <glm/vec2.hpp>

#include "game/ball.hpp"
#include "game/level.hpp"
#include "game/tilt.hpp"

namespace game {

// Stato della partita: livelli, livello corrente, biglia e inclinazione.
// Senza SFML né OpenGL: main le passa l'input già convertito in coordinate
// della tavola e legge lo stato per disegnarlo.
class Session {
public:
    // Almeno un livello, altrimenti std::invalid_argument.
    explicit Session(std::vector<Level> levels);

    // Un frame: inclinazione verso l'input, moto con collisioni, poi buche e
    // arrivo. In una buca il livello ricomincia; sull'arrivo si passa al
    // successivo. Dopo l'ultimo arrivo la partita è finita e nulla cambia più.
    void update(glm::vec2 input, float dt);

    // Biglia ferma sulla partenza e tavola piana (tasto R e caduta in una buca).
    void restartLevel();

    const Ball& ball() const { return ball_; }
    const Tilt& tilt() const { return tilt_; }
    const Level& level() const { return levels_[index_]; }
    bool finished() const { return finished_; }

private:
    std::vector<Level> levels_;
    std::size_t index_ = 0;
    Ball ball_;
    Tilt tilt_;
    bool finished_ = false;
};

} // namespace game
