#pragma once

#include <glm/mat4x4.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec2.hpp>

namespace game {

// Limiti dell'inclinazione (da tarare giocando), in radianti come le
// funzioni trigonometriche di GLM e della standard library.
inline const float kMaxTilt = glm::radians(10.0F);   // angolo massimo per asse
inline const float kTiltSpeed = glm::radians(30.0F); // variazione massima al secondo

// Inclinazione della tavola, in coordinate della tavola: x > 0 abbassa il lato
// a x crescenti, y > 0 quello a y crescenti, così la biglia accelera verso di loro.
struct Tilt {
    float x = 0.0F;
    float y = 0.0F;
};

// Avvicina l'inclinazione a quella chiesta dall'input (componenti in [-1, 1],
// in coordinate della tavola) di al più kTiltSpeed * dt per asse. Senza input
// il bersaglio è zero: la tavola torna piana gradualmente. Non supera kMaxTilt.
Tilt approachTilt(Tilt current, glm::vec2 input, float dt);

// Matrice dell'inclinazione, radice della gerarchia della tavola: tutto ciò che
// sta sulla tavola (pavimento, muri, biglia) ne è figlio e si inclina insieme.
glm::mat4 boardTransform(const Tilt& tilt);

} // namespace game
