#include "game/tilt.hpp"

#include <algorithm>

#include <glm/ext/matrix_transform.hpp>

namespace game {

namespace {

// Sposta value verso target di al più maxStep, senza oltrepassarlo.
float approach(float value, float target, float maxStep)
{
    return value < target ? std::min(value + maxStep, target) : std::max(value - maxStep, target);
}

} // namespace

Tilt approachTilt(Tilt current, glm::vec2 input, float dt)
{
    // Il bersaglio è proporzionale all'input, limitato al massimo; la velocità
    // costante rende graduale sia l'inclinazione sia il ritorno al piano.
    const glm::vec2 target = glm::clamp(input, -1.0F, 1.0F) * kMaxTilt;
    const float step = kTiltSpeed * dt;
    return {approach(current.x, target.x, step), approach(current.y, target.y, step)};
}

glm::mat4 boardTransform(const Tilt& tilt)
{
    // Rotazioni attorno all'origine, cioè al centro della tavola. Ruotando di
    // -tilt.x attorno a Z il semiasse +X scende; ruotando di +tilt.y attorno a X
    // scende il semiasse +Z (la y della tavola). Per angoli piccoli l'ordine
    // delle due rotazioni non cambia in modo visibile il risultato.
    const glm::mat4 aroundZ = glm::rotate(glm::mat4(1.0F), -tilt.x, glm::vec3(0.0F, 0.0F, 1.0F));
    return glm::rotate(aroundZ, tilt.y, glm::vec3(1.0F, 0.0F, 0.0F));
}

} // namespace game
