#include "game/collision.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>

#include <glm/common.hpp>
#include <glm/geometric.hpp>

namespace game {

namespace {

// Il vicinato 3x3 di resolveWalls basta solo se la biglia è più piccola di
// mezza cella; la stessa condizione garantisce che passi nei corridoi.
static_assert(kBallRadius < 0.5F, "la biglia deve stare in un corridoio largo una cella");

// Normale d'uscita quando il centro è dentro il quadrato della cella (c, r),
// dove la distanza nulla non definisce una direzione: si esce dal lato più
// vicino fra quelli che danno su una cella libera, così la spinta non porta la
// biglia dentro il muro accanto. Con i sotto-passi di advance non accade; serve
// per una biglia posta dentro un muro da chi chiama.
glm::vec2 insideNormal(glm::vec2 p, int c, int r, const Level& level, glm::vec2& exitPoint)
{
    const glm::vec2 lo(static_cast<float>(c), static_cast<float>(r));
    const glm::vec2 hi = lo + 1.0F;
    struct Side {
        float gap;
        bool open;
        glm::vec2 normal;
        glm::vec2 exit;
    };
    const std::array<Side, 4> sides = {{
        {p.x - lo.x, level.at(c - 1, r) != Cell::Wall, {-1.0F, 0.0F}, {lo.x, p.y}},
        {hi.x - p.x, level.at(c + 1, r) != Cell::Wall, {1.0F, 0.0F}, {hi.x, p.y}},
        {p.y - lo.y, level.at(c, r - 1) != Cell::Wall, {0.0F, -1.0F}, {p.x, lo.y}},
        {hi.y - p.y, level.at(c, r + 1) != Cell::Wall, {0.0F, 1.0F}, {p.x, hi.y}},
    }};
    // Un lato libero batte sempre uno chiuso; a parità, vince il più vicino.
    // Se sono tutti chiusi (biglia sepolta nel muro) resta il più vicino.
    const Side* best = &sides[0];
    for (const Side& side : sides) {
        if (side.open != best->open ? side.open : side.gap < best->gap) {
            best = &side;
        }
    }
    exitPoint = best->exit;
    return best->normal;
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
            if (distance >= kBallRadius) {
                continue;
            }
            // Prima il muro più vicino: lungo una parete fatta di più celle, la
            // faccia della cella di fronte spinge fuori la biglia prima che lo
            // spigolo della cella accanto la devii di lato (il "gradino fantasma"
            // fra due celle). Con al più 9 muri basta un inserimento ordinato:
            // si fanno scorrere avanti i più lontani e si inserisce al suo posto.
            std::size_t slot = count;
            while (slot > 0 && candidates[slot - 1].distance > distance) {
                candidates[slot] = candidates[slot - 1];
                --slot;
            }
            candidates[slot] = {c, r, distance};
            ++count;
        }
    }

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
        const glm::vec2 normal = distance > 0.0F
                                     ? offset / distance
                                     : insideNormal(ball.position, candidates[i].c, candidates[i].r, level, closest);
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
    // Un dt nullo, negativo o non numerico (NaN, infinito) non fa avanzare
    // nulla: va escluso prima dei calcoli, perché convertire un NaN in int per
    // contare i sotto-passi sarebbe comportamento indefinito.
    if (!std::isfinite(dt) || dt <= 0.0F) {
        return;
    }
    // Un frame lunghissimo (finestra trascinata, pausa del debugger) non deve
    // far saltare la simulazione: oltre kMaxFrame il gioco rallenta e basta.
    dt = std::min(dt, kMaxFrame);

    // Sotto-passi di durata al più kMaxStep, e anche abbastanza brevi che in
    // ciascuno la biglia percorra circa mezzo raggio al massimo (si usa la
    // velocità di inizio frame, che in 0.1 s cresce di poco): il centro non entra
    // in un muro, quindi non lo può attraversare (niente tunneling). In partita
    // la biglia non supera ~3.3 celle/s (in diagonale) e decide kMaxStep; il
    // limite sullo spazio è una difesa per velocità più alte.
    const float speed = glm::length(ball.velocity);
    const float byTime = std::ceil(dt / kMaxStep);
    const float bySpace = std::ceil(speed * dt / (0.5F * kBallRadius));
    // Tetto di sicurezza contro velocità assurde (un bug altrove).
    const int steps = static_cast<int>(std::min(std::max({byTime, bySpace, 1.0F}), 10000.0F));
    const float h = dt / static_cast<float>(steps);

    for (int i = 0; i < steps; ++i) {
        stepBall(ball, tilt, h);
        resolveWalls(ball, level);
    }
}

} // namespace game
