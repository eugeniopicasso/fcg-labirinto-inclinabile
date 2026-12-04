#include <cmath>

#include <glm/glm.hpp>
#include <glm/trigonometric.hpp>

#include "check.hpp"
#include "game/tilt.hpp"
#include "input/controls.hpp"

namespace {

bool near(float a, float b, float eps = 1e-4F)
{
    return std::abs(a - b) <= eps;
}

bool near(const glm::vec2& a, const glm::vec2& b, float eps = 1e-4F)
{
    return glm::length(a - b) <= eps;
}

glm::vec3 apply(const glm::mat4& m, const glm::vec3& p)
{
    return glm::vec3(m * glm::vec4(p, 1.0F));
}

void testViewRelativeDirection()
{
    const glm::vec2 forward(0.0F, 1.0F);
    const glm::vec2 right(1.0F, 0.0F);

    // Yaw 0: la camera sta su +Z e guarda verso -Z, cioè verso righe decrescenti.
    CHECK(near(input::viewRelativeDirection(forward, 0.0F), {0.0F, -1.0F}));
    CHECK(near(input::viewRelativeDirection(right, 0.0F), {1.0F, 0.0F}));

    // Yaw 90: la camera sta su +X e guarda verso -X.
    CHECK(near(input::viewRelativeDirection(forward, 90.0F), {-1.0F, 0.0F}));
    CHECK(near(input::viewRelativeDirection(right, 90.0F), {0.0F, -1.0F}));

    // Nessun input resta nessun input.
    CHECK(near(input::viewRelativeDirection({0.0F, 0.0F}, 37.0F), {0.0F, 0.0F}));
}

void testApproachTilt()
{
    using game::kMaxTilt;
    using game::kTiltSpeed;

    // Cresce gradualmente: in 0.1 s al più kTiltSpeed * 0.1 per asse.
    game::Tilt tilt = game::approachTilt({}, {1.0F, -1.0F}, 0.1F);
    CHECK(near(tilt.x, kTiltSpeed * 0.1F));
    CHECK(near(tilt.y, -kTiltSpeed * 0.1F));

    // Tenendo premuto a lungo non supera mai il massimo.
    for (int i = 0; i < 200; ++i) {
        tilt = game::approachTilt(tilt, {1.0F, -1.0F}, 1.0F / 60.0F);
        CHECK(std::abs(tilt.x) <= kMaxTilt + 1e-6F);
        CHECK(std::abs(tilt.y) <= kMaxTilt + 1e-6F);
    }
    CHECK(near(tilt.x, kMaxTilt));
    CHECK(near(tilt.y, -kMaxTilt));

    // Un frame lunghissimo non fa oltrepassare il bersaglio.
    tilt = game::approachTilt({}, {1.0F, 0.0F}, 10.0F);
    CHECK(near(tilt.x, kMaxTilt));
    CHECK(near(tilt.y, 0.0F));

    // Un input fuori da [-1, 1] (due tasti per lo stesso verso) resta limitato.
    tilt = game::approachTilt({}, {3.0F, -3.0F}, 10.0F);
    CHECK(near(tilt.x, kMaxTilt));
    CHECK(near(tilt.y, -kMaxTilt));

    // Al rilascio torna a zero, gradualmente e senza superarlo.
    tilt = {kMaxTilt, -kMaxTilt};
    tilt = game::approachTilt(tilt, {0.0F, 0.0F}, 0.1F);
    CHECK(near(tilt.x, kMaxTilt - kTiltSpeed * 0.1F));
    CHECK(near(tilt.y, -kMaxTilt + kTiltSpeed * 0.1F));
    for (int i = 0; i < 200; ++i) {
        tilt = game::approachTilt(tilt, {0.0F, 0.0F}, 1.0F / 60.0F);
    }
    CHECK(tilt.x == 0.0F);
    CHECK(tilt.y == 0.0F);
}

void testBoardTransform()
{
    // Tavola piana: nessuna trasformazione.
    const glm::vec3 p(2.0F, 0.0F, -3.0F);
    CHECK(glm::length(apply(game::boardTransform({}), p) - p) <= 1e-5F);

    // tilt.x > 0 abbassa il lato a X crescenti e alza l'opposto.
    const glm::mat4 tx = game::boardTransform({glm::radians(10.0F), 0.0F});
    CHECK(apply(tx, {1.0F, 0.0F, 0.0F}).y < 0.0F);
    CHECK(apply(tx, {-1.0F, 0.0F, 0.0F}).y > 0.0F);
    CHECK(near(apply(tx, {1.0F, 0.0F, 0.0F}).y, -std::sin(glm::radians(10.0F))));

    // tilt.y > 0 abbassa il lato a Z crescenti (y della tavola = Z del mondo).
    const glm::mat4 ty = game::boardTransform({0.0F, glm::radians(10.0F)});
    CHECK(apply(ty, {0.0F, 0.0F, 1.0F}).y < 0.0F);
    CHECK(apply(ty, {0.0F, 0.0F, -1.0F}).y > 0.0F);
    CHECK(near(apply(ty, {0.0F, 0.0F, 1.0F}).y, -std::sin(glm::radians(10.0F))));

    // Il centro della tavola resta fermo: si ruota attorno all'origine.
    CHECK(glm::length(apply(game::boardTransform({0.1F, -0.1F}), glm::vec3(0.0F))) <= 1e-6F);
}

} // namespace

int main()
{
    testViewRelativeDirection();
    testApproachTilt();
    testBoardTransform();
    return checkResult();
}
