#include <cmath>

#include <glm/glm.hpp>

#include "check.hpp"
#include "game/ball.hpp"
#include "game/tilt.hpp"

namespace {

constexpr float kDt = 1.0F / 60.0F;

// Simula un secondo a passi di 1/60 s.
void runOneSecond(game::Ball& ball, const game::Tilt& tilt)
{
    for (int i = 0; i < 60; ++i) {
        game::stepBall(ball, tilt, kDt);
    }
}

void testFlatBoardKeepsBallStill()
{
    game::Ball ball{.position = {3.5F, 2.5F}};
    runOneSecond(ball, game::Tilt{});
    CHECK(ball.position == glm::vec2(3.5F, 2.5F));
    CHECK(ball.velocity == glm::vec2(0.0F));
}

void testTiltXMovesTowardGreaterX()
{
    game::Ball ball{.position = {3.5F, 2.5F}};
    runOneSecond(ball, game::Tilt{.x = glm::radians(5.0F)});
    CHECK(ball.position.x > 3.5F);
    CHECK(ball.velocity.x > 0.0F);
    // Nessuna inclinazione in y: la biglia non devia.
    CHECK(ball.position.y == 2.5F);
}

void testTiltYMovesTowardGreaterY()
{
    game::Ball ball{.position = {3.5F, 2.5F}};
    runOneSecond(ball, game::Tilt{.y = glm::radians(5.0F)});
    CHECK(ball.position.y > 2.5F);
    CHECK(ball.position.x == 3.5F);
}

void testNegativeTiltMovesBackward()
{
    game::Ball ball{.position = {3.5F, 2.5F}};
    runOneSecond(ball, game::Tilt{.x = -glm::radians(5.0F)});
    CHECK(ball.position.x < 3.5F);
}

void testFrictionSlowsBallOnFlatBoard()
{
    game::Ball ball{.position = {3.5F, 2.5F}, .velocity = {2.0F, -1.0F}};
    const float before = glm::length(ball.velocity);
    game::stepBall(ball, game::Tilt{}, kDt);
    const float after = glm::length(ball.velocity);
    CHECK(after < before);
    CHECK(after > 0.0F);
    // Attrito esponenziale: dopo un secondo resta exp(-kFriction) della velocità,
    // senza cambiare direzione.
    runOneSecond(ball, game::Tilt{});
    const float expected = before * std::exp(-game::kFriction * (1.0F + kDt));
    CHECK(std::abs(glm::length(ball.velocity) - expected) < 1e-3F);
    CHECK(ball.velocity.x > 0.0F && ball.velocity.y < 0.0F);
}

void testSteeperTiltAcceleratesMore()
{
    game::Ball gentle{};
    game::Ball steep{};
    runOneSecond(gentle, game::Tilt{.x = glm::radians(3.0F)});
    runOneSecond(steep, game::Tilt{.x = glm::radians(9.0F)});
    CHECK(steep.velocity.x > gentle.velocity.x);
}

} // namespace

int main()
{
    testFlatBoardKeepsBallStill();
    testTiltXMovesTowardGreaterX();
    testTiltYMovesTowardGreaterY();
    testNegativeTiltMovesBackward();
    testFrictionSlowsBallOnFlatBoard();
    testSteeperTiltAcceleratesMore();
    return checkResult();
}
