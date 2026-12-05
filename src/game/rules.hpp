#pragma once

#include "game/ball.hpp"
#include "game/level.hpp"

namespace game {

// Raggi di buca e arrivo (da tarare giocando), in unità di cella. Minori di
// mezza cella: il centro della biglia può trovarsi entro il raggio solo dentro
// la cella stessa, quindi basta controllare la cella che lo contiene.
// render li usa anche per la dimensione dei segnalini disegnati.
inline constexpr float kHoleRadius = 0.35F;
inline constexpr float kGoalRadius = 0.35F;

// La biglia cade quando il suo centro entra nel raggio di una buca: non basta
// che la sfiori, così si può passare accanto a una buca senza cadere.
bool isInHole(const Ball& ball, const Level& level);

// La biglia arriva quando il suo centro entra nel raggio dell'arrivo.
bool isOnGoal(const Ball& ball, const Level& level);

} // namespace game
