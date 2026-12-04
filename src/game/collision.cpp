#include "game/collision.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include <glm/common.hpp>
#include <glm/geometric.hpp>

namespace game {

namespace {

// Un muro che tocca la biglia: il punto del suo quadrato più vicino al centro.
struct Contact {
    glm::vec2 closest{0.0F};
    float distance = 0.0F;
};

// Normale d'uscita quando il centro è dentro il quadrato (distanza nulla): si
// esce dal lato più vicino. Con i sotto-passi di advance non accade; resta per
// una biglia posta dentro un muro da chi chiama.
glm::vec2 insideNormal(glm::vec2 p, glm::vec2 lo, glm::vec2 hi, glm::vec2& exitPoint)
{
    const std::array<float, 4> gaps = {p.x - lo.x, hi.x - p.x, p.y - lo.y, hi.y - p.y};
    const auto side = std::min_element(gaps.begin(), gaps.end()) - gaps.begin();
    switch (side) {
    case 0: exitPoint = {lo.x, p.y}; return {-1.0F, 0.0F};
    case 1: exitPoint = {hi.x, p.y}; return {1.0F, 0.0F};
    case 2: exitPoint = {p.x, lo.y}; return {0.0F, -1.0F};
    default: exitPoint = {p.x, hi.y}; return {0.0F, 1.0F};
    }
}

} // namespace

void resolveWalls(Ball& ball, const Level& level)
{
    // Il raggio è minore di mezza cella: bastano la cella del centro e le 8 vicine.
    const int cc = static_cast<int>(std::floor(ball.position.x));
    const int cr = static_cast<int>(std::floor(ball.position.y));

    struct Candidate {
        int c, r;
        float distance;
    };
    std::array<Candidate, 9> candidates{};
    std::size_t count = 0;
    for (int r = cr - 1; r <= cr + 1; ++r) {
        for (int c = cc - 1; c <= cc + 1; ++c) {
            if (level.at(c, r) != Cell::Wall) {
                continue;
            }
            const glm::vec2 lo(static_cast<float>(c), static_cast<float>(r));
            const glm::vec2 closest = glm::clamp(ball.position, lo, lo + 1.0F);
            const float distance = glm::length(ball.position - closest);
            if (distance < kBallRadius) {
                candidates[count++] = {c, r, distance};
            }
        }
    }

    // Prima il muro più vicino: lungo una parete fatta di più celle, la faccia
    // della cella di fronte spinge fuori la biglia prima che lo spigolo della
    // cella accanto la devii di lato (il "gradino fantasma" fra due celle).
    std::sort(candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>(count),
              [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; });

    for (std::size_t i = 0; i < count; ++i) {
        // Si ricalcola: la spinta di un muro precedente può aver già risolto questo.
        const glm::vec2 lo(static_cast<float>(candidates[i].c), static_cast<float>(candidates[i].r));
        const glm::vec2 hi = lo + 1.0F;
        glm::vec2 closest = glm::clamp(ball.position, lo, hi);
        const glm::vec2 offset = ball.position - closest;
        const float distance = glm::length(offset);
        if (distance >= kBallRadius) {
            continue;
        }

        // Cerchio contro rettangolo: la normale va dal punto più vicino al centro.
        const glm::vec2 normal = distance > 0.0F ? offset / distance : insideNormal(ball.position, lo, hi, closest);
        ball.position = closest + normal * kBallRadius;

        // Urto smorzato: si riflette solo la componente normale diretta verso il
        // muro, ridotta di kRestitution; la tangente resta e la biglia scorre.
        const float normalSpeed = glm::dot(ball.velocity, normal);
        if (normalSpeed < 0.0F) {
            ball.velocity -= (1.0F + kRestitution) * normalSpeed * normal;
        }
    }
}

void advance(Ball& ball, const Tilt& tilt, const Level& level, float dt)
{
    // Un frame lunghissimo (finestra trascinata, pausa del debugger) non deve
    // far saltare la simulazione: oltre kMaxFrame il gioco rallenta e basta.
    dt = std::clamp(dt, 0.0F, kMaxFrame);

    // Sotto-passi di durata al più kMaxStep, e anche abbastanza brevi che in
    // ciascuno la biglia percorra meno di mezzo raggio: il centro non entra mai
    // in un muro, quindi non lo può attraversare (niente tunneling).
    const float speed = glm::length(ball.velocity);
    const float byTime = std::ceil(dt / kMaxStep);
    const float bySpace = std::ceil(speed * dt / (0.5F * kBallRadius));
    // Tetto di sicurezza contro velocità assurde (un bug altrove, un NaN).
    const int steps = static_cast<int>(std::min(std::max({byTime, bySpace, 1.0F}), 10000.0F));
    const float h = dt / static_cast<float>(steps);

    for (int i = 0; i < steps; ++i) {
        stepBall(ball, tilt, h);
        resolveWalls(ball, level);
    }
}

} // namespace game
