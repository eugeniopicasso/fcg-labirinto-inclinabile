#pragma once

#include "game/ball.hpp"
#include "game/level.hpp"
#include "game/tilt.hpp"

namespace game {

// Costanti delle collisioni e dell'integrazione (da tarare giocando).
inline constexpr float kRestitution = 0.4F;      // frazione della velocità normale che resta dopo l'urto
inline constexpr float kMaxStep = 1.0F / 120.0F; // durata massima di un sotto-passo
inline constexpr float kMaxFrame = 0.1F;         // un frame più lungo (finestra trascinata) si tronca

// Separa la biglia (cerchio di raggio kBallRadius) dalle celle muro vicine,
// trattate come quadrati di lato 1: la spinge fuori lungo la normale del punto
// di contatto e riflette, smorzata di kRestitution, la componente normale della
// velocità diretta verso il muro. La componente tangente resta: la biglia scorre.
void resolveWalls(Ball& ball, const Level& level);

// Avanza la partita di dt secondi: dt limitato a kMaxFrame e diviso in
// sotto-passi di moto e collisione, abbastanza brevi da non attraversare i muri.
void advance(Ball& ball, const Tilt& tilt, const Level& level, float dt);

} // namespace game
