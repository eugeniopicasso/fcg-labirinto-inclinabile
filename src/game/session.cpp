#include "game/session.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <utility>

#include "game/collision.hpp"
#include "game/rules.hpp"

namespace game {

Session::Session(std::vector<Level> levels) : levels_(std::move(levels))
{
    if (levels_.empty()) {
        throw std::invalid_argument("la partita richiede almeno un livello");
    }
    resetBall();
}

void Session::update(glm::vec2 input, float dt)
{
    // In pausa e a partita completata nulla si muove e il tempo non scorre.
    if (status_ != Status::Playing) {
        return;
    }
    // Stesse regole di advance, applicate anche a tempo e inclinazione: un dt
    // non valido non conta, un frame lungo vale al più kMaxFrame. Così
    // Session non dipende dal troncamento fatto da main.
    if (!std::isfinite(dt) || dt <= 0.0F) {
        return;
    }
    dt = std::min(dt, kMaxFrame);
    elapsed_ += dt;
    tilt_ = approachTilt(tilt_, input, dt);
    advance(ball_, tilt_, level(), dt);

    // Buche e arrivo si controllano dopo il moto, sulla posizione già
    // separata dai muri. Le due celle sono diverse: al più una condizione vale.
    if (isInHole(ball_, level())) {
        resetBall();
    } else if (isOnGoal(ball_, level())) {
        if (index_ + 1 < levels_.size()) {
            ++index_;
            resetBall();
        } else {
            // La biglia resta sull'arrivo: si vede dove è finita la partita.
            status_ = Status::Completed;
        }
    }
}

void Session::restartLevel()
{
    if (status_ == Status::Completed) {
        index_ = 0;
        elapsed_ = 0.0F;
        status_ = Status::Playing;
    }
    resetBall();
}

void Session::togglePause()
{
    if (status_ == Status::Playing) {
        status_ = Status::Paused;
    } else if (status_ == Status::Paused) {
        status_ = Status::Playing;
    }
}

void Session::resetBall()
{
    // Tavola piana: con un tasto ancora premuto si ricomincia da fermi e
    // l'inclinazione cresce di nuovo gradualmente.
    ball_ = Ball{.position = level().start};
    tilt_ = Tilt{};
}

std::string formatTime(float seconds)
{
    // Secondi interi, troncati: il titolo cambia una volta al secondo.
    const int total = seconds > 0.0F ? static_cast<int>(seconds) : 0;
    char text[16];
    std::snprintf(text, sizeof text, "%02d:%02d", total / 60, total % 60);
    return text;
}

std::string windowTitle(const Session& session)
{
    const char* state = "In gioco";
    if (session.status() == Status::Paused) {
        state = "In pausa";
    } else if (session.status() == Status::Completed) {
        state = "Completato";
    }
    return "Labirinto - Livello " + std::to_string(session.levelIndex() + 1) + "/" +
           std::to_string(session.levelCount()) + " - " + formatTime(session.elapsedSeconds()) + " - " +
           state;
}

} // namespace game
