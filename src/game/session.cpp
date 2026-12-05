#include "game/session.hpp"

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
    restartLevel();
}

void Session::update(glm::vec2 input, float dt)
{
    // A partita finita la biglia resta sull'arrivo: advance non va chiamata.
    if (finished_) {
        return;
    }
    tilt_ = approachTilt(tilt_, input, dt);
    advance(ball_, tilt_, level(), dt);

    // Buche e arrivo si controllano dopo il moto, sulla posizione già
    // separata dai muri. Le due celle sono diverse: al più una condizione vale.
    if (isInHole(ball_, level())) {
        restartLevel();
    } else if (isOnGoal(ball_, level())) {
        if (index_ + 1 < levels_.size()) {
            ++index_;
            restartLevel();
        } else {
            finished_ = true;
        }
    }
}

void Session::restartLevel()
{
    // Tavola piana: con un tasto ancora premuto si ricomincia da fermi e
    // l'inclinazione cresce di nuovo gradualmente.
    ball_ = Ball{.position = level().start};
    tilt_ = Tilt{};
}

} // namespace game
