#include "game/rules.hpp"

#include <cmath>

#include <glm/geometric.hpp>

namespace game {

namespace {

// Con un raggio minore di mezza cella basta la cella che contiene il centro.
static_assert(kHoleRadius < 0.5F && kGoalRadius < 0.5F, "il raggio deve stare dentro la cella");

// Il centro della biglia è entro `radius` dal centro di una cella di tipo `kind`?
bool isWithin(const Ball& ball, const Level& level, Cell kind, float radius)
{
    // floor e non un cast: per coordinate negative il cast tronca verso zero.
    const int c = static_cast<int>(std::floor(ball.position.x));
    const int r = static_cast<int>(std::floor(ball.position.y));
    if (level.at(c, r) != kind) {
        return false;
    }
    const glm::vec2 center(static_cast<float>(c) + 0.5F, static_cast<float>(r) + 0.5F);
    return glm::distance(ball.position, center) < radius;
}

} // namespace

bool isInHole(const Ball& ball, const Level& level)
{
    return isWithin(ball, level, Cell::Hole, kHoleRadius);
}

bool isOnGoal(const Ball& ball, const Level& level)
{
    return isWithin(ball, level, Cell::Goal, kGoalRadius);
}

} // namespace game
