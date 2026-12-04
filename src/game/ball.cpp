#include "game/ball.hpp"

#include <cmath>

namespace game {

void stepBall(Ball& ball, const Tilt& tilt, float dt)
{
    // Su un piano inclinato di un angolo θ la gravità tangente vale g·sin θ;
    // le due inclinazioni sono piccole e si trattano come indipendenti per asse.
    const glm::vec2 acceleration(kGravity * std::sin(tilt.x), kGravity * std::sin(tilt.y));

    // Eulero semi-implicito: prima la velocità, poi la posizione con la velocità
    // aggiornata. È stabile come l'esplicito non è, allo stesso costo.
    ball.velocity += acceleration * dt;
    // Attrito esponenziale: dv/dt = -k·v ha soluzione v·e^(-k·dt), esatta per
    // qualunque dt; non inverte mai il verso, come farebbe v -= k·v·dt con dt grande.
    ball.velocity *= std::exp(-kFriction * dt);
    ball.position += ball.velocity * dt;
}

} // namespace game
