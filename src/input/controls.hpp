#pragma once

#include <glm/vec2.hpp>

namespace input {

// Converte una direzione data rispetto allo schermo (x verso destra, y in
// avanti, cioè lontano dall'osservatore) in una direzione sulla tavola
// (x = colonna, y = riga), tenendo conto della rotazione della camera attorno
// all'asse verticale. Così "avanti" inclina sempre la tavola lontano da chi
// guarda, comunque sia girata la camera.
glm::vec2 viewRelativeDirection(glm::vec2 screen, float yawDeg);

} // namespace input
