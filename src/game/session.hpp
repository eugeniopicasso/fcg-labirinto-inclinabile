#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <glm/vec2.hpp>

#include "game/ball.hpp"
#include "game/level.hpp"
#include "game/tilt.hpp"

namespace game {

// Playing: la biglia si muove e il tempo scorre. Paused: tutto fermo finché
// non si riprende. Completed: ultimo arrivo raggiunto, tutto fermo.
enum class Status { Playing, Paused, Completed };

// Stato della partita: livelli, livello corrente, biglia e inclinazione.
// Senza SFML né OpenGL: main le passa l'input già convertito in coordinate
// della tavola e legge lo stato per disegnarlo.
class Session {
public:
    // Almeno un livello, altrimenti std::invalid_argument.
    explicit Session(std::vector<Level> levels);

    // Un frame: tempo, inclinazione verso l'input, moto con collisioni, poi
    // buche e arrivo. In una buca il livello ricomincia; sull'arrivo si passa
    // al successivo; dopo l'ultimo la partita è completata. Solo in Playing:
    // negli altri stati non cambia nulla. dt oltre kMaxFrame si tronca; nullo,
    // negativo o non numerico non fa nulla.
    void update(glm::vec2 input, float dt);

    // Tasto R: biglia ferma sulla partenza e tavola piana, senza toccare il
    // tempo né la pausa. A partita completata ricomincia invece da capo.
    void restartLevel();

    // Tasto P: alterna Playing e Paused. A partita completata non ha effetto.
    void togglePause();

    const Ball& ball() const { return ball_; }
    const Tilt& tilt() const { return tilt_; }
    const Level& level() const { return levels_[index_]; }
    std::size_t levelIndex() const { return index_; }
    std::size_t levelCount() const { return levels_.size(); }
    // Tempo totale della partita: continua dopo una caduta e tra i livelli.
    float elapsedSeconds() const { return elapsed_; }
    Status status() const { return status_; }

private:
    // Biglia sulla partenza del livello corrente, tavola piana.
    void resetBall();

    std::vector<Level> levels_;
    std::size_t index_ = 0;
    Ball ball_;
    Tilt tilt_;
    float elapsed_ = 0.0F;
    Status status_ = Status::Playing;
};

// Secondi interi come "mm:ss"; i minuti non si fermano a 59.
std::string formatTime(float seconds);

// Testo per il titolo della finestra, per esempio
// "Labirinto - Livello 1/3 - 00:12 - In gioco". Solo ASCII: sf::String lo
// converte senza dipendere dalla codifica locale.
std::string windowTitle(const Session& session);

} // namespace game
