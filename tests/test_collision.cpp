#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>

#include <glm/glm.hpp>

#include "check.hpp"
#include "game/ball.hpp"
#include "game/collision.hpp"
#include "game/level.hpp"

namespace {

// Livello 7x5 con un pilastro isolato nella cella (3, 2), cioè il quadrato
// [3, 4] x [2, 3]: serve per l'urto contro uno spigolo.
game::Level testLevel()
{
    std::istringstream in("#######\n"
                          "#S....#\n"
                          "#..#..#\n"
                          "#....G#\n"
                          "#######\n");
    return game::parseLevel(in);
}

bool near(float a, float b, float eps = 1e-4F)
{
    return std::abs(a - b) < eps;
}

// Distanza minima del centro della biglia da tutte le celle muro: se è
// almeno il raggio, la biglia non compenetra né ha attraversato alcun muro.
float distanceToWalls(const game::Ball& ball, const game::Level& level)
{
    float best = 1e9F;
    for (int r = 0; r < level.height; ++r) {
        for (int c = 0; c < level.width; ++c) {
            if (level.at(c, r) != game::Cell::Wall) {
                continue;
            }
            const glm::vec2 closest = glm::clamp(ball.position, glm::vec2(c, r), glm::vec2(c + 1, r + 1));
            best = std::min(best, glm::length(ball.position - closest));
        }
    }
    return best;
}

void testHeadOnHitPushesOutAndBounces()
{
    const game::Level level = testLevel();
    // Il muro di sinistra occupa x in [0, 1]: il centro a 1.25 compenetra di 0.05.
    game::Ball ball{.position = {1.25F, 1.5F}, .velocity = {-2.0F, 0.0F}};
    game::resolveWalls(ball, level);
    CHECK(near(ball.position.x, 1.0F + game::kBallRadius));
    CHECK(near(ball.position.y, 1.5F));
    CHECK(near(ball.velocity.x, 2.0F * game::kRestitution));
    CHECK(ball.velocity.y == 0.0F);
}

void testBallMovingAwayKeepsVelocity()
{
    const game::Level level = testLevel();
    // Compenetra ma si sta già allontanando: va solo spinta fuori, non riflessa.
    game::Ball ball{.position = {1.25F, 1.5F}, .velocity = {2.0F, 0.0F}};
    game::resolveWalls(ball, level);
    CHECK(near(ball.position.x, 1.0F + game::kBallRadius));
    CHECK(ball.velocity.x == 2.0F);
}

void testCornerHitUsesDiagonalNormal()
{
    const game::Level level = testLevel();
    // Spigolo in alto a sinistra del pilastro, (3, 2): distanza 0.2·√2 < raggio.
    game::Ball ball{.position = {2.8F, 1.8F}, .velocity = {1.0F, 1.0F}};
    game::resolveWalls(ball, level);
    const glm::vec2 fromCorner = ball.position - glm::vec2(3.0F, 2.0F);
    CHECK(near(glm::length(fromCorner), game::kBallRadius));
    CHECK(near(fromCorner.x, fromCorner.y)); // spinta lungo la diagonale
    CHECK(near(ball.velocity.x, -game::kRestitution));
    CHECK(near(ball.velocity.y, -game::kRestitution));
}

void testSlidingAlongWallKeepsTangentVelocity()
{
    const game::Level level = testLevel();
    // Muro in basso: riga 4, y in [4, 5]. La biglia è vicina al confine fra le
    // celle (1, 4) e (2, 4): lo spigolo della (1, 4) non deve deviarla di lato.
    game::Ball ball{.position = {2.05F, 3.75F}, .velocity = {3.0F, 0.5F}};
    game::resolveWalls(ball, level);
    CHECK(near(ball.position.y, 4.0F - game::kBallRadius));
    CHECK(near(ball.position.x, 2.05F));
    CHECK(ball.velocity.x == 3.0F);
    CHECK(near(ball.velocity.y, -0.5F * game::kRestitution));
}

void testRollingAlongWallWithAdvance()
{
    const game::Level level = testLevel();
    // Tavola inclinata verso il muro in basso e verso destra: la biglia scorre
    // lungo il muro senza staccarsene né entrarci.
    game::Ball ball{.position = {1.5F, 4.0F - game::kBallRadius}};
    const game::Tilt tilt{.x = glm::radians(5.0F), .y = glm::radians(5.0F)};
    for (int i = 0; i < 60; ++i) {
        game::advance(ball, tilt, level, 1.0F / 60.0F);
    }
    CHECK(ball.position.x > 1.6F);
    CHECK(near(ball.position.y, 4.0F - game::kBallRadius, 1e-3F));
    CHECK(distanceToWalls(ball, level) >= game::kBallRadius - 1e-4F);
}

void testLongFrameIsClamped()
{
    const game::Level level = testLevel();
    // Tavola piana: in 0.1 s la biglia percorre (1 - e^(-k·0.1)) / k ≈ 0.093;
    // con dt = 2 non limitato andrebbe oltre 0.6.
    game::Ball ball{.position = {1.5F, 1.5F}, .velocity = {1.0F, 0.0F}};
    game::advance(ball, game::Tilt{}, level, 2.0F);
    const float expected = 1.5F + (1.0F - std::exp(-game::kFriction * game::kMaxFrame)) / game::kFriction;
    // Tolleranza larga: lo scarto fra la somma a sotto-passi e l'integrale esatto
    // dipende da kMaxStep; senza troncamento l'errore sarebbe oltre 0.5.
    CHECK(near(ball.position.x, expected, 5e-3F));
}

void testFastBallDoesNotTunnel()
{
    const game::Level level = testLevel();
    // Verso il pilastro e verso il muro di destra, a velocità molto alte, in un
    // frame lungo: in nessun caso il centro deve finire dentro o oltre un muro.
    const glm::vec2 velocities[] = {{40.0F, 0.0F}, {200.0F, 0.0F}, {0.0F, -150.0F}, {120.0F, 90.0F}};
    for (const glm::vec2 v : velocities) {
        game::Ball ball{.position = {1.5F, 2.5F}, .velocity = v};
        game::advance(ball, game::Tilt{}, level, 2.0F);
        CHECK(distanceToWalls(ball, level) >= game::kBallRadius - 1e-4F);
        CHECK(ball.position.x > 1.0F && ball.position.x < 6.0F);
        CHECK(ball.position.y > 1.0F && ball.position.y < 4.0F);
    }
}

void testConcaveCornerTouchesTwoWalls()
{
    const game::Level level = testLevel();
    // Angolo interno in (1, 1): la biglia tocca il muro in alto e quello a
    // sinistra insieme, va spinta fuori e riflessa su entrambi gli assi.
    game::Ball ball{.position = {1.25F, 1.25F}, .velocity = {-1.0F, -1.0F}};
    game::resolveWalls(ball, level);
    CHECK(near(ball.position.x, 1.0F + game::kBallRadius));
    CHECK(near(ball.position.y, 1.0F + game::kBallRadius));
    CHECK(near(ball.velocity.x, game::kRestitution));
    CHECK(near(ball.velocity.y, game::kRestitution));
}

void testCentreInsideWallExitsTowardFloor()
{
    const game::Level level = testLevel();
    // Centro dentro il muro in basso, cella (3, 4), più vicino al lato inferiore:
    // oltre quel lato c'è solo muro (fuori griglia), a destra e a sinistra
    // altri muri. L'unica uscita è verso l'alto, sul pavimento della riga 3.
    game::Ball ball{.position = {3.5F, 4.6F}, .velocity = {0.0F, 1.0F}};
    game::resolveWalls(ball, level);
    CHECK(near(ball.position.x, 3.5F));
    CHECK(near(ball.position.y, 4.0F - game::kBallRadius));
    CHECK(distanceToWalls(ball, level) >= game::kBallRadius - 1e-4F);
    CHECK(near(ball.velocity.y, -game::kRestitution));
}

void testInvalidDtLeavesBallUnchanged()
{
    const game::Level level = testLevel();
    // Un dt nullo, negativo o non numerico non deve muovere la biglia né
    // renderne lo stato non finito.
    const float bad[] = {0.0F, -1.0F, std::numeric_limits<float>::quiet_NaN(),
                         std::numeric_limits<float>::infinity()};
    for (const float dt : bad) {
        game::Ball ball{.position = {1.5F, 1.5F}, .velocity = {1.0F, 0.0F}};
        game::advance(ball, game::Tilt{.x = glm::radians(5.0F)}, level, dt);
        CHECK(ball.position == glm::vec2(1.5F, 1.5F));
        CHECK(ball.velocity == glm::vec2(1.0F, 0.0F));
    }
}

} // namespace

int main()
{
    testHeadOnHitPushesOutAndBounces();
    testBallMovingAwayKeepsVelocity();
    testCornerHitUsesDiagonalNormal();
    testSlidingAlongWallKeepsTangentVelocity();
    testRollingAlongWallWithAdvance();
    testLongFrameIsClamped();
    testFastBallDoesNotTunnel();
    testConcaveCornerTouchesTwoWalls();
    testCentreInsideWallExitsTowardFloor();
    testInvalidDtLeavesBallUnchanged();
    return checkResult();
}
