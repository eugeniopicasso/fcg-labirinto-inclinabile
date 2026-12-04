#include "input/controls.hpp"

#include <cmath>

#include <glm/trigonometric.hpp>

namespace input {

glm::vec2 viewRelativeDirection(glm::vec2 screen, float yawDeg)
{
    // Con yaw 0 la camera sta su +Z e guarda verso -Z: avanti è (0, -1) sulla
    // tavola, destra è (1, 0). Ruotando la camera di yaw attorno a Y, gli
    // stessi due vettori ruotano dello stesso angolo nel piano XZ.
    const float yaw = glm::radians(yawDeg);
    const glm::vec2 forward(-std::sin(yaw), -std::cos(yaw));
    const glm::vec2 right(std::cos(yaw), -std::sin(yaw));
    return screen.x * right + screen.y * forward;
}

} // namespace input
